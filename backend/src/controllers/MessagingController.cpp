#include "controllers/MessagingController.h"
#include "services/MessagingService.h"
#include <json/json.h>

using namespace drogon;

std::string MessagingController::extractUserId(const HttpRequestPtr& req) {
    auto auth = req->getHeader("Authorization");
    if (auth.length() > 7 && auth.substr(0, 7) == "Bearer ") {
        return auth.substr(7);
    }
    return req->getHeader("X-User-Id");
}

HttpResponsePtr MessagingController::makeJsonResponse(const Json::Value& json, HttpStatusCode code) {
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    return resp;
}

void MessagingController::getConversations(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = extractUserId(req);
    try {
        auto conversations = messagingService->getConversations(userId);
        Json::Value response;
        for (const auto& c : conversations) {
            response["conversations"].append(c.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void MessagingController::getConversation(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& userId) {
    auto currentUserId = extractUserId(req);
    int page = 1, limit = 50;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto messages = messagingService->getConversation(currentUserId, userId, page, limit);
        Json::Value response;
        for (const auto& m : messages) {
            response["messages"].append(m.toJson());
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void MessagingController::sendMessage(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& userId) {
    auto json = req->getJsonObject();
    auto currentUserId = extractUserId(req);
    
    try {
        auto message = messagingService->sendMessage(currentUserId, userId, (*json)["content"].asString(), 
            json->isMember("mediaUrl") ? (*json)["mediaUrl"].asString() : "");
        Json::Value response;
        response["message"] = message.toJson();
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void MessagingController::markAsRead(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& conversationId) {
    auto userId = extractUserId(req);
    try {
        messagingService->markAsRead(conversationId, userId);
        Json::Value response;
        response["message"] = "Marked as read";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void MessagingController::deleteMessage(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& messageId) {
    auto userId = extractUserId(req);
    try {
        messagingService->deleteMessage(messageId, userId);
        Json::Value response;
        response["message"] = "Message deleted";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void MessagingController::getUnreadCount(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = extractUserId(req);
    try {
        auto count = messagingService->getUnreadCount(userId);
        Json::Value response;
        response["count"] = count;
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}