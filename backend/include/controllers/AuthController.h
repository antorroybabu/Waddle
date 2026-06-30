#pragma once

#include <drogon/drogon.h>
#include "services/AuthService.h"
#include "services/UserService.h"

class AuthController : public drogon::HttpController<AuthController, false> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(AuthController::registerUser, "/api/auth/register", drogon::Post);
        ADD_METHOD_TO(AuthController::login, "/api/auth/login", drogon::Post);
        ADD_METHOD_TO(AuthController::refreshToken, "/api/auth/refresh", drogon::Post);
        ADD_METHOD_TO(AuthController::logout, "/api/auth/logout", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AuthController::verifyEmail, "/api/auth/verify-email", drogon::Post);
        ADD_METHOD_TO(AuthController::forgotPassword, "/api/auth/forgot-password", drogon::Post);
        ADD_METHOD_TO(AuthController::resetPassword, "/api/auth/reset-password", drogon::Post);
        ADD_METHOD_TO(AuthController::getMe, "/api/auth/me", drogon::Get, "AuthMiddleware");
    METHOD_LIST_END

    AuthController() : authService(std::make_shared<AuthService>()), userService(std::make_shared<UserService>()) {}

    void registerUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void login(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void refreshToken(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void logout(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void verifyEmail(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void forgotPassword(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void resetPassword(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getMe(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<AuthService> authService;
    std::shared_ptr<UserService> userService;

    drogon::HttpResponsePtr makeJsonResponse(const Json::Value& json, drogon::HttpStatusCode code = drogon::k200OK);
};