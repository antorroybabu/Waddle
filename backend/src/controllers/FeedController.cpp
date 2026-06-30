#include "controllers/FeedController.h"
#include "services/FeedService.h"
#include <json/json.h>

using namespace drogon;

std::string FeedController::extractUserId(const HttpRequestPtr& req) {
    auto auth = req->getHeader("Authorization");
    if (auth.length() > 7 && auth.substr(0, 7) == "Bearer ") {
        return auth.substr(7);
    }
    return req->getHeader("X-User-Id");
}

HttpResponsePtr FeedController::makeJsonResponse(const Json::Value& json, HttpStatusCode code) {
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    return resp;
}

void FeedController::getFollowingFeed(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = extractUserId(req);
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto feed = feedService->getFollowingFeed(userId, page, limit);
        Json::Value response;
        for (const auto& p : feed.posts) {
            response["posts"].append(p.toJson());
        }
        response["page"] = feed.page;
        response["hasMore"] = feed.hasMore;
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void FeedController::getDiscoveryFeed(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = extractUserId(req);
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto feed = feedService->getDiscoveryFeed(userId, page, limit);
        Json::Value response;
        for (const auto& p : feed.posts) {
            response["posts"].append(p.toJson());
        }
        response["page"] = feed.page;
        response["hasMore"] = feed.hasMore;
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void FeedController::getTrendingTopics(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    try {
        auto topics = feedService->getTrendingTopics(10);
        Json::Value response;
        response["topics"] = Json::arrayValue;
        for (const auto& t : topics) {
            response["topics"].append(t);
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void FeedController::getTrendingPosts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto posts = feedService->getTrendingPosts(page, limit);
        Json::Value response;
        for (const auto& p : posts.posts) {
            response["posts"].append(p.toJson());
        }
        response["page"] = posts.page;
        response["hasMore"] = posts.hasMore;
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}