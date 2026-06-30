#include "services/FeedService.h"
#include "config/AppConfig.h"
#include <drogon/drogon.h>
#include <json/json.h>
#include <algorithm>
#include <ctime>

using namespace drogon;
using namespace drogon::orm;

FeedService::FeedService() {}
FeedService::~FeedService() {}

drogon::orm::DbClientPtr FeedService::getDbClient() {
    return drogon::app().getDbClient();
}
drogon::nosql::RedisClientPtr FeedService::getRedisClient() {
    return drogon::app().getRedisClient();
}

PaginatedPosts FeedService::getFollowingFeed(const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;

    auto result = db->execSqlSync(
        "SELECT p.*, u.username, pr.avatar_url, "
        "COUNT(DISTINCT l.id) as like_count, "
        "COUNT(DISTINCT c.id) as comment_count "
        "FROM posts p "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "LEFT JOIN likes l ON l.post_id = p.id AND l.like_type = 'post' "
        "LEFT JOIN comments c ON c.post_id = p.id "
        "WHERE (p.user_id IN (SELECT following_id FROM follows WHERE follower_id = $1) "
        "OR p.user_id = $1) "
        "AND p.is_archived = false "
        "GROUP BY p.id, u.username, pr.avatar_url "
        "ORDER BY p.created_at DESC LIMIT $2 OFFSET $3",
        userId, limit, offset
    );

    PaginatedPosts paginated;
    for (auto& row : result) {
        PostData post;
        post.id = row["id"].as<std::string>();
        post.userId = row["user_id"].as<std::string>();
        post.content = row["content"].as<std::string>();
        post.createdAt = row["created_at"].as<std::string>();
        post.username = row["username"].as<std::string>();
        post.avatarUrl = row["avatar_url"].as<std::string>();
        post.likeCount = row["like_count"].as<int>();
        post.commentCount = row["comment_count"].as<int>();
        post.contentType = "post";
        paginated.posts.push_back(post);
    }

    auto countResult = db->execSqlSync(
        "SELECT COUNT(*) FROM posts WHERE "
        "(user_id IN (SELECT following_id FROM follows WHERE follower_id = $1) OR user_id = $1) "
        "AND is_archived = false",
        userId
    );
    paginated.totalCount = countResult[0][0].as<int>();
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = (offset + limit) < paginated.totalCount;

    return paginated;
}

PaginatedPosts FeedService::getDiscoveryFeed(const std::string& userId, int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;

    // Discovery feed: popular posts from users with similar interests
    // Uses engagement signals: likes, recency, user interest
    auto result = db->execSqlSync(
        "SELECT p.*, u.username, pr.avatar_url, "
        "COUNT(DISTINCT l.id) as like_count, "
        "COUNT(DISTINCT c.id) as comment_count, "
        "(COUNT(DISTINCT l.id) * 2 + COUNT(DISTINCT c.id) * 3) as relevance_score "
        "FROM posts p "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "LEFT JOIN likes l ON l.post_id = p.id AND l.like_type = 'post' "
        "LEFT JOIN comments c ON c.post_id = p.id "
        "WHERE p.user_id NOT IN (SELECT following_id FROM follows WHERE follower_id = $1) "
        "AND p.user_id != $1 AND p.is_archived = false "
        "GROUP BY p.id, u.username, pr.avatar_url "
        "ORDER BY relevance_score DESC, p.created_at DESC LIMIT $2 OFFSET $3",
        userId, limit, offset
    );

    PaginatedPosts paginated;
    for (auto& row : result) {
        PostData post;
        post.id = row["id"].as<std::string>();
        post.userId = row["user_id"].as<std::string>();
        post.content = row["content"].as<std::string>();
        post.createdAt = row["created_at"].as<std::string>();
        post.username = row["username"].as<std::string>();
        post.avatarUrl = row["avatar_url"].as<std::string>();
        post.likeCount = row["like_count"].as<int>();
        post.commentCount = row["comment_count"].as<int>();
        post.contentType = "post";
        paginated.posts.push_back(post);
    }

    paginated.totalCount = static_cast<int>(paginated.posts.size());
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = !result.empty();

    return paginated;
}

std::vector<std::string> FeedService::getTrendingTopics(int limit) {
    auto db = getDbClient();

    // Extract trending topics from recent posts using hashtags
    auto result = db->execSqlSync(
        "SELECT SUBSTRING(content FROM '#\\w+') as hashtag, COUNT(*) as count "
        "FROM posts "
        "WHERE content ~ '#\\w+' AND created_at >= NOW() - INTERVAL '24 hours' "
        "GROUP BY hashtag "
        "ORDER BY count DESC LIMIT $1",
        limit
    );

    std::vector<std::string> topics;
    for (auto& row : result) {
        topics.push_back(row["hashtag"].as<std::string>());
    }

    return topics;
}

PaginatedPosts FeedService::getTrendingPosts(int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;

    // Trending posts based on engagement in last 24 hours
    auto result = db->execSqlSync(
        "SELECT p.*, u.username, pr.avatar_url, "
        "COUNT(DISTINCT l.id) as like_count, "
        "COUNT(DISTINCT c.id) as comment_count "
        "FROM posts p "
        "JOIN users u ON p.user_id = u.id "
        "JOIN profiles pr ON u.id = pr.user_id "
        "LEFT JOIN likes l ON l.post_id = p.id AND l.like_type = 'post' AND l.created_at >= NOW() - INTERVAL '24 hours' "
        "LEFT JOIN comments c ON c.post_id = p.id AND c.created_at >= NOW() - INTERVAL '24 hours' "
        "WHERE p.created_at >= NOW() - INTERVAL '48 hours' AND p.is_archived = false "
        "GROUP BY p.id, u.username, pr.avatar_url "
        "ORDER BY (COUNT(DISTINCT l.id) * 2 + COUNT(DISTINCT c.id) * 3) DESC, "
        "p.created_at DESC LIMIT $1 OFFSET $2",
        limit, offset
    );

    PaginatedPosts paginated;
    for (auto& row : result) {
        PostData post;
        post.id = row["id"].as<std::string>();
        post.userId = row["user_id"].as<std::string>();
        post.content = row["content"].as<std::string>();
        post.createdAt = row["created_at"].as<std::string>();
        post.username = row["username"].as<std::string>();
        post.avatarUrl = row["avatar_url"].as<std::string>();
        post.likeCount = row["like_count"].as<int>();
        post.commentCount = row["comment_count"].as<int>();
        post.contentType = "post";
        paginated.posts.push_back(post);
    }

    paginated.totalCount = static_cast<int>(paginated.posts.size());
    paginated.page = page;
    paginated.limit = limit;
    paginated.hasMore = !result.empty();

    return paginated;
}