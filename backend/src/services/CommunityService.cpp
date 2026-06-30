#include "services/CommunityService.h"
#include "services/ContentService.h"
#include "config/AppConfig.h"
#include <drogon/drogon.h>
#include <json/json.h>
#include <sstream>

using namespace drogon;
using namespace drogon::orm;

CommunityService::CommunityService() {}
CommunityService::~CommunityService() {}

drogon::orm::DbClientPtr CommunityService::getDbClient() {
    return drogon::app().getDbClient();
}
drogon::nosql::RedisClientPtr CommunityService::getRedisClient() {
    return drogon::app().getRedisClient();
}

CommunityData CommunityService::rowToCommunityData(const Row& row, const std::string& userId) {
    CommunityData data;
    data.id = row["id"].as<std::string>();
    data.name = row["name"].as<std::string>();
    data.description = row["description"].as<std::string>();
    data.avatarUrl = row["avatar_url"].as<std::string>();
    data.coverUrl = row["cover_url"].as<std::string>();
    data.category = row["category"].as<std::string>();
    data.rules = row["rules"].as<std::string>();
    data.memberCount = row["member_count"].as<int>();
    data.postCount = row["post_count"].as<int>();
    data.isPrivate = row["is_private"].as<bool>();
    data.createdAt = row["created_at"].as<std::string>();
    
    if (row.columns() > 11) {
        data.ownerUsername = row["username"].as<std::string>();
        data.ownerAvatarUrl = row["avatar_url_owner"].as<std::string>();
    }
    
    // Check membership for requesting user
    if (!userId.empty()) {
        auto db = getDbClient();
        auto memberResult = db->execSqlSync(
            "SELECT role FROM community_members WHERE community_id = $1 AND user_id = $2",
            data.id, userId
        );
        if (!memberResult.empty()) {
            data.isJoined = true;
            data.isModerator = memberResult[0]["role"].as<std::string>() == "moderator" || 
                              memberResult[0]["role"].as<std::string>() == "owner";
        }
    }
    
    return data;
}

bool CommunityService::isModerator(const std::string& communityId, const std::string& userId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT role FROM community_members WHERE community_id = $1 AND user_id = $2 "
        "AND role IN ('moderator', 'owner')",
        communityId, userId
    );
    return !result.empty();
}

bool CommunityService::isMember(const std::string& communityId, const std::string& userId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT id FROM community_members WHERE community_id = $1 AND user_id = $2",
        communityId, userId
    );
    return !result.empty();
}

void CommunityService::updateMemberCount(const std::string& communityId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE communities SET member_count = "
        "(SELECT COUNT(*) FROM community_members WHERE community_id = $1) "
        "WHERE id = $1",
        communityId
    );
}

CommunityData CommunityService::createCommunity(const std::string& ownerId, const std::string& name,
                                                 const std::string& description, const std::string& category,
                                                 bool isPrivate, const std::string& rules) {
    auto db = getDbClient();
    
    if (name.length() < 3 || name.length() > 50) {
        throw std::runtime_error("Community name must be between 3 and 50 characters");
    }
    
    auto result = db->execSqlSync(
        "INSERT INTO communities (name, description, category, is_private, rules, owner_id) "
        "VALUES ($1, $2, $3, $4, $5, $6) RETURNING id, created_at",
        name, description, category, isPrivate, rules, ownerId
    );
    
    std::string communityId = result[0]["id"].as<std::string>();
    
    // Add owner as member with 'owner' role
    db->execSqlSync(
        "INSERT INTO community_members (community_id, user_id, role) VALUES ($1, $2, 'owner')",
        communityId, ownerId
    );
    
    updateMemberCount(communityId);
    
    LOG_INFO << "Community created: " << communityId << " by user " << ownerId;
    return getCommunity(communityId, ownerId);
}

