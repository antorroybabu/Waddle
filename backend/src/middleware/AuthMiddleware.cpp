#include "middleware/AuthMiddleware.h"
#include <json/json.h>

using namespace drogon;

void AuthMiddleware::invoke(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto authHeader = req->getHeader("Authorization");
    
    if (authHeader.empty()) {
        Json::Value error;
        error["error"] = "Authorization header required";
        auto resp = HttpResponse::newHttpJsonResponse(error);
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }
    
    if (authHeader.length() < 7 || authHeader.substr(0, 7) != "Bearer ") {
        Json::Value error;
        error["error"] = "Invalid authorization format. Use: Bearer <token>";
        auto resp = HttpResponse::newHttpJsonResponse(error);
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }
    
    std::string token = authHeader.substr(7);
    
    try {
        auto claims = authService->validateToken(token);
        
        // Set user info headers for downstream handlers
        req->addHeader("X-User-Id", claims.userId);
        req->addHeader("X-User-Role", claims.role);
        req->addHeader("X-User-Email", claims.email);
        
        callback(HttpResponsePtr());
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = std::string("Invalid token: ") + e.what();
        auto resp = HttpResponse::newHttpJsonResponse(error);
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
    }
}