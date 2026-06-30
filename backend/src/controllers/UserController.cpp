#include "controllers/UserController.h"
#include "services/UserService.h"
#include <json/json.h>
#include <algorithm>

using namespace drogon;

std::string UserController::extractUserId(const HttpRequestPtr& req) {
    auto auth = req->getHeader("Authorization");
    if (auth.length() > 7 && auth.substr(0, 7) == "Bearer ") {
        return auth.substr(7);
    }
    return req->getHeader("X-User-Id");
}

HttpResponsePtr UserController::makeJsonResponse(const Json::Value& json, HttpStatusCode code) {
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    return resp;
}

void UserController::getUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    try {
        auto user = userService->getUserById(id);
        Json::Value response;
        response["user"] = user.toJson();
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k404NotFound));
    }
}

void UserController::updateProfile(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto currentUserId = extractUserId(req);
    if (currentUserId != id) {
        Json::Value error;
        error["error"] = "Unauthorized";
        callback(makeJsonResponse(error, k403Forbidden));
        return;
    }
    try {
        UserUpdate update;
        if (json->isMember("displayName")) update.displayName = (*json)["displayName"].asString();
        if (json->isMember("bio")) update.bio = (*json)["bio"].asString();
        if (json->isMember("location")) update.location = (*json)["location"].asString();
        if (json->isMember("website")) update.website = (*json)["website"].asString();
        if (json->isMember("avatarUrl")) update.avatarUrl = (*json)["avatarUrl"].asString();
        if (json->isMember("coverUrl")) update.coverUrl = (*json)["coverUrl"].asString();
        
        auto user = userService->updateUser(id, update);
        Json::Value response;
        response["user"] = user.toJson();
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::followUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto currentUserId = extractUserId(req);
    try {
        userService->followUser(currentUserId, id);
        Json::Value response;
        response["message"] = "Followed successfully";
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::unfollowUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto currentUserId = extractUserId(req);
    try {
        userService->unfollowUser(currentUserId, id);
        Json::Value response;
        response["message"] = "Unfollowed successfully";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::getFollowers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto followers = userService->getFollowers(id, page, limit);
        Json::Value response;
        for (const auto& user : followers) {
            response["users"].append(user.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::getFollowing(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto following = userService->getFollowing(id, page, limit);
        Json::Value response;
        for (const auto& user : following) {
            response["users"].append(user.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::blockUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto currentUserId = extractUserId(req);
    try {
        userService->blockUser(currentUserId, id);
        Json::Value response;
        response["message"] = "User blocked";
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::unblockUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto currentUserId = extractUserId(req);
    try {
        userService->unblockUser(currentUserId, id);
        Json::Value response;
        response["message"] = "User unblocked";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::searchUsers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string query = req->getParameter("q");
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto users = userService->searchUsers(query, page, limit);
        Json::Value response;
        for (const auto& user : users) {
            response["users"].append(user.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::updateSettings(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto currentUserId = extractUserId(req);
    if (currentUserId != id) {
        Json::Value error;
        error["error"] = "Unauthorized";
        callback(makeJsonResponse(error, k403Forbidden));
        return;
    }
    
    auto json = req->getJsonObject();
    try {
        userService->updatePrivacySettings(id, *json);
        Json::Value response;
        response["message"] = "Settings updated";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void UserController::getSuggestedUsers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto currentUserId = extractUserId(req);
    try {
        auto users = userService->getSuggestedUsers(currentUserId, 10);
        Json::Value response;
        for (const auto& user : users) {
            response["users"].append(user.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}