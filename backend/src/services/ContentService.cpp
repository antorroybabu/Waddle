#include "services/ContentService.h"
#include "config/AppConfig.h"
#include <drogon/drogon.h>
#include <sstream>
#include <chrono>
#include <regex>

using namespace drogon;
using namespace drogon::orm;
using namespace drogon::nosql;

ContentService::ContentService() {}
ContentService::~ContentService() {}

drogon::orm::DbClientPtr ContentService::getDbClient() {
    return drogon::app().getDbClient();
}
drogon::nosql::RedisClientPtr ContentService::getRedisClient() {
    return drogon::app().getRedisClient();
}

std::string ContentService::buildFeedCacheKey(const std::string& userId, const std::string& type, int page) {
    return "feed:" + type + ":" + userId + ":page:" + std::to_string(page);
}

void ContentService::invalidateFeedCache(const std::string& userId) {
    auto redis = getRedisClient();
    for (int page = 1; page <= 5; page++) {
        redis->execCommandSync("DEL", buildFeedCacheKey(userId, "following", page));
    }
}

std::vector<std::string> ContentService::getBlockedUserIds(const std::string& userId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT blocked_id FROM blocks WHERE blocker_id = $1 "
        "UNION SELECT blocker_id FROM blocks WHERE blocked_id = $1",
        userId
    );
    std::vector<std::string> ids;
    for (auto& row : result) {
        ids.push_back(row[0].as<std::string>());
    }
    return ids;
}

PostData ContentService::rowToPostData(const Row& row, const std::string& userId) {
    PostData post;
    post.id = row["id"].as<std::string>();
    post.userId = row["user_id"].as<std::string>();
    post.content = row["content"].as<std::string>();
    post.contentType = row["content_type"].as<std::string>();
    post.visibility = row["visibility"].as<std::string>();
    post.likeCount = row["like_count"].as<int>();
    post.commentCount = row["comment_count"].as<int>();
    post.shareCount = row["share_count"].as<int>();
    post.bookmarkCount = row["bookmark_count"].as<int>();
    post.viewCount = row["view_count"].as<int>();
    post.isPinned = row["is_pinned"].as<bool>();
    post.createdAt = row["created_at"].as<std::string>();
    post.updatedAt = row["updated_at"].as<std::string>();
    
    // User info from JOIN
    if (row.columns() > 16) {
        post.username = row["username"].as<std::string>();
        post.displayName = row["display_name"].as<std::string>();
        post.avatarUrl = row["avatar_url"].as<std::string>();
        post.isVerified = row["is_verified"].as<bool>();
    }
    
    // Check if liked/bookmarked by current user
    if (!userId.empty()) {
        auto db = getDbClient();
        auto likeResult = db->execSqlSync(
            "SELECT id FROM likes WHERE user_id = $1 AND post_id = $2",
            userId, post.id
        );
        post.isLiked = !likeResult.empty();
        
        auto bookmarkResult = db->execSqlSync(
            "SELECT id FROM bookmarks WHERE user_id = $1 AND post_id = $2",
            userId, post.id
        );
        post.isBookmarked = !bookmarkResult.empty();
    }
    
    return post;
}

CommentData ContentService::rowToCommentData(const Row& row) {
    CommentData comment;
    comment.id = row["id"].as<std::string>();
    comment.postId = row["post_id"].as<std::string>();
    comment.userId = row["user_id"].as<std::string>();
    comment.content = row["content"].as<std::string>();
    comment.parentId = row["parent_id"].as<std::string>();
    comment.likeCount = row["like_count"].as<int>();
    comment.replyCount = row["reply_count"].as<int>();
    comment.createdAt = row["created_at"].as<std::string>();
    comment.updatedAt = row["updated_at"].as<std::string>();
    
    if (row.columns() > 9) {
        comment.username = row["username"].as<std::string>();
        comment.displayName = row["display_name"].as<std::string>();
        comment.avatarUrl = row["avatar_url"].as<std::string>();
    }
    
    return comment;
}

PostData ContentService::createPost(const std::string& userId, const std::string& content,
                                     const std::string& contentType, const std::string& visibility,
                                     const std::vector<std::string>& mediaUrls) {
    auto db = getDbClient();
    
    if (content.length() > 5000) {
        throw std::runtime_error("Content exceeds maximum length of 5000 characters");
    }
    
    auto result = db->execSqlSync(
        "INSERT INTO posts (user_id, content, content_type, visibility) "
        "VALUES ($1, $2, $3, $4) RETURNING id, created_at",
        userId, content, contentType, visibility
    );
    
    std::string postId = result[0]["id"].as<std::string>();
    
    // Attach media if provided
    for (size_t i = 0; i < mediaUrls.size(); i++) {
        db->execSqlSync(
            "INSERT INTO post_media (post_id, media_url, media_type, sort_order) "
            "VALUES ($1, $2, 'image', $3)",
            postId, mediaUrls[i], (int)i
        );
    }
    
    invalidateFeedCache(userId);
    LOG_INFO << "Post created: " << postId << " by user " << userId;
    
    return getPost(postId, userId);
}

