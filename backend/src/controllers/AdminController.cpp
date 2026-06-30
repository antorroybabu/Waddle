#include "controllers/AdminController.h"
#include "services/AdminService.h"
#include <json/json.h>

using namespace drogon;

std::string AdminController::extractUserId(const HttpRequestPtr& req) {
    auto auth = req->getHeader("Authorization");
    if (auth.length() > 7 && auth.substr(0, 7) == "Bearer ") {
        return auth.substr(7);
    }
    return req->getHeader("X-User-Id");
}

HttpResponsePtr AdminController::makeJsonResponse(const Json::Value& json, HttpStatusCode code) {
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    return resp;
}

void AdminController::getDashboardStats(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    try {
        auto stats = adminService->getDashboardStats();
        Json::Value response;
        response["totalUsers"] = stats.totalUsers;
        response["activeUsers"] = stats.activeUsers;
        response["totalPosts"] = stats.totalPosts;
        response["totalComments"] = stats.totalComments;
        response["totalCompanies"] = stats.totalCompanies;
        response["totalAdvertisements"] = stats.totalAdvertisements;
        response["revenue"] = stats.revenue;
        response["userGrowth"] = stats.userGrowth;
        response["engagementRate"] = stats.engagementRate;
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::getReportedContent(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto reports = adminService->getReportedContent(page, limit);
        Json::Value response;
        for (const auto& r : reports) {
            Json::Value report;
            report["id"] = r.id;
            report["contentId"] = r.contentId;
            report["contentType"] = r.contentType;
            report["reporterId"] = r.reporterId;
            report["username"] = r.username;
            report["reason"] = r.reason;
            report["reportedContent"] = r.reportedContent;
            report["reportedAt"] = r.reportedAt;
            response["reports"].append(report);
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::resolveReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto userId = extractUserId(req);
    try {
        adminService->resolveReport(id, userId);
        Json::Value response;
        response["message"] = "Report resolved";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::suspendUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto adminId = extractUserId(req);
    try {
        adminService->suspendUser(adminId, id, (*json)["reason"].asString());
        Json::Value response;
        response["message"] = "User suspended";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::banUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto adminId = extractUserId(req);
    try {
        adminService->banUser(adminId, id, (*json)["reason"].asString());
        Json::Value response;
        response["message"] = "User banned";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::verifyUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto adminId = extractUserId(req);
    try {
        adminService->verifyUser(adminId, id);
        Json::Value response;
        response["message"] = "User verified";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::removeContent(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& type, const std::string& id) {
    auto adminId = extractUserId(req);
    try {
        adminService->removeContent(adminId, id, type);
        Json::Value response;
        response["message"] = "Content removed";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::approveCompany(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto adminId = extractUserId(req);
    try {
        adminService->approveCompany(adminId, id);
        Json::Value response;
        response["message"] = "Company approved";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::rejectCompany(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto adminId = extractUserId(req);
    try {
        adminService->rejectCompany(adminId, id, (*json)["reason"].asString());
        Json::Value response;
        response["message"] = "Company rejected";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::getAdvertisements(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    int page = 1, limit = 20;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto campaigns = adminService->getAdvertisementCampaigns(page, limit);
        Json::Value response;
        for (const auto& c : campaigns) {
            response["campaigns"].append(c);
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::approveAdvertisement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto adminId = extractUserId(req);
    try {
        adminService->approveAdvertisement(adminId, id);
        Json::Value response;
        response["message"] = "Advertisement approved";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::rejectAdvertisement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto adminId = extractUserId(req);
    try {
        adminService->rejectAdvertisement(adminId, id, (*json)["reason"].asString());
        Json::Value response;
        response["message"] = "Advertisement rejected";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void AdminController::getAuditLogs(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    int page = 1, limit = 50;
    try {
        if (!req->getParameter("page").empty()) page = std::stoi(req->getParameter("page"));
        if (!req->getParameter("limit").empty()) limit = std::stoi(req->getParameter("limit"));
    } catch (...) {}
    
    try {
        auto logs = adminService->getAuditLogs(page, limit);
        Json::Value response;
        for (const auto& l : logs) {
            Json::Value entry;
            entry["id"] = l.id;
            entry["adminId"] = l.adminId;
            entry["adminUsername"] = l.adminUsername;
            entry["action"] = l.action;
            entry["targetType"] = l.targetType;
            entry["targetId"] = l.targetId;
            entry["details"] = l.details;
            entry["createdAt"] = l.createdAt;
            response["logs"].append(entry);
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}