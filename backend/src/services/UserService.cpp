#include "services/UserService.h"
#include "config/AppConfig.h"
#include <drogon/drogon.h>
#include <sstream>
#include <chrono>
#include <json/json.h>

using namespace drogon;
using namespace drogon::orm;

UserService::UserService() {}
UserService::~UserService() {}

drogon::orm::DbClientPtr UserService::getDbClient() {
    return drogon::app().getDbClient();
}
drogon::nosql::RedisClientPtr UserService::getRedisClient() {
    return drogon::app().getRedisClient();
}

std::string UserService::buildCacheKey(const std::string& prefix, const std::string& key) {
    return "profile:" + prefix + ":" + key;
}

void UserService::invalidateProfileCache(const std::string& userId) {
    auto redis = getRedisClient();
    redis->execCommandSync("DEL",
        buildCacheKey("user", userId),
        buildCacheKey("id", userId));
}

UserProfile UserService::rowToProfile(const Row& row) {
    UserProfile profile;
    profile.id = row["pid"].as<std::string>();
    profile.userId = row["user_id"].as<std::string>();
    profile.displayName = row["display_name"].as<std::string>();
    profile.bio = row["bio"].as<std::string>();
    profile.avatarUrl = row["avatar_url"].as<std::string>();
    profile.coverUrl = row["cover_url"].as<std::string>();
    profile.website = row["website"].as<std::string>();
    profile.location = row["location"].as<std::string>();
    profile.birthday = row["birthday"].as<std::string>();
    profile.phone = row["phone"].as<std::string>();
    profile.language = row["language"].as<std::string>();
    profile.privacyFollowing = row["privacy_following"].as<bool>();
    profile.privacyLikes = row["privacy_likes"].as<bool>();
    profile.showOnlineStatus = row["show_online_status"].as<bool>();
    profile.allowMessagesFrom = row["allow_messages_from"].as<std::string>();
    profile.username = row["username"].as<std::string>();
    profile.role = row["role"].as<std::string>();
    profile.isVerified = row["is_verified"].as<bool>();
    profile.followersCount = row["followers_count"].as<int>();
    profile.followingCount = row["following_count"].as<int>();
    profile.postsCount = row["posts_count"].as<int>();
    profile.createdAt = row["created_at"].as<std::string>();
    return profile;
}

UserProfile UserService::getUserProfile(const std::string& userId, const std::string& requesterId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT p.id as pid, p.user_id, p.display_name, p.bio, p.avatar_url, p.cover_url, "
        "p.website, p.location, p.birthday, p.phone, p.language, "
        "p.privacy_following, p.privacy_likes, p.show_online_status, p.allow_messages_from, "
        "u.username, u.role, u.is_verified, u.created_at, "
        "(SELECT COUNT(*) FROM followers WHERE following_id = u.id) as followers_count, "
        "(SELECT COUNT(*) FROM followers WHERE follower_id = u.id) as following_count, "
        "(SELECT COUNT(*) FROM posts WHERE user_id = u.id AND is_archived = false) as posts_count "
        "FROM profiles p JOIN users u ON p.user_id = u.id "
        "WHERE u.id = $1 AND u.is_active = true",
        userId
    );
    
    if (result.empty()) {
        throw std::runtime_error("User not found");
    }
    
    return rowToProfile(result[0]);
}

UserProfile UserService::getProfileByUsername(const std::string& username, const std::string& requesterId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT u.id FROM users WHERE username = $1 AND is_active = true",
        username
    );
    
    if (result.empty()) {
        throw std::runtime_error("User not found");
    }
    
    std::string userId = result[0]["id"].as<std::string>();
    return getUserProfile(userId, requesterId);
}

UserProfile UserService::updateProfile(const std::string& userId, const UserProfile& profile) {
    auto db = getDbClient();
    
    db->execSqlSync(
        "UPDATE profiles SET display_name = $1, bio = $2, avatar_url = $3, cover_url = $4, "
        "website = $5, location = $6, birthday = $7, phone = $8, language = $9 "
        "WHERE user_id = $10",
        profile.displayName, profile.bio, profile.avatarUrl, profile.coverUrl,
        profile.website, profile.location, profile.birthday, profile.phone,
        profile.language, userId
    );
    
    invalidateProfileCache(userId);
    return getUserProfile(userId);
}