CommunityData CommunityService::getCommunity(const std::string& communityId, const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT c.*, u.username, p.avatar_url as avatar_url_owner "
        "FROM communities c "
        "JOIN users u ON c.owner_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE c.id = $1",
        communityId
    );
    
    if (result.empty()) {
        throw std::runtime_error("Community not found");
    }
    
    return rowToCommunityData(result[0], userId);
}

CommunityData CommunityService::updateCommunity(const std::string& communityId, const std::string& userId,
                                                 const std::string& name, const std::string& description,
                                                 const std::string& rules) {
    auto db = getDbClient();
    
    auto checkResult = db->execSqlSync(
        "SELECT owner_id FROM communities WHERE id = $1",
        communityId
    );
    
    if (checkResult.empty()) {
        throw std::runtime_error("Community not found");
    }
    
    if (checkResult[0]["owner_id"].as<std::string>() != userId) {
        throw std::runtime_error("Only the community owner can update settings");
    }
    
    db->execSqlSync(
        "UPDATE communities SET name = $1, description = $2, rules = $3 WHERE id = $4",
        name, description, rules, communityId
    );
    
    return getCommunity(communityId, userId);
}

void CommunityService::deleteCommunity(const std::string& communityId, const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT owner_id FROM communities WHERE id = $1",
        communityId
    );
    
    if (result.empty()) {
        throw std::runtime_error("Community not found");
    }
    
    if (result[0]["owner_id"].as<std::string>() != userId) {
        throw std::runtime_error("Only the community owner can delete the community");
    }
    
    db->execSqlSync("DELETE FROM communities WHERE id = $1", communityId);
    LOG_INFO << "Community deleted: " << communityId;
}

void CommunityService::joinCommunity(const std::string& userId, const std::string& communityId) {
    auto db = getDbClient();
    
    if (isMember(communityId, userId)) {
        throw std::runtime_error("Already a member of this community");
    }
    
    auto community = db->execSqlSync(
        "SELECT is_private FROM communities WHERE id = $1",
        communityId
    );
    
    if (community.empty()) {
        throw std::runtime_error("Community not found");
    }
    
    if (community[0]["is_private"].as<bool>()) {
        // Send join request for private communities
        db->execSqlSync(
            "INSERT INTO join_requests (community_id, user_id, status) "
            "VALUES ($1, $2, 'pending') ON CONFLICT DO NOTHING",
            communityId, userId
        );
        LOG_INFO << "Join request sent: " << userId << " -> " << communityId;
    } else {
        // Direct join for public communities
        db->execSqlSync(
            "INSERT INTO community_members (community_id, user_id, role) VALUES ($1, $2, 'member')",
            communityId, userId
        );
        updateMemberCount(communityId);
        LOG_INFO << "User " << userId << " joined community " << communityId;
    }
}

void CommunityService::leaveCommunity(const std::string& userId, const std::string& communityId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT role FROM community_members WHERE community_id = $1 AND user_id = $2",
        communityId, userId
    );
    
    if (result.empty()) {
        throw std::runtime_error("Not a member of this community");
    }
    
    if (result[0]["role"].as<std::string>() == "owner") {
        throw std::runtime_error("Community owner cannot leave. Transfer ownership or delete the community.");
    }
    
    db->execSqlSync(
        "DELETE FROM community_members WHERE community_id = $1 AND user_id = $2",
        communityId, userId
    );
    
    updateMemberCount(communityId);
}

PaginatedResult CommunityService::getMembers(const std::string& communityId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) as total FROM community_members WHERE community_id = $1",
        communityId
    );
    int totalCount = countResult[0]["total"].as<int>();
    
    auto result = db->execSqlSync(
        "SELECT cm.role, u.id, u.username, p.display_name, p.avatar_url, u.is_verified, cm.created_at "
        "FROM community_members cm "
        "JOIN users u ON cm.user_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE cm.community_id = $1 "
        "ORDER BY cm.role DESC, cm.created_at ASC LIMIT $2 OFFSET $3",
        communityId, limit, offset
    );
    
    PaginatedResult paginated;
    paginated.totalCount = totalCount;
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < totalCount;
    // items contains rows that the caller can iterate over
    for (auto& row : result) {
        paginated.items.push_back(row);
    }
    
    return paginated;
}

