#pragma once  
  
#include <string>  
#include <vector>  
#include <drogon/drogon.h>  
  
struct MessageData {  
    std::string id;  
    std::string senderId;  
    std::string receiverId;  
    std::string content;  
    std::string mediaUrl;  
    std::string voiceUrl;  
    std::string messageType;  
    std::string readAt;  
    std::string createdAt;  
    std::string username;  
    std::string avatarUrl;  
};  
  
struct ConversationData {  
    std::string id;  
    std::vector<std::string> participantIds;  
    std::string lastMessage;  
    int unreadCount;  
    std::string lastActivity;  
    std::string otherUserName;  
    std::string otherUserAvatar;  
}; 
class MessagingService {  
public:  
    MessagingService();  
    ~MessagingService();  
  
    MessageData sendMessage(const std::string& senderId, const std::string& receiverId,  
                            const std::string& content, const std::string& mediaUrl,  
                            const std::string& messageType);  
    std::vector<MessageData> getConversation(const std::string& userId1, const std::string& userId2,  
                                             int page, int limit);  
    std::vector<ConversationData> getConversations(const std::string& userId, int page, int limit);  
  
    void markAsRead(const std::string& userId, const std::string& conversationId);  
    int getUnreadCount(const std::string& userId);  
  
    void deleteMessage(const std::string& messageId, const std::string& userId);  
  
    bool isOnline(const std::string& userId);  
    void setOnlineStatus(const std::string& userId, bool status);  
  
    bool getTypingStatus(const std::string& conversationId, const std::string& userId);  
    void setTypingStatus(const std::string& conversationId, const std::string& userId, bool isTyping);  
  
private:  
    std::string ensureConversation(const std::string& userId1, const std::string& userId2);  
    bool isBlocked(const std::string& userId, const std::string& targetId);  
    MessageData rowToMessageData(const drogon::orm::Row& row);  
    std::string buildOnlineKey(const std::string& userId);  
    std::string buildTypingKey(const std::string& conversationId, const std::string& userId);  
  
    drogon::orm::DbClientPtr getDbClient();  
    drogon::nosql::RedisClientPtr getRedisClient();  
}; 
