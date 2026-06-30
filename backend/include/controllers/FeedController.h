#pragma once

#include <drogon/drogon.h>
#include "services/FeedService.h"

class FeedController : public drogon::HttpController<FeedController, false> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(FeedController::getFollowingFeed, "/api/feed/following", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(FeedController::getDiscoveryFeed, "/api/feed/discovery", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(FeedController::getTrendingTopics, "/api/feed/trending", drogon::Get);
        ADD_METHOD_TO(FeedController::getTrendingPosts, "/api/feed/trending/posts", drogon::Get);
    METHOD_LIST_END

    FeedController() : feedService(std::make_shared<FeedService>()) {}

    void getFollowingFeed(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getDiscoveryFeed(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getTrendingTopics(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getTrendingPosts(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<FeedService> feedService;

    std::string extractUserId(const drogon::HttpRequestPtr& req);
    drogon::HttpResponsePtr makeJsonResponse(const Json::Value& json, drogon::HttpStatusCode code = drogon::k200OK);
};