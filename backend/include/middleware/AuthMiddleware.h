#pragma once

#include <drogon/HttpMiddleware.h>
#include "services/AuthService.h"

class AuthMiddleware : public drogon::HttpMiddleware<AuthMiddleware> {
public:
    AuthMiddleware() : authService(std::make_shared<AuthService>()) {}
    
    void invoke(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) override;

private:
    std::shared_ptr<AuthService> authService;
};