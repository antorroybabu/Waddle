#include "services/MessagingService.h"
#include "config/AppConfig.h"
#include <drogon/drogon.h>
#include <json/json.h>
#include <sstream>
#include <chrono>

using namespace drogon;
using namespace drogon::orm;

MessagingService::MessagingService() {}
MessagingService::~MessagingService() {}

drogon::orm::DbClientPtr MessagingService::getDbClient() {
    return drogon::app().getDbClient();
}
drogon::nosql::RedisClientPtr MessagingService::getRedisClient() {
    return drogon::app().getRedisClient();
}

std::string MessagingService::buildOnlineKey(const std::string& userId) {
    return "online:" + userId;
}

std::string MessagingService::buildTypingKey(const std::string& conversationId, const std::string& userId) {
    return "typing:" + conversationId + ":" + userId;
}

MessageData MessagingService::rowToMessageData(const Row& row) {
    MessageData msg;
    msg.id = row["id"].as<std::string>();
    msg.senderId = row["sender_id"].as<std::string>();
    msg.receiverId = row["receiver_id"].as<std::string>();
    msg.content = row["content"].as<std::string>();
    msg.mediaUrl = row["media_url"].as<std::string>();
    msg.voiceUrl = row["voice_url"].as<std::string>();
    msg.messageType = row["message_type"].as<std::string>();
    msg.readAt = row["read_at"].as<std::string>();
    msg.createdAt = row["created_at"].as<std::string>();
    
    if (row.columns() > 9) {
        msg.username = row["username"].as<std::string>();
        msg.avatarUrl = row["avatar_url"].as<std::string>();
    }
    
    return msg;
}

std::string MessagingService::ensureConversation(const std::string& userId1, const std::string& userId2) {
    auto db = getDbClient();
    
    // Find existing conversation between these two users
    auto result = db->execSqlSync(
        "SELECT cp1.conversation_id FROM conversation_participants cp1 "
        "JOIN conversation_participants cp2 ON cp1.conversation_id = cp2.conversation_id "
        "WHERE cp1.user_id = $1 AND cp2.user_id = $2",
        userId1, userId2
    );
    
    if (!result.empty()) {
        return result[0]["conversation_id"].as<std::string>();
    }
    
    // Create new conversation
    auto convResult = db->execSqlSync(
        "INSERT INTO conversations (type) VALUES ('direct') RETURNING id"
    );
    
    std::string convId = convResult[0]["id"].as<std::string>();
    
    // Add both participants
    db->execSqlSync(
        "INSERT INTO conversation_participants (conversation_id, user_id) VALUES ($1, $2)",
        convId, userId1
    );
    db->execSqlSync(
        "INSERT INTO conversation_participants (conversation_id, user_id) VALUES ($1, $2)",
        convId, userId2
    );
    
    LOG_INFO << "Created conversation " << convId << " between " << userId1 << " and " << userId2;
    return convId;
}

bool MessagingService::isBlocked(const std::string& userId, const std::string& targetId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT id FROM blocks WHERE (blocker_id = $1 AND blocked_id = $2) "
        "OR (blocker_id = $2 AND blocked_id = $1)",
        userId, targetId
    );
    return !result.empty();
}

MessageData MessagingService::sendMessage(const std::string& senderId, const std::string& receiverId,
                                           const std::string& content, const std::string& mediaUrl,
                                           const std::string& messageType) {
    auto db = getDbClient();
    
    if (senderId == receiverId) {
        throw std::runtime_error("Cannot send message to yourself");
    }
    
    if (isBlocked(senderId, receiverId)) {
        throw std::runtime_error("Cannot send message to this user");
    }
    
    if (content.length() > 5000) {
        throw std::runtime_error("Message exceeds maximum length of 5000 characters");
    }
    
    std::string convId = ensureConversation(senderId, receiverId);
    
    auto result = db->execSqlSync(
        "INSERT INTO messages (conversation_id, sender_id, receiver_id, content, media_url, message_type) "
        "VALUES ($1, $2, $3, $4, $5, $6) RETURNING id, created_at",
        convId, senderId, receiverId, content, mediaUrl, messageType
    );
    
    std::string msgId = result[0]["id"].as<std::string>();
    
    // Update conversation last activity
    db->execSqlSync(
        "UPDATE conversations SET last_message_at = NOW(), last_message_content = $1 WHERE id = $2",
        content, convId
    );
    
    // Get full message data
    auto msgResult = db->execSqlSync(
        "SELECT m.*, u.username, p.avatar_url "
        "FROM messages m "
        "JOIN users u ON m.sender_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE m.id = $1",
        msgId
    );
    
    LOG_INFO << "Message sent: " << msgId;
    return rowToMessageData(msgResult[0]);
}

