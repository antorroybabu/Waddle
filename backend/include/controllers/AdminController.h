#pragma once

#include <drogon/drogon.h>
#include "services/AdminService.h"

class AdminController : public drogon::HttpController<AdminController, false> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(AdminController::getDashboardStats, "/api/admin/stats", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::getReportedContent, "/api/admin/reports", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::resolveReport, "/api/admin/reports/{id}/resolve", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::suspendUser, "/api/admin/users/{id}/suspend", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::banUser, "/api/admin/users/{id}/ban", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::verifyUser, "/api/admin/users/{id}/verify", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::removeContent, "/api/admin/content/{type}/{id}/remove", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::approveCompany, "/api/admin/companies/{id}/approve", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::rejectCompany, "/api/admin/companies/{id}/reject", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::getAdvertisements, "/api/admin/advertisements", drogon::Get, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::approveAdvertisement, "/api/admin/advertisements/{id}/approve", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::rejectAdvertisement, "/api/admin/advertisements/{id}/reject", drogon::Post, "AuthMiddleware");
        ADD_METHOD_TO(AdminController::getAuditLogs, "/api/admin/audit-logs", drogon::Get, "AuthMiddleware");
    METHOD_LIST_END

    AdminController() : adminService(std::make_shared<AdminService>()) {}

    void getDashboardStats(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void getReportedContent(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void resolveReport(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void suspendUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void banUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void verifyUser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void removeContent(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& type, const std::string& id);
    void approveCompany(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void rejectCompany(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getAdvertisements(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void approveAdvertisement(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void rejectAdvertisement(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& id);
    void getAuditLogs(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<AdminService> adminService;

    std::string extractUserId(const drogon::HttpRequestPtr& req);
    drogon::HttpResponsePtr makeJsonResponse(const Json::Value& json, drogon::HttpStatusCode code = drogon::k200OK);
};