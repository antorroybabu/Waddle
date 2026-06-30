#pragma once

#include <drogon/drogon.h>
#include "services/MessagingService.h"

class MessagingController : public drogon::HttpController<MessagingController, false> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(MessagingController::getConversations, "/api/messages/conversations", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(MessagingController::getConversation, "/api/messages/{userId}", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(MessagingController::sendMessage, "/api/messages/{userId}", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(MessagingController::markAsRead, "/api/messages/read/{conversationId}", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(MessagingController::deleteMessage, "/api/messages/{messageId}", drogon::Delete, "AuthMiddleware");
        ADD_METHOD_TO(MessagingController::getUnreadCount, "/api/messages/unread/count", drogon::Get, "AuthMiddleware");
    METHOD_LIST_END

    MessagingController() : messagingService(std::make_shared<MessagingService>()) {}

    void getConversations(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getConversation(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& userId);
    void sendMessage(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& userId);
    void markAsRead(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& conversationId);
    void deleteMessage(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& messageId);
    void getUnreadCount(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<MessagingService> messagingService;

    std::string extractUserId(const drogon::HttpRequestPtr& req);
    drogon::HttpResponsePtr makeJsonResponse(const Json::Value& json, drogon::HttpStatusCode code = drogon::k200OK);
};