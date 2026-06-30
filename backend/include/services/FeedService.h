#pragma once

#include <string>
#include <vector>
#include <drogon/drogon.h>
#include "services/ContentService.h"

class FeedService {
public:
    FeedService();
    ~FeedService();

    PaginatedPosts getFollowingFeed(const std::string& userId, int page, int limit);
    PaginatedPosts getDiscoveryFeed(const std::string& userId, int page, int limit);
    std::vector<std::string> getTrendingTopics(int limit = 10);
    PaginatedPosts getTrendingPosts(int page, int limit);

private:
    drogon::orm::DbClientPtr getDbClient();
    drogon::nosql::RedisClientPtr getRedisClient();
};