PostData ContentService::getPost(const std::string& postId, const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT p.*, u.username, p2.display_name, p2.avatar_url, u.is_verified "
        "FROM posts p "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles p2 ON u.id = p2.user_id "
        "WHERE p.id = $1 AND p.is_archived = false",
        postId
    );
    
    if (result.empty()) {
        throw std::runtime_error("Post not found");
    }
    
    return rowToPostData(result[0], userId);
}

PostData ContentService::updatePost(const std::string& postId, const std::string& userId,
                                     const std::string& content, const std::string& visibility) {
    auto db = getDbClient();
    
    auto checkResult = db->execSqlSync(
        "SELECT user_id FROM posts WHERE id = $1",
        postId
    );
    
    if (checkResult.empty()) {
        throw std::runtime_error("Post not found");
    }
    
    if (checkResult[0]["user_id"].as<std::string>() != userId) {
        throw std::runtime_error("Unauthorized to edit this post");
    }
    
    db->execSqlSync(
        "UPDATE posts SET content = $1, visibility = $2, updated_at = NOW() WHERE id = $3",
        content, visibility, postId
    );
    
    invalidateFeedCache(userId);
    return getPost(postId, userId);
}

void ContentService::deletePost(const std::string& postId, const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT user_id FROM posts WHERE id = $1",
        postId
    );
    
    if (result.empty()) {
        throw std::runtime_error("Post not found");
    }
    
    if (result[0]["user_id"].as<std::string>() != userId) {
        // Could check for admin role here
        throw std::runtime_error("Unauthorized to delete this post");
    }
    
    db->execSqlSync(
        "UPDATE posts SET is_archived = true WHERE id = $1",
        postId
    );
    
    invalidateFeedCache(userId);
}

PaginatedPosts ContentService::getFollowingFeed(const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    auto blockedIds = getBlockedUserIds(userId);
    
    // Get posts from users the current user follows
    std::string query = 
        "SELECT p.*, u.username, pr.display_name, pr.avatar_url, u.is_verified "
        "FROM posts p "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "WHERE p.user_id IN (SELECT following_id FROM followers WHERE follower_id = $1) "
        "AND p.visibility IN ('public', 'followers') "
        "AND p.is_archived = false "
        "AND u.is_active = true ";
    
    // Exclude blocked users
    if (!blockedIds.empty()) {
        query += "AND p.user_id NOT IN (";
        for (size_t i = 0; i < blockedIds.size(); i++) {
            if (i > 0) query += ",";
            query += "'" + blockedIds[i] + "'";
        }
        query += ") ";
    }
    
    query += "ORDER BY p.created_at DESC LIMIT $2 OFFSET $3";
    
    auto result = db->execSqlSync(query, userId, limit, offset);
    
    PaginatedPosts paginated;
    for (auto& row : result) {
        paginated.posts.push_back(rowToPostData(row, userId));
    }
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) FROM posts WHERE user_id IN "
        "(SELECT following_id FROM followers WHERE follower_id = $1) "
        "AND visibility IN ('public', 'followers') AND is_archived = false",
        userId
    );
    
    paginated.totalCount = countResult[0][0].as<int>();
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < paginated.totalCount;
    
    return paginated;
}

PaginatedPosts ContentService::getDiscoveryFeed(const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    auto blockedIds = getBlockedUserIds(userId);
    
    std::string query = 
        "SELECT p.*, u.username, pr.display_name, pr.avatar_url, u.is_verified "
        "FROM posts p "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "WHERE p.visibility = 'public' "
        "AND p.is_archived = false "
        "AND u.is_active = true ";
    
    if (!blockedIds.empty()) {
        query += "AND p.user_id NOT IN (";
        for (size_t i = 0; i < blockedIds.size(); i++) {
            if (i > 0) query += ",";
            query += "'" + blockedIds[i] + "'";
        }
        query += ") ";
    }
    
    // Sort by engagement+recency
    query += "ORDER BY (p.like_count + p.comment_count * 2 + p.share_count * 3 + p.view_count * 0.1) DESC, "
             "p.created_at DESC LIMIT $1 OFFSET $2";
    
    auto result = db->execSqlSync(query, limit, offset);
    
    PaginatedPosts paginated;
    for (auto& row : result) {
        paginated.posts.push_back(rowToPostData(row, userId));
    }
    
    paginated.totalCount = paginated.posts.size() + (result.size() == limit ? 1 : 0);
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = result.size() == limit;
    
    return paginated;
}