std::vector<MessageData> MessagingService::getConversation(const std::string& userId1, const std::string& userId2,
                                                           int page, int limit) {
    auto db = getDbClient();
    std::string convId = ensureConversation(userId1, userId2);
    int offset = (page - 1) * limit;
    
    auto result = db->execSqlSync(
        "SELECT m.*, u.username, p.avatar_url "
        "FROM messages m "
        "JOIN users u ON m.sender_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE m.conversation_id = $1 AND m.is_archived = false "
        "ORDER BY m.created_at DESC LIMIT $2 OFFSET $3",
        convId, limit, offset
    );
    
    std::vector<MessageData> messages;
    for (auto& row : result) {
        messages.push_back(rowToMessageData(row));
    }
    
    // Reverse to chronological order
    std::reverse(messages.begin(), messages.end());
    
    return messages;
}

std::vector<ConversationData> MessagingService::getConversations(const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    
    auto result = db->execSqlSync(
        "SELECT c.id, c.last_message_content, c.last_message_at, "
        "cp2.user_id as other_user_id, u.username, p.avatar_url, "
        "(SELECT COUNT(*) FROM messages WHERE conversation_id = c.id "
        "AND receiver_id = $1 AND read_at IS NULL) as unread_count "
        "FROM conversation_participants cp1 "
        "JOIN conversations c ON cp1.conversation_id = c.id "
        "JOIN conversation_participants cp2 ON c.id = cp2.conversation_id AND cp2.user_id != $1 "
        "LEFT JOIN users u ON cp2.user_id = u.id "
        "LEFT JOIN profiles p ON u.id = p.user_id "
        "WHERE cp1.user_id = $1 "
        "ORDER BY c.last_message_at DESC NULLS LAST LIMIT $2 OFFSET $3",
        userId, limit, offset
    );
    
    std::vector<ConversationData> conversations;
    for (auto& row : result) {
        ConversationData conv;
        conv.id = row["id"].as<std::string>();
        conv.lastMessage = row["last_message_content"].as<std::string>();
        conv.lastActivity = row["last_message_at"].as<std::string>();
        conv.otherUserName = row["username"].as<std::string>();
        conv.otherUserAvatar = row["avatar_url"].as<std::string>();
        conv.unreadCount = row["unread_count"].as<int>();
        
        std::vector<std::string> participants;
        participants.push_back(userId);
        participants.push_back(row["other_user_id"].as<std::string>());
        conv.participantIds = participants;
        
        conversations.push_back(conv);
    }
    
    return conversations;
}

void MessagingService::markAsRead(const std::string& userId, const std::string& conversationId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE messages SET read_at = NOW() "
        "WHERE conversation_id = $1 AND receiver_id = $2 AND read_at IS NULL",
        conversationId, userId
    );
}

int MessagingService::getUnreadCount(const std::string& userId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT COUNT(*) as count FROM messages WHERE receiver_id = $1 AND read_at IS NULL",
        userId
    );
    return result[0]["count"].as<int>();
}

void MessagingService::deleteMessage(const std::string& messageId, const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT sender_id FROM messages WHERE id = $1",
        messageId
    );
    
    if (result.empty()) {
        throw std::runtime_error("Message not found");
    }
    
    if (result[0]["sender_id"].as<std::string>() != userId) {
        throw std::runtime_error("Unauthorized to delete this message");
    }
    
    db->execSqlSync(
        "UPDATE messages SET is_archived = true WHERE id = $1",
        messageId
    );
}

bool MessagingService::isOnline(const std::string& userId) {
    auto redis = getRedisClient();
    auto result = redis->execCommandSync("GET", buildOnlineKey(userId));
    return !result.isNil() && result.asString() == "1";
}

void MessagingService::setOnlineStatus(const std::string& userId, bool status) {
    auto redis = getRedisClient();
    if (status) {
        redis->execCommandSync("SETEX", buildOnlineKey(userId), "300", "1");
    } else {
        redis->execCommandSync("DEL", buildOnlineKey(userId));
    }
}

bool MessagingService::getTypingStatus(const std::string& conversationId, const std::string& userId) {
    auto redis = getRedisClient();
    auto result = redis->execCommandSync("GET", buildTypingKey(conversationId, userId));
    return !result.isNil();
}

void MessagingService::setTypingStatus(const std::string& conversationId, const std::string& userId, bool isTyping) {
    auto redis = getRedisClient();
    if (isTyping) {
        redis->execCommandSync("SETEX", buildTypingKey(conversationId, userId), "30", "1");
    } else {
        redis->execCommandSync("DEL", buildTypingKey(conversationId, userId));
    }
}