void UserService::followUser(const std::string& followerId, const std::string& followingId) {
    if (followerId == followingId) {
        throw std::runtime_error("Cannot follow yourself");
    }
    
    auto db = getDbClient();
    
    // Check if already following
    auto existing = db->execSqlSync(
        "SELECT id FROM followers WHERE follower_id = $1 AND following_id = $2",
        followerId, followingId
    );
    
    if (!existing.empty()) {
        throw std::runtime_error("Already following this user");
    }
    
    // Check if blocked
    if (isBlocked(followingId, followerId)) {
        throw std::runtime_error("Cannot follow this user");
    }
    
    db->execSqlSync(
        "INSERT INTO followers (follower_id, following_id) VALUES ($1, $2)",
        followerId, followingId
    );
    
    invalidateProfileCache(followerId);
    invalidateProfileCache(followingId);
    
    LOG_INFO << "User " << followerId << " followed user " << followingId;
}

void UserService::unfollowUser(const std::string& followerId, const std::string& followingId) {
    auto db = getDbClient();
    db->execSqlSync(
        "DELETE FROM followers WHERE follower_id = $1 AND following_id = $2",
        followerId, followingId
    );
    
    invalidateProfileCache(followerId);
    invalidateProfileCache(followingId);
}

bool UserService::isFollowing(const std::string& followerId, const std::string& followingId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT id FROM followers WHERE follower_id = $1 AND following_id = $2",
        followerId, followingId
    );
    return !result.empty();
}

PaginatedResult UserService::getFollowers(const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) as total FROM followers WHERE following_id = $1",
        userId
    );
    int totalCount = countResult[0]["total"].as<int>();
    
    auto result = db->execSqlSync(
        "SELECT p.id as pid, p.user_id, p.display_name, p.bio, p.avatar_url, p.cover_url, "
        "p.website, p.location, p.birthday, p.phone, p.language, "
        "p.privacy_following, p.privacy_likes, p.show_online_status, p.allow_messages_from, "
        "u.username, u.role, u.is_verified, u.created_at, "
        "(SELECT COUNT(*) FROM followers WHERE following_id = u.id) as followers_count, "
        "(SELECT COUNT(*) FROM followers WHERE follower_id = u.id) as following_count, "
        "(SELECT COUNT(*) FROM posts WHERE user_id = u.id AND is_archived = false) as posts_count "
        "FROM followers f "
        "JOIN users u ON f.follower_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE f.following_id = $1 AND u.is_active = true "
        "ORDER BY f.created_at DESC LIMIT $2 OFFSET $3",
        userId, limit, offset
    );
    
    PaginatedResult paginated;
    for (auto& row : result) {
        paginated.items.push_back(rowToProfile(row));
    }
    paginated.totalCount = totalCount;
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < totalCount;
    
    return paginated;
}

PaginatedResult UserService::getFollowing(const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) as total FROM followers WHERE follower_id = $1",
        userId
    );
    int totalCount = countResult[0]["total"].as<int>();
    
    auto result = db->execSqlSync(
        "SELECT p.id as pid, p.user_id, p.display_name, p.bio, p.avatar_url, p.cover_url, "
        "p.website, p.location, p.birthday, p.phone, p.language, "
        "p.privacy_following, p.privacy_likes, p.show_online_status, p.allow_messages_from, "
        "u.username, u.role, u.is_verified, u.created_at, "
        "(SELECT COUNT(*) FROM followers WHERE following_id = u.id) as followers_count, "
        "(SELECT COUNT(*) FROM followers WHERE follower_id = u.id) as following_count, "
        "(SELECT COUNT(*) FROM posts WHERE user_id = u.id AND is_archived = false) as posts_count "
        "FROM followers f "
        "JOIN users u ON f.following_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE f.follower_id = $1 AND u.is_active = true "
        "ORDER BY f.created_at DESC LIMIT $2 OFFSET $3",
        userId, limit, offset
    );
    
    PaginatedResult paginated;
    for (auto& row : result) {
        paginated.items.push_back(rowToProfile(row));
    }
    paginated.totalCount = totalCount;
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < totalCount;
    
    return paginated;
}

std::vector<std::string> UserService::getFollowerIds(const std::string& userId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT follower_id FROM followers WHERE following_id = $1",
        userId
    );
    
    std::vector<std::string> ids;
    for (auto& row : result) {
        ids.push_back(row["follower_id"].as<std::string>());
    }
    return ids;
}