PaginatedPosts ContentService::getUserFeed(const std::string& targetUserId, const std::string& viewerId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    
    std::string visibilityFilter = "p.visibility IN ('public', 'followers')";
    
    // If viewer is the target user, show all posts including private
    if (viewerId == targetUserId) {
        visibilityFilter = "1=1";
    } else {
        // Check if viewer follows target
        auto followResult = db->execSqlSync(
            "SELECT id FROM followers WHERE follower_id = $1 AND following_id = $2",
            viewerId, targetUserId
        );
        if (followResult.empty()) {
            visibilityFilter = "p.visibility = 'public'";
        }
        
        // Check if blocked
        auto blockResult = db->execSqlSync(
            "SELECT id FROM blocks WHERE (blocker_id = $1 AND blocked_id = $2) "
            "OR (blocker_id = $2 AND blocked_id = $1)",
            viewerId, targetUserId
        );
        if (!blockResult.empty()) {
            PaginatedPosts empty;
            return empty;
        }
    }
    
    auto result = db->execSqlSync(
        "SELECT p.*, u.username, pr.display_name, pr.avatar_url, u.is_verified "
        "FROM posts p "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "WHERE p.user_id = $1 AND " + visibilityFilter + " "
        "AND p.is_archived = false AND u.is_active = true "
        "ORDER BY p.is_pinned DESC, p.created_at DESC LIMIT $2 OFFSET $3",
        targetUserId, limit, offset
    );
    
    PaginatedPosts paginated;
    for (auto& row : result) {
        paginated.posts.push_back(rowToPostData(row, viewerId));
    }
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) FROM posts WHERE user_id = $1 AND " + visibilityFilter + " "
        "AND is_archived = false",
        targetUserId
    );
    
    paginated.totalCount = countResult[0][0].as<int>();
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < paginated.totalCount;
    
    return paginated;
}

void ContentService::likePost(const std::string& userId, const std::string& postId) {
    auto db = getDbClient();
    
    db->execSqlSync(
        "INSERT INTO likes (user_id, post_id) VALUES ($1, $2) ON CONFLICT DO NOTHING",
        userId, postId
    );
    
    updatePostCounters(postId);
}

void ContentService::unlikePost(const std::string& userId, const std::string& postId) {
    auto db = getDbClient();
    
    db->execSqlSync(
        "DELETE FROM likes WHERE user_id = $1 AND post_id = $2",
        userId, postId
    );
    
    updatePostCounters(postId);
}

bool ContentService::hasUserLiked(const std::string& userId, const std::string& postId) {
    auto db = getDbClient();
    auto result = db->execSqlSync(
        "SELECT id FROM likes WHERE user_id = $1 AND post_id = $2",
        userId, postId
    );
    return !result.empty();
}

CommentData ContentService::createComment(const std::string& userId, const std::string& postId,
                                           const std::string& content, const std::string& parentId) {
    auto db = getDbClient();
    
    if (content.length() > 2000) {
        throw std::runtime_error("Comment exceeds maximum length of 2000 characters");
    }
    
    auto result = db->execSqlSync(
        "INSERT INTO comments (post_id, user_id, content, parent_id) "
        "VALUES ($1, $2, $3, $4) RETURNING id, created_at",
        postId, userId, content, parentId.empty() ? nullptr : parentId
    );
    
    std::string commentId = result[0]["id"].as<std::string>();
    
    // Update comment count on post
    updatePostCounters(postId);
    
    // Get full comment data with user info
    auto commentResult = db->execSqlSync(
        "SELECT c.*, u.username, pr.display_name, pr.avatar_url "
        "FROM comments c "
        "JOIN users u ON c.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "WHERE c.id = $1",
        commentId
    );
    
    return rowToCommentData(commentResult[0]);
}

PaginatedComments ContentService::getComments(const std::string& postId, const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    
    auto result = db->execSqlSync(
        "SELECT c.*, u.username, pr.display_name, pr.avatar_url "
        "FROM comments c "
        "JOIN users u ON c.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "WHERE c.post_id = $1 AND c.parent_id IS NULL "
        "ORDER BY c.created_at DESC LIMIT $2 OFFSET $3",
        postId, limit, offset
    );
    
    PaginatedComments paginated;
    for (auto& row : result) {
        paginated.comments.push_back(rowToCommentData(row));
    }
    
    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) FROM comments WHERE post_id = $1 AND parent_id IS NULL",
        postId
    );
    
    paginated.totalCount = countResult[0][0].as<int>();
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < paginated.totalCount;
    
    return paginated;
}

