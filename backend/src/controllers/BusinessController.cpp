#include "controllers/BusinessController.h"
#include <json/json.h>

using namespace drogon;

drogon::orm::DbClientPtr BusinessController::getDbClient() {
    return drogon::app().getDbClient();
}

std::string BusinessController::extractUserId(const HttpRequestPtr& req) {
    auto auth = req->getHeader("Authorization");
    if (auth.length() > 7 && auth.substr(0, 7) == "Bearer ") {
        return auth.substr(7);
    }
    return req->getHeader("X-User-Id");
}

HttpResponsePtr BusinessController::makeJsonResponse(const Json::Value& json, HttpStatusCode code) {
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    return resp;
}

void BusinessController::createCompanyProfile(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    auto db = getDbClient();
    
    try {
        auto result = db->execSqlSync(
            "INSERT INTO companies (user_id, name, description, industry, website, logo_url, cover_url, approval_status) "
            "VALUES ($1, $2, $3, $4, $5, $6, $7, 'pending') RETURNING *",
            userId, (*json)["name"].asString(), (*json)["description"].asString(),
            (*json)["industry"].asString(), (*json)["website"].asString(),
            (*json)["logoUrl"].asString(), (*json)["coverUrl"].asString()
        );
        Json::Value response;
        response["company"] = result[0];
        response["message"] = "Company profile created, pending approval";
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void BusinessController::getCompanyProfile(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto db = getDbClient();
    try {
        auto result = db->execSqlSync("SELECT * FROM companies WHERE id = $1", id);
        if (result.empty()) {
            Json::Value error;
            error["error"] = "Company not found";
            callback(makeJsonResponse(error, k404NotFound));
            return;
        }
        Json::Value response;
        response["company"] = result[0];
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void BusinessController::updateCompanyProfile(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    auto db = getDbClient();
    
    try {
        db->execSqlSync(
            "UPDATE companies SET name = COALESCE($1, name), description = COALESCE($2, description), "
            "industry = COALESCE($3, industry), website = COALESCE($4, website), "
            "logo_url = COALESCE($5, logo_url), cover_url = COALESCE($6, cover_url) "
            "WHERE id = $7 AND user_id = $8",
            (*json)["name"].asString(), (*json)["description"].asString(),
            (*json)["industry"].asString(), (*json)["website"].asString(),
            (*json)["logoUrl"].asString(), (*json)["coverUrl"].asString(), id, userId
        );
        auto result = db->execSqlSync("SELECT * FROM companies WHERE id = $1", id);
        Json::Value response;
        response["company"] = result[0];
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void BusinessController::getBusinessAnalytics(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = extractUserId(req);
    auto db = getDbClient();
    
    try {
        auto company = db->execSqlSync("SELECT id FROM companies WHERE user_id = $1", userId);
        if (company.empty()) {
            Json::Value error;
            error["error"] = "No company profile found";
            callback(makeJsonResponse(error, k404NotFound));
            return;
        }
        std::string companyId = company[0]["id"].as<std::string>();
        
        auto followers = db->execSqlSync("SELECT COUNT(*) as count FROM company_followers WHERE company_id = $1", companyId);
        auto posts = db->execSqlSync("SELECT COUNT(*) as count FROM posts WHERE user_id = $1", userId);
        auto impressions = db->execSqlSync("SELECT COALESCE(SUM(impressions), 0) as total FROM ad_campaigns WHERE company_id = $1 AND status = 'active'", companyId);
        
        Json::Value response;
        response["followers"] = followers[0]["count"].as<int>();
        response["totalPosts"] = posts[0]["count"].as<int>();
        response["totalImpressions"] = impressions[0]["total"].as<long>();
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void BusinessController::createAdCampaign(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    auto db = getDbClient();
    
    try {
        auto company = db->execSqlSync("SELECT id FROM companies WHERE user_id = $1", userId);
        if (company.empty()) {
            Json::Value error;
            error["error"] = "No company profile found";
            callback(makeJsonResponse(error, k404NotFound));
            return;
        }
        std::string companyId = company[0]["id"].as<std::string>();
        
        auto result = db->execSqlSync(
            "INSERT INTO ad_campaigns (company_id, name, ad_type, content, target_age_min, target_age_max, "
            "target_locations, target_interests, budget, status) "
            "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, 'pending') RETURNING *",
            companyId, (*json)["name"].asString(), (*json)["adType"].asString(),
            (*json)["content"].asString(), (*json)["targetAgeMin"].asInt(),
            (*json)["targetAgeMax"].asInt(), (*json)["targetLocations"].asString(),
            (*json)["targetInterests"].asString(), (*json)["budget"].asDouble()
        );
        Json::Value response;
        response["campaign"] = result[0];
        response["message"] = "Campaign created, pending approval";
        callback(makeJsonResponse(response, k201Created));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void BusinessController::listAdCampaigns(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    auto userId = extractUserId(req);
    auto db = getDbClient();
    
    try {
        auto campaigns = db->execSqlSync(
            "SELECT ac.* FROM ad_campaigns ac JOIN companies c ON ac.company_id = c.id WHERE c.user_id = $1 ORDER BY ac.created_at DESC",
            userId
        );
        Json::Value response;
        for (const auto& row : campaigns) {
            response["campaigns"].append(row);
        }
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void BusinessController::updateAdCampaign(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto json = req->getJsonObject();
    auto userId = extractUserId(req);
    auto db = getDbClient();
    
    try {
        db->execSqlSync(
            "UPDATE ad_campaigns SET name = COALESCE($1, name), budget = COALESCE($2, budget), "
            "status = CASE WHEN status = 'pending' THEN status ELSE COALESCE($3, status) END "
            "WHERE id = $4 AND company_id IN (SELECT id FROM companies WHERE user_id = $5)",
            (*json)["name"].asString(), (*json)["budget"].asDouble(),
            (*json)["status"].asString(), id, userId
        );
        auto result = db->execSqlSync("SELECT * FROM ad_campaigns WHERE id = $1", id);
        Json::Value response;
        response["campaign"] = result[0];
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}

void BusinessController::deleteAdCampaign(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    auto userId = extractUserId(req);
    auto db = getDbClient();
    
    try {
        db->execSqlSync(
            "DELETE FROM ad_campaigns WHERE id = $1 AND company_id IN (SELECT id FROM companies WHERE user_id = $2)",
            id, userId
        );
        Json::Value response;
        response["message"] = "Campaign deleted";
        callback(makeJsonResponse(response));
    } catch (const std::exception& e) {
        Json::Value error;
        error["error"] = e.what();
        callback(makeJsonResponse(error, k400BadRequest));
    }
}