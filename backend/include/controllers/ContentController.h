#pragma once

#include <drogon/drogon.h>
#include "services/ContentService.h"

class ContentController : public drogon::HttpController<ContentController, false> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(ContentController::createPost, "/api/posts", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(ContentController::getPost, "/api/posts/{id}", drogon::Get);
        ADD_METHOD_TO(ContentController::deletePost, "/api/posts/{id}", drogon::Delete, "AuthMiddleware");
        ADD_METHOD_TO(ContentController::likePost, "/api/posts/{id}/like", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(ContentController::getComments, "/api/posts/{id}/comments", drogon::Get);
        ADD_METHOD_TO(ContentController::addComment, "/api/posts/{id}/comments", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(ContentController::getTrendingPosts, "/api/posts/trending", drogon::Get);
        ADD_METHOD_TO(ContentController::getUserPosts, "/api/posts/user/{userId}", drogon::Get);
    METHOD_LIST_END

    ContentController() : contentService(std::make_shared<ContentService>()) {}

    void createPost(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getPost(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void deletePost(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void likePost(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getComments(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void addComment(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getTrendingPosts(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getUserPosts(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& userId);

private:
    std::shared_ptr<ContentService> contentService;

    std::string extractUserId(const drogon::HttpRequestPtr& req);
    drogon::HttpResponsePtr makeJsonResponse(const Json::Value& json, drogon::HttpStatusCode code = drogon::k200OK);
};