void ContentService::deleteComment(const std::string& commentId, const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT user_id, post_id FROM comments WHERE id = $1",
        commentId
    );
    
    if (result.empty()) {
        throw std::runtime_error("Comment not found");
    }
    
    if (result[0]["user_id"].as<std::string>() != userId) {
        throw std::runtime_error("Unauthorized to delete this comment");
    }
    
    std::string postId = result[0]["post_id"].as<std::string>();
    
    // Soft delete or hard delete replies too
    db->execSqlSync("DELETE FROM comments WHERE id = $1 OR parent_id = $1", commentId);
    updatePostCounters(postId);
}

void ContentService::sharePost(const std::string& userId, const std::string& postId) {
    auto db = getDbClient();
    
    db->execSqlSync(
        "INSERT INTO shares (user_id, post_id) VALUES ($1, $2) ON CONFLICT DO NOTHING",
        userId, postId
    );
    
    updatePostCounters(postId);
}

void ContentService::bookmarkPost(const std::string& userId, const std::string& postId) {
    auto db = getDbClient();
    
    db->execSqlSync(
        "INSERT INTO bookmarks (user_id, post_id) VALUES ($1, $2) ON CONFLICT DO NOTHING",
        userId, postId
    );
    
    updatePostCounters(postId);
}

void ContentService::removeBookmark(const std::string& userId, const std::string& postId) {
    auto db = getDbClient();
    db->execSqlSync(
        "DELETE FROM bookmarks WHERE user_id = $1 AND post_id = $2",
        userId, postId
    );
    updatePostCounters(postId);
}

PaginatedPosts ContentService::getBookmarks(const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    
    auto result = db->execSqlSync(
        "SELECT p.*, u.username, pr.display_name, pr.avatar_url, u.is_verified "
        "FROM bookmarks b "
        "JOIN posts p ON b.post_id = p.id "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "WHERE b.user_id = $1 AND p.is_archived = false "
        "ORDER BY b.created_at DESC LIMIT $2 OFFSET $3",
        userId, limit, offset
    );
    
    PaginatedPosts paginated;
    for (auto& row : result) {
        paginated.posts.push_back(rowToPostData(row, userId));
    }
    
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = result.size() == limit;
    
    return paginated;
}

std::vector<TrendingTopic> ContentService::getTrendingTopics(int limit) {
    auto db = getDbClient();
    
    // Extract hashtags from recent posts
    auto result = db->execSqlSync(
        "SELECT unnest(regexp_matches(content, '#([A-Za-z0-9_]+)', 'g')) as topic, "
        "COUNT(*) as post_count "
        "FROM posts "
        "WHERE created_at > NOW() - INTERVAL '24 hours' "
        "AND is_archived = false "
        "GROUP BY topic "
        "ORDER BY post_count DESC LIMIT $1",
        limit
    );
    
    std::vector<TrendingTopic> topics;
    for (auto& row : result) {
        TrendingTopic topic;
        topic.topic = "#" + row["topic"].as<std::string>();
        topic.postCount = row["post_count"].as<int>();
        topic.category = "trending";
        topics.push_back(topic);
    }
    
    return topics;
}

PaginatedPosts ContentService::searchPosts(const std::string& query, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;
    std::string searchQuery = "%" + query + "%";
    
    auto result = db->execSqlSync(
        "SELECT p.*, u.username, pr.display_name, pr.avatar_url, u.is_verified "
        "FROM posts p "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "WHERE (p.content ILIKE $1 OR p.id IN "
        "(SELECT post_id FROM comments WHERE content ILIKE $1)) "
        "AND p.visibility = 'public' AND p.is_archived = false AND u.is_active = true "
        "ORDER BY (p.like_count + p.comment_count) DESC, p.created_at DESC "
        "LIMIT $2 OFFSET $3",
        searchQuery, limit, offset
    );
    
    PaginatedPosts paginated;
    for (auto& row : result) {
        paginated.posts.push_back(rowToPostData(row));
    }
    
    paginated.totalCount = paginated.posts.size() + (result.size() == limit ? 1 : 0);
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = result.size() == limit;
    
    return paginated;
}

void ContentService::incrementViewCount(const std::string& postId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE posts SET view_count = view_count + 1 WHERE id = $1",
        postId
    );
}

void ContentService::updatePostCounters(const std::string& postId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE posts SET "
        "like_count = (SELECT COUNT(*) FROM likes WHERE post_id = $1), "
        "comment_count = (SELECT COUNT(*) FROM comments WHERE post_id = $1), "
        "share_count = (SELECT COUNT(*) FROM shares WHERE post_id = $1), "
        "bookmark_count = (SELECT COUNT(*) FROM bookmarks WHERE post_id = $1) "
        "WHERE id = $1",
        postId
    );
}