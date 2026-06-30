#pragma once

#include <string>
#include <vector>
#include <drogon/drogon.h>

struct CommunityData {
    std::string id;
    std::string name;
    std::string description;
    std::string avatarUrl;
    std::string coverUrl;
    std::string category;
    std::string rules;
    int memberCount;
    int postCount;
    bool isPrivate;
    bool isJoined;
    bool isModerator;
    std::string createdAt;
    std::string ownerUsername;
    std::string ownerAvatarUrl;
};

struct CommunityPost {
    std::string id;
    std::string communityId;
    std::string userId;
    std::string content;
    std::vector<std::string> mediaUrls;
    int likeCount;
    int commentCount;
    std::string createdAt;
    std::string username;
    std::string avatarUrl;
};

struct PaginatedResult {
    std::vector<drogon::orm::Row> items;
    int totalCount;
    int page;
    int limit;
    bool hasMore;
};

class CommunityService {
public:
    CommunityService();
    ~CommunityService();

    CommunityData createCommunity(const std::string& ownerId, const std::string& name,
                                  const std::string& description, const std::string& category,
                                  bool isPrivate, const std::string& rules);
    CommunityData getCommunity(const std::string& communityId, const std::string& userId);
    CommunityData updateCommunity(const std::string& communityId, const std::string& userId,
                                  const std::string& name, const std::string& description,
                                  const std::string& rules);
    void deleteCommunity(const std::string& communityId, const std::string& userId);

    void joinCommunity(const std::string& userId, const std::string& communityId);
    void leaveCommunity(const std::string& userId, const std::string& communityId);
    PaginatedResult getMembers(const std::string& communityId, int page, int limit);

    void addModerator(const std::string& communityId, const std::string& adminId, const std::string& userId);
    void removeModerator(const std::string& communityId, const std::string& adminId, const std::string& userId);

    CommunityPost createPost(const std::string& communityId, const std::string& userId,
                             const std::string& content, const std::vector<std::string>& mediaUrls);
    PaginatedPosts getCommunityPosts(const std::string& communityId, const std::string& userId, int page, int limit);

    PaginatedResult searchCommunities(const std::string& query, int page, int limit);
    std::vector<CommunityData> getMyCommunities(const std::string& userId);
    std::vector<CommunityData> getSuggestedCommunities(const std::string& userId, int limit = 10);

    void approveJoinRequest(const std::string& communityId, const std::string& moderatorId, const std::string& userId);
    void rejectJoinRequest(const std::string& communityId, const std::string& moderatorId, const std::string& userId);

private:
    CommunityData rowToCommunityData(const drogon::orm::Row& row, const std::string& userId = "");
    bool isModerator(const std::string& communityId, const std::string& userId);
    bool isMember(const std::string& communityId, const std::string& userId);
    void updateMemberCount(const std::string& communityId);
    drogon::orm::DbClientPtr getDbClient();
    drogon::nosql::RedisClientPtr getRedisClient();
};