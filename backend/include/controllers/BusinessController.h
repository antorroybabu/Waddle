#pragma once

#include <drogon/drogon.h>

class BusinessController : public drogon::HttpController<BusinessController, false> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(BusinessController::createCompanyProfile, "/api/business/profile", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(BusinessController::getCompanyProfile, "/api/business/profile/{id}", drogon::Get);
        ADD_METHOD_TO(BusinessController::updateCompanyProfile, "/api/business/profile/{id}", drogon::Put, "AuthMiddleware");
        ADD_METHOD_TO(BusinessController::getBusinessAnalytics, "/api/business/analytics", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(BusinessController::createAdCampaign, "/api/business/advertisements", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(BusinessController::listAdCampaigns, "/api/business/advertisements", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(BusinessController::updateAdCampaign, "/api/business/advertisements/{id}", drogon::Put, "AuthMiddleware");
        ADD_METHOD_TO(BusinessController::deleteAdCampaign, "/api/business/advertisements/{id}", drogon::Delete, "AuthMiddleware");
    METHOD_LIST_END

    BusinessController() {}

    void createCompanyProfile(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getCompanyProfile(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void updateCompanyProfile(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getBusinessAnalytics(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void createAdCampaign(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void listAdCampaigns(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void updateAdCampaign(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void deleteAdCampaign(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);

private:
    drogon::orm::DbClientPtr getDbClient();
    std::string extractUserId(const drogon::HttpRequestPtr& req);
    drogon::HttpResponsePtr makeJsonResponse(const Json::Value& json, drogon::HttpStatusCode code = drogon::k200OK);
};