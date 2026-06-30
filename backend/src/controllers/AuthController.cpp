#include "controllers/AuthController.h"
#include <json/json.h>

using namespace drogon;

void AuthController::registerUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    if (!json) {
        Json::Value error;
        error["error"] = "Invalid JSON";
        callback(makeJsonResponse(error, k400BadRequest));
        return;
    }
    
    try {
        auto result = authService->registerUser(
            (*json)["email"].asString(),
            (*json)["password"].asString(),
            (*json)["username"].asString(),
            (*json)["displayName"].asString()
        );
        Json::Value response;
        response["user"] = result.toJson();
        response["message"] = "Registration successful. Please verify your email.";
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AuthController::login(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    if (!json) {
        Json::Value error;
        error["error"] = "Invalid JSON";
        callback(makeJsonResponse(error, k400BadRequest));
        return;
    }
    
    try {
        auto result = authService->login(
            (*json)["email"].asString(),
            (*json)["password"].asString()
        );
        Json::Value response;
        response["token"] = result.accessToken;
        response["refreshToken"] = result.refreshToken;
        response["user"] = result.user.toJson();
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k401Unauthorized));
    }
}

void AuthController::refreshToken(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("refreshToken")) {
        Json::Value error;
        error["error"] = "Refresh token required";
        callback(makeJsonResponse(error, k400BadRequest));
        return;
    }
    
    try {
        auto result = authService->refreshToken((*json)["refreshToken"].asString());
        Json::Value response;
        response["token"] = result.accessToken;
        response["refreshToken"] = result.refreshToken;
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k401Unauthorized));
    }
}

void AuthController::logout(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = req->getHeader("X-User-Id");
    authService->logout(userId);
    Json::Value response;
    response["message"] = "Logged out successfully";
    callback(makeJsonResponse(response));
}

void AuthController::verifyEmail(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    try {
        authService->verifyEmail((*json)["token"].asString());
        Json::Value response;
        response["message"] = "Email verified successfully";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AuthController::forgotPassword(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    try {
        authService->forgotPassword((*json)["email"].asString());
        Json::Value response;
        response["message"] = "Password reset email sent";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AuthController::resetPassword(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    try {
        authService->resetPassword((*json)["token"].asString(), (*json)["password"].asString());
        Json::Value response;
        response["message"] = "Password reset successfully";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AuthController::getMe(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = req->getHeader("X-User-Id");
    try {
        auto user = userService->getUserById(userId);
        Json::Value response;
        response["user"] = user.toJson();
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k401Unauthorized));
    }
}

HttpResponsePtr AuthController::makeJsonResponse(const Json::Value& json, HttpStatusCode code) {
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    return resp;
}