void UserService::blockUser(const std::string& blockerId, const std::string& blockedId) {
    if (blockerId == blockedId) {
        throw std::runtime_error("Cannot block yourself");
    }
    
    auto db = getDbClient();
    
    // Remove any follow relationships
    db->execSqlSync("DELETE FROM followers WHERE follower_id = $1 AND following_id = $2", blockerId, blockedId);
    db->execSqlSync("DELETE FROM followers WHERE follower_id = $2 AND following_id = $1", blockerId, blockedId);
    
    // Add block
    db->execSqlSync(
        "INSERT INTO blocks (blocker_id, blocked_id) VALUES ($1, $2) "
        "ON CONFLICT (blocker_id, blocked_id) DO NOTHING",
        blockerId, blockedId
    );
    
    LOG_INFO << "User " << blockerId << " blocked user " << blockedId;
}

void UserService::unblockUser(const std::string& blockerId, const std::string& blockedId) {
    auto db = getDbClient();
    db->execSqlSync(
        "DELETE FROM blocks WHERE blocker_id = $1 AND blocked_id = $2",
        blockerId, blockedId
    );
}

std::vector<UserProfile> UserService::getBlockedUsers(const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT p.id as pid, p.user_id, p.display_name, p.bio, p.avatar_url, p.cover_url, "
        "p.website, p.location, p.birthday, p.phone, p.language, "
        "p.privacy_following, p.privacy_likes, p.show_online_status, p.allow_messages_from, "
        "u.username, u.role, u.is_verified, u.created_at, "
        "(SELECT COUNT(*) FROM followers WHERE following_id = u.id) as followers_count, "
        "(SELECT COUNT(*) FROM followers WHERE follower_id = u.id) as following_count, "
        "(SELECT COUNT(*) FROM posts WHERE user_id = u.id AND is_archived = false) as posts_count "
        "FROM blocks b "
        "JOIN users u ON b.blocked_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE b.blocker_id = $1",
        userId
    );
    
    std::vector<UserProfile> profiles;
    for (auto& row : result) {
        profiles.push_back(rowToProfile(row));
    }
    return profiles;
}

bool UserService::isBlocked(const std::string& userId, const std::string& targetId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT id FROM blocks WHERE (blocker_id = $1 AND blocked_id = $2) "
        "OR (blocker_id = $2 AND blocked_id = $1)",
        userId, targetId
    );
    return !result.empty();
}

std::vector<std::string> UserService::getBlockedUserIds(const std::string& userId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT blocked_id FROM blocks WHERE blocker_id = $1",
        userId
    );
    
    std::vector<std::string> ids;
    for (auto& row : result) {
        ids.push_back(row["blocked_id"].as<std::string>());
    }
    return ids;
}

PaginatedResult UserService::searchUsers(const std::string& query, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    std::string searchQuery = "%" + query + "%";
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) as total FROM users u JOIN profiles p ON u.id = p.user_id "
        "WHERE (u.username ILIKE $1 OR p.display_name ILIKE $1) AND u.is_active = true",
        searchQuery
    );
    int totalCount = countResult[0]["total"].as<int>();
    
    auto result = db->execSqlSync(
        "SELECT p.id as pid, p.user_id, p.display_name, p.bio, p.avatar_url, p.cover_url, "
        "p.website, p.location, p.birthday, p.phone, p.language, "
        "p.privacy_following, p.privacy_likes, p.show_online_status, p.allow_messages_from, "
        "u.username, u.role, u.is_verified, u.created_at, "
        "(SELECT COUNT(*) FROM followers WHERE following_id = u.id) as followers_count, "
        "(SELECT COUNT(*) FROM followers WHERE follower_id = u.id) as following_count, "
        "(SELECT COUNT(*) FROM posts WHERE user_id = u.id AND is_archived = false) as posts_count "
        "FROM users u JOIN profiles p ON u.id = p.user_id "
        "WHERE (u.username ILIKE $1 OR p.display_name ILIKE $1) AND u.is_active = true "
        "ORDER BY followers_count DESC LIMIT $2 OFFSET $3",
        searchQuery, limit, offset
    );
    
    PaginatedResult paginated;
    for (auto& row : result) {
        paginated.items.push_back(rowToProfile(row));
    }
    paginated.totalCount = totalCount;
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < totalCount;
    
    return paginated;
}

