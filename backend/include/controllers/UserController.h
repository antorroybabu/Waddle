#pragma once

#include <drogon/drogon.h>
#include "services/UserService.h"

class UserController : public drogon::HttpController<UserController, false> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(UserController::getUser, "/api/users/{id}", drogon::Get);
        ADD_METHOD_TO(UserController::updateProfile, "/api/users/{id}", drogon::Put, "AuthMiddleware");
        ADD_METHOD_TO(UserController::followUser, "/api/users/{id}/follow", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(UserController::unfollowUser, "/api/users/{id}/follow", drogon::Delete, "AuthMiddleware");
        ADD_METHOD_TO(UserController::getFollowers, "/api/users/{id}/followers", drogon::Get);
        ADD_METHOD_TO(UserController::getFollowing, "/api/users/{id}/following", drogon::Get);
        ADD_METHOD_TO(UserController::blockUser, "/api/users/{id}/block", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(UserController::unblockUser, "/api/users/{id}/block", drogon::Delete, "AuthMiddleware");
        ADD_METHOD_TO(UserController::searchUsers, "/api/users/search", drogon::Get);
        ADD_METHOD_TO(UserController::updateSettings, "/api/users/{id}/settings", drogon::Put, "AuthMiddleware");
        ADD_METHOD_TO(UserController::getSuggestedUsers, "/api/users/suggested", drogon::Get, "AuthMiddleware");
    METHOD_LIST_END

    UserController() : userService(std::make_shared<UserService>()) {}

    void getUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void updateProfile(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void followUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void unfollowUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getFollowers(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getFollowing(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void blockUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void unblockUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void searchUsers(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void updateSettings(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getSuggestedUsers(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<UserService> userService;

    std::string extractUserId(const drogon::HttpRequestPtr& req);
    drogon::HttpResponsePtr makeJsonResponse(const Json::Value& json, drogon::HttpStatusCode code = drogon::k200OK);
};