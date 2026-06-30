#include "controllers/ContentController.h"
#include "services/ContentService.h"
#include <json/json.h>

using namespace drogon;

std::string ContentController::extractUserId(const HttpRequestPtr& req) {
    auto auth = req->getHeader("Authorization");
    if (auth.length() > 7 && auth.substr(0, 7) == "Bearer ") {
        return auth.substr(7);
    }
    return req->getHeader("X-User-Id");
}

HttpResponsePtr ContentController::makeJsonResponse(const Json::Value& json, HttpStatusCode code) {
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    return resp;
}

void ContentController::createPost(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    
    try {
        CreatePostRequest createReq;
        createReq.userId = userId;
        if (json->isMember("content")) createReq.content = (*json)["content"].asString();
        if (json->isMember("imageUrl")) createReq.imageUrl = (*json)["imageUrl"].asString();
        if (json->isMember("mediaType")) createReq.mediaType = (*json)["mediaType"].asString();
        
        auto post = contentService->createPost(createReq);
        Json::Value response;
        response["post"] = post.toJson();
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void ContentController::getPost(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    try {
        auto post = contentService->getPost(id);
        Json::Value response;
        response["post"] = post.toJson();
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k404NotFound));
    }
}

void ContentController::deletePost(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto userId = extractUserId(req);
    try {
        contentService->deletePost(id, userId);
        Json::Value response;
        response["message"] = "Post deleted";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void ContentController::likePost(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto userId = extractUserId(req);
    try {
        contentService->toggleLike(id, userId, "post");
        Json::Value response;
        response["message"] = "Like toggled";
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void ContentController::getComments(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto comments = contentService->getComments(id, page, limit);
        Json::Value response;
        for (const auto& c : comments) {
            response["comments"].append(c.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void ContentController::addComment(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    
    try {
        auto comment = contentService->addComment(id, userId, (*json)["content"].asString());
        Json::Value response;
        response["comment"] = comment.toJson();
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void ContentController::getTrendingPosts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto posts = contentService->getTrendingPosts(page, limit);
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

void ContentController::getUserPosts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& userId) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto posts = contentService->getUserPosts(userId, page, limit);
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