void CommunityService::addModerator(const std::string& communityId, const std::string& adminId, const std::string& userId) {
    auto db = getDbClient();
    
    if (!isModerator(communityId, adminId)) {
        throw std::runtime_error("Not authorized to manage moderators");
    }
    
    if (!isMember(communityId, userId)) {
        throw std::runtime_error("User must be a member first");
    }
    
    db->execSqlSync(
        "UPDATE community_members SET role = 'moderator' "
        "WHERE community_id = $1 AND user_id = $2",
        communityId, userId
    );
}

void CommunityService::removeModerator(const std::string& communityId, const std::string& adminId, const std::string& userId) {
    auto db = getDbClient();
    
    // Only owner can remove moderators
    auto result = db->execSqlSync(
        "SELECT role FROM community_members WHERE community_id = $1 AND user_id = $2",
        communityId, adminId
    );
    
    if (result.empty() || result[0]["role"].as<std::string>() != "owner") {
        throw std::runtime_error("Only the community owner can remove moderators");
    }
    
    db->execSqlSync(
        "UPDATE community_members SET role = 'member' "
        "WHERE community_id = $1 AND user_id = $2",
        communityId, userId
    );
}

CommunityPost CommunityService::createPost(const std::string& communityId, const std::string& userId,
                                             const std::string& content, const std::vector<std::string>& mediaUrls) {
    auto db = getDbClient();
    
    if (!isMember(communityId, userId)) {
        throw std::runtime_error("Must be a member to post in this community");
    }
    
    if (content.length() > 10000) {
        throw std::runtime_error("Post content exceeds maximum length of 10000 characters");
    }
    
    auto result = db->execSqlSync(
        "INSERT INTO community_posts (community_id, user_id, content) "
        "VALUES ($1, $2, $3) RETURNING id, created_at",
        communityId, userId, content
    );
    
    std::string postId = result[0]["id"].as<std::string>();
    
    // Update post count
    db->execSqlSync(
        "UPDATE communities SET post_count = "
        "(SELECT COUNT(*) FROM community_posts WHERE community_id = $1) "
        "WHERE id = $1",
        communityId
    );
    
    // Get full post data
    auto postResult = db->execSqlSync(
        "SELECT cp.*, u.username, p.avatar_url "
        "FROM community_posts cp "
        "JOIN users u ON cp.user_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE cp.id = $1",
        postId
    );
    
    CommunityPost post;
    post.id = postResult[0]["id"].as<std::string>();
    post.communityId = postResult[0]["community_id"].as<std::string>();
    post.userId = postResult[0]["user_id"].as<std::string>();
    post.content = postResult[0]["content"].as<std::string>();
    post.likeCount = 0;
    post.commentCount = 0;
    post.createdAt = postResult[0]["created_at"].as<std::string>();
    post.username = postResult[0]["username"].as<std::string>();
    post.avatarUrl = postResult[0]["avatar_url"].as<std::string>();
    post.mediaUrls = mediaUrls;
    
    return post;
}

PaginatedPosts CommunityService::getCommunityPosts(const std::string& communityId, const std::string& userId,
                                                    int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    
    // Check if user can view posts (member check for private communities)
    auto community = db->execSqlSync(
        "SELECT is_private FROM communities WHERE id = $1",
        communityId
    );
    
    if (community.empty()) {
        throw std::runtime_error("Community not found");
    }
    
    if (community[0]["is_private"].as<bool>() && !isMember(communityId, userId)) {
        PaginatedPosts empty;
        return empty;
    }
    
    auto result = db->execSqlSync(
        "SELECT cp.*, u.username, p.avatar_url "
        "FROM community_posts cp "
        "JOIN users u ON cp.user_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE cp.community_id = $1 AND cp.is_archived = false "
        "ORDER BY cp.created_at DESC LIMIT $2 OFFSET $3",
        communityId, limit, offset
    );
    
    PaginatedPosts paginated;
    for (auto& row : result) {
        PostData postData;
        postData.id = row["id"].as<std::string>();
        postData.userId = row["user_id"].as<std::string>();
        postData.content = row["content"].as<std::string>();
        postData.createdAt = row["created_at"].as<std::string>();
        postData.username = row["username"].as<std::string>();
        postData.avatarUrl = row["avatar_url"].as<std::string>();
        postData.likeCount = row["like_count"].as<int>();
        postData.commentCount = row["comment_count"].as<int>();
        postData.contentType = "community_post";
        paginated.posts.push_back(postData);
    }
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) FROM community_posts WHERE community_id = $1 AND is_archived = false",
        communityId
    );
    
    paginated.totalCount = countResult[0][0].as<int>();
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < paginated.totalCount;
    
    return paginated;
}

