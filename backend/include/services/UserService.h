#pragma once

#include <string>
#include <vector>
#include <drogon/drogon.h>

struct UserProfile {
    std::string id;
    std::string userId;
    std::string displayName;
    std::string bio;
    std::string avatarUrl;
    std::string coverUrl;
    std::string website;
    std::string location;
    std::string birthday;
    std::string phone;
    std::string language;
    bool privacyFollowing;
    bool privacyLikes;
    bool showOnlineStatus;
    std::string allowMessagesFrom;
    std::string username;
    std::string role;
    bool isVerified;
    int followersCount;
    int followingCount;
    int postsCount;
    std::string createdAt;
};

struct UserStats {
    int followersCount;
    int followingCount;
    int postsCount;
    int totalLikes;
    int totalViews;
    std::string joinDate;
};

struct PaginatedResult {
    std::vector<UserProfile> items;
    int totalCount;
    int page;
    int limit;
    bool hasMore;
};

class UserService {
public:
    UserService();
    ~UserService();

    // Profile management
    UserProfile getUserProfile(const std::string& userId, const std::string& requesterId = "");
    UserProfile updateProfile(const std::string& userId, const UserProfile& profile);
    UserProfile getProfileByUsername(const std::string& username, const std::string& requesterId = "");
    
    // Social graph
    void followUser(const std::string& followerId, const std::string& followingId);
    void unfollowUser(const std::string& followerId, const std::string& followingId);
    bool isFollowing(const std::string& followerId, const std::string& followingId);
    PaginatedResult getFollowers(const std::string& userId, int page, int limit);
    PaginatedResult getFollowing(const std::string& userId, int page, int limit);
    std::vector<std::string> getFollowerIds(const std::string& userId);
    
    // Blocking
    void blockUser(const std::string& blockerId, const std::string& blockedId);
    void unblockUser(const std::string& blockerId, const std::string& blockedId);
    std::vector<UserProfile> getBlockedUsers(const std::string& userId);
    bool isBlocked(const std::string& userId, const std::string& targetId);
    std::vector<std::string> getBlockedUserIds(const std::string& userId);
    
    // Search
    PaginatedResult searchUsers(const std::string& query, int page, int limit);
    
    // Stats
    UserStats getUserStats(const std::string& userId);
    
    // Privacy
    void updatePrivacySettings(const std::string& userId, bool privacyFollowing, 
                               bool privacyLikes, bool showOnlineStatus,
                               const std::string& allowMessagesFrom);
    
    // Suggestions
    std::vector<UserProfile> getSuggestedUsers(const std::string& userId, int limit = 10);
    
    // Account management
    void deactivateAccount(const std::string& userId);
    void reactivateAccount(const std::string& userId);
    void deleteAccount(const std::string& userId);

private:
    UserProfile rowToProfile(const drogon::orm::Row& row);
    void invalidateProfileCache(const std::string& userId);
    std::string buildCacheKey(const std::string& prefix, const std::string& key);
    drogon::orm::DbClientPtr getDbClient();
    drogon::nosql::RedisClientPtr getRedisClient();
};