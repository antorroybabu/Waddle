#pragma once

#include <drogon/drogon.h>
#include "services/CommunityService.h"

class CommunityController : public drogon::HttpController<CommunityController, false> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(CommunityController::listCommunities, "/api/communities", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::createCommunity, "/api/communities", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::getCommunity, "/api/communities/{id}", drogon::Get);
        ADD_METHOD_TO(CommunityController::updateCommunity, "/api/communities/{id}", drogon::Put, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::deleteCommunity, "/api/communities/{id}", drogon::Delete, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::joinCommunity, "/api/communities/{id}/join", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::leaveCommunity, "/api/communities/{id}/leave", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::getMembers, "/api/communities/{id}/members", drogon::Get);
        ADD_METHOD_TO(CommunityController::getCommunityPosts, "/api/communities/{id}/posts", drogon::Get);
        ADD_METHOD_TO(CommunityController::createCommunityPost, "/api/communities/{id}/posts", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::addModerator, "/api/communities/{id}/moderators", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::removeModerator, "/api/communities/{id}/moderators/{userId}", drogon::Delete, "AuthMiddleware");
        ADD_METHOD_TO(CommunityController::getSuggestedCommunities, "/api/communities/suggested", drogon::Get, "AuthMiddleware");
    METHOD_LIST_END

    CommunityController() : communityService(std::make_shared<CommunityService>()) {}

    void listCommunities(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void createCommunity(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getCommunity(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void updateCommunity(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void deleteCommunity(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void joinCommunity(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void leaveCommunity(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getMembers(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getCommunityPosts(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void createCommunityPost(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void addModerator(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void removeModerator(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id, const std::string& userId);
    void getSuggestedCommunities(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<CommunityService> communityService;

    std::string extractUserId(const drogon::HttpRequestPtr& req);
    drogon::HttpResponsePtr makeJsonResponse(const Json::Value& json, drogon::HttpStatusCode code = drogon::k200OK);
};