PaginatedResult CommunityService::searchCommunities(const std::string& query, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    std::string searchQuery = "%" + query + "%";
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) as total FROM communities WHERE name ILIKE $1 OR description ILIKE $1",
        searchQuery
    );
    int totalCount = countResult[0]["total"].as<int>();
    
    auto result = db->execSqlSync(
        "SELECT c.*, u.username, p.avatar_url as avatar_url_owner "
        "FROM communities c "
        "JOIN users u ON c.owner_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE c.name ILIKE $1 OR c.description ILIKE $1 "
        "ORDER BY c.member_count DESC LIMIT $2 OFFSET $3",
        searchQuery, limit, offset
    );
    
    PaginatedResult paginated;
    for (auto& row : result) {
        paginated.items.push_back(row);
    }
    paginated.totalCount = totalCount;
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < totalCount;
    
    return paginated;
}

std::vector<CommunityData> CommunityService::getMyCommunities(const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT c.*, u.username, p.avatar_url as avatar_url_owner "
        "FROM communities c "
        "JOIN users u ON c.owner_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE c.id IN (SELECT community_id FROM community_members WHERE user_id = $1) "
        "ORDER BY c.member_count DESC",
        userId
    );
    
    std::vector<CommunityData> communities;
    for (auto& row : result) {
        communities.push_back(rowToCommunityData(row, userId));
    }
    return communities;
}

std::vector<CommunityData> CommunityService::getSuggestedCommunities(const std::string& userId, int limit) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT c.*, u.username, p.avatar_url as avatar_url_owner "
        "FROM communities c "
        "JOIN users u ON c.owner_id = u.id "
        "JOIN profiles p ON u.id = p.user_id "
        "WHERE c.id NOT IN (SELECT community_id FROM community_members WHERE user_id = $1) "
        "ORDER BY c.member_count DESC LIMIT $2",
        userId, limit
    );
    
    std::vector<CommunityData> communities;
    for (auto& row : result) {
        communities.push_back(rowToCommunityData(row, userId));
    }
    return communities;
}

void CommunityService::approveJoinRequest(const std::string& communityId, const std::string& moderatorId,
                                           const std::string& userId) {
    auto db = getDbClient();
    
    if (!isModerator(communityId, moderatorId)) {
        throw std::runtime_error("Not authorized to approve join requests");
    }
    
    db->execSqlSync(
        "UPDATE join_requests SET status = 'approved' "
        "WHERE community_id = $1 AND user_id = $2",
        communityId, userId
    );
    
    db->execSqlSync(
        "INSERT INTO community_members (community_id, user_id, role) VALUES ($1, $2, 'member')",
        communityId, userId
    );
    
    updateMemberCount(communityId);
}

void CommunityService::rejectJoinRequest(const std::string& communityId, const std::string& moderatorId,
                                          const std::string& userId) {
    auto db = getDbClient();
    
    if (!isModerator(communityId, moderatorId)) {
        throw std::runtime_error("Not authorized to reject join requests");
    }
    
    db->execSqlSync(
        "UPDATE join_requests SET status = 'rejected' "
        "WHERE community_id = $1 AND user_id = $2",
        communityId, userId
    );
}