#include "controllers/CommunityController.h"
#include "services/CommunityService.h"
#include <json/json.h>

using namespace drogon;

std::string CommunityController::extractUserId(const HttpRequestPtr& req) {
    auto auth = req->getHeader("Authorization");
    if (auth.length() > 7 && auth.substr(0, 7) == "Bearer ") {
        return auth.substr(7);
    }
    return req->getHeader("X-User-Id");
}

HttpResponsePtr CommunityController::makeJsonResponse(const Json::Value& json, HttpStatusCode code) {
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    return resp;
}

void CommunityController::listCommunities(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = extractUserId(req);
    std::string query = req->getParameter("q");
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        std::vector<Community> communities;
        if (!query.empty()) {
            communities = communityService->searchCommunities(query, page, limit);
        } else {
            communities = communityService->getMyCommunities(userId, page, limit);
        }
        Json::Value response;
        for (const auto& c : communities) {
            response["communities"].append(c.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::createCommunity(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    
    try {
        auto community = communityService->createCommunity(userId, (*json)["name"].asString(), 
            (*json)["description"].asString(), (*json)["rules"].asString());
        Json::Value response;
        response["community"] = community.toJson();
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::getCommunity(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    try {
        auto community = communityService->getCommunity(id);
        Json::Value response;
        response["community"] = community.toJson();
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k404NotFound));
    }
}

void CommunityController::updateCommunity(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    
    try {
        communityService->updateCommunity(id, userId, *json);
        auto community = communityService->getCommunity(id);
        Json::Value response;
        response["community"] = community.toJson();
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::deleteCommunity(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto userId = extractUserId(req);
    try {
        communityService->deleteCommunity(id, userId);
        Json::Value response;
        response["message"] = "Community deleted";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::joinCommunity(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto userId = extractUserId(req);
    try {
        communityService->joinCommunity(id, userId);
        Json::Value response;
        response["message"] = "Joined community";
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::leaveCommunity(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto userId = extractUserId(req);
    try {
        communityService->leaveCommunity(id, userId);
        Json::Value response;
        response["message"] = "Left community";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::getMembers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto members = communityService->getMembers(id, page, limit);
        Json::Value response;
        for (const auto& m : members) {
            response["members"].append(m.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::getCommunityPosts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto posts = communityService->getCommunityPosts(id, page, limit);
        Json::Value response;
        for (const auto& p : posts) {
            response["posts"].append(p.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::createCommunityPost(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    
    try {
        auto post = communityService->createPost(id, userId, (*json)["content"].asString());
        Json::Value response;
        response["post"] = post.toJson();
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::addModerator(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    
    try {
        communityService->addModerator(id, userId, (*json)["userId"].asString());
        Json::Value response;
        response["message"] = "Moderator added";
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::removeModerator(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id, const std::string& userId) {
    auto currentUserId = extractUserId(req);
    try {
        communityService->removeModerator(id, currentUserId, userId);
        Json::Value response;
        response["message"] = "Moderator removed";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void CommunityController::getSuggestedCommunities(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = extractUserId(req);
    try {
        auto communities = communityService->getSuggestedCommunities(userId);
        Json::Value response;
        for (const auto& c : communities) {
            response["communities"].append(c.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}