UserStats UserService::getUserStats(const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT "
        "(SELECT COUNT(*) FROM followers WHERE following_id = $1) as followers_count, "
        "(SELECT COUNT(*) FROM followers WHERE follower_id = $1) as following_count, "
        "(SELECT COUNT(*) FROM posts WHERE user_id = $1 AND is_archived = false) as posts_count, "
        "(SELECT COALESCE(SUM(like_count), 0) FROM posts WHERE user_id = $1) as total_likes, "
        "(SELECT COALESCE(SUM(view_count), 0) FROM posts WHERE user_id = $1) as total_views, "
        "(SELECT created_at FROM users WHERE id = $1) as join_date",
        userId
    );
    
    UserStats stats;
    stats.followersCount = result[0]["followers_count"].as<int>();
    stats.followingCount = result[0]["following_count"].as<int>();
    stats.postsCount = result[0]["posts_count"].as<int>();
    stats.totalLikes = result[0]["total_likes"].as<int>();
    stats.totalViews = result[0]["total_views"].as<int>();
    stats.joinDate = result[0]["join_date"].as<std::string>();
    
    return stats;
}

void UserService::updatePrivacySettings(const std::string& userId, bool privacyFollowing,
                                         bool privacyLikes, bool showOnlineStatus,
                                         const std::string& allowMessagesFrom) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE profiles SET privacy_following = $1, privacy_likes = $2, "
        "show_online_status = $3, allow_messages_from = $4 WHERE user_id = $5",
        privacyFollowing, privacyLikes, showOnlineStatus, allowMessagesFrom, userId
    );
    invalidateProfileCache(userId);
}

std::vector<UserProfile> UserService::getSuggestedUsers(const std::string& userId, int limit) {
    auto db = getDbClient();
    
    // Find users that the people you follow also follow (collaborative filtering)
    auto result = db->execSqlSync(
        "SELECT DISTINCT p.id as pid, p.user_id, p.display_name, p.bio, p.avatar_url, p.cover_url, "
        "p.website, p.location, p.birthday, p.phone, p.language, "
        "p.privacy_following, p.privacy_likes, p.show_online_status, p.allow_messages_from, "
        "u.username, u.role, u.is_verified, u.created_at, "
        "(SELECT COUNT(*) FROM followers WHERE following_id = u.id) as followers_count, "
        "(SELECT COUNT(*) FROM followers WHERE follower_id = u.id) as following_count, "
        "(SELECT COUNT(*) FROM posts WHERE user_id = u.id AND is_archived = false) as posts_count "
        "FROM followers f1 "
        "JOIN followers f2 ON f1.following_id = f2.follower_id "
        "JOIN users u ON f2.following_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE f1.follower_id = $1 "
        "AND f2.following_id NOT IN (SELECT following_id FROM followers WHERE follower_id = $1) "
        "AND f2.following_id != $1 "
        "AND u.is_active = true "
        "GROUP BY p.id, p.user_id, p.display_name, p.bio, p.avatar_url, p.cover_url, "
        "p.website, p.location, p.birthday, p.phone, p.language, "
        "p.privacy_following, p.privacy_likes, p.show_online_status, p.allow_messages_from, "
        "u.username, u.role, u.is_verified, u.created_at "
        "ORDER BY followers_count DESC LIMIT $2",
        userId, limit
    );
    
    std::vector<UserProfile> profiles;
    for (auto& row : result) {
        profiles.push_back(rowToProfile(row));
    }
    return profiles;
}

void UserService::deactivateAccount(const std::string& userId) {
    auto db = getDbClient();
    db->execSqlSync("UPDATE users SET is_active = false WHERE id = $1", userId);
    invalidateProfileCache(userId);
}

void UserService::reactivateAccount(const std::string& userId) {
    auto db = getDbClient();
    db->execSqlSync("UPDATE users SET is_active = true WHERE id = $1", userId);
    invalidateProfileCache(userId);
}

void UserService::deleteAccount(const std::string& userId) {
    auto db = getDbClient();
    // Foreign key cascades handle related records
    db->execSqlSync("DELETE FROM users WHERE id = $1", userId);
    invalidateProfileCache(userId);
}