#include "services/AdminService.h"
#include "config/AppConfig.h"
#include <drogon/drogon.h>
#include <json/json.h>
#include <sstream>

using namespace drogon;
using namespace drogon::orm;

AdminService::AdminService() {}
AdminService::~AdminService() {}

drogon::orm::DbClientPtr AdminService::getDbClient() {
    return drogon::app().getDbClient();
}

AdminStats AdminService::getDashboardStats() {
    auto db = getDbClient();
    AdminStats stats = {};

    auto totalUsers = db->execSqlSync("SELECT COUNT(*) as count FROM users WHERE is_banned = false");
    stats.totalUsers = totalUsers[0]["count"].as<long>();

    auto activeUsers = db->execSqlSync(
        "SELECT COUNT(*) as count FROM users WHERE last_login_at >= NOW() - INTERVAL '30 days'"
    );
    stats.activeUsers = activeUsers[0]["count"].as<long>();

    auto totalPosts = db->execSqlSync("SELECT COUNT(*) as count FROM posts WHERE is_archived = false");
    stats.totalPosts = totalPosts[0]["count"].as<long>();

    auto totalComments = db->execSqlSync("SELECT COUNT(*) as count FROM comments WHERE is_archived = false");
    stats.totalComments = totalComments[0]["count"].as<long>();

    auto totalCompanies = db->execSqlSync("SELECT COUNT(*) as count FROM companies");
    stats.totalCompanies = totalCompanies[0]["count"].as<long>();

    auto totalAds = db->execSqlSync("SELECT COUNT(*) as count FROM ad_campaigns");
    stats.totalAdvertisements = totalAds[0]["count"].as<long>();

    auto revenue = db->execSqlSync("SELECT COALESCE(SUM(amount), 0) as total FROM ad_payments");
    stats.revenue = revenue[0]["total"].as<double>();

    // Calculate user growth (compare last month to month before)
    auto growth = db->execSqlSync(
        "SELECT "
        "  (SELECT COUNT(*) FROM users WHERE created_at >= NOW() - INTERVAL '30 days')::float / "
        "  GREATEST((SELECT COUNT(*) FROM users WHERE created_at >= NOW() - INTERVAL '60 days' AND created_at < NOW() - INTERVAL '30 days'), 1) * 100 - 100 "
        "as growth_rate"
    );
    stats.userGrowth = growth[0]["growth_rate"].as<double>();

    // Engagement rate
    auto engagement = db->execSqlSync(
        "SELECT "
        "  CASE WHEN (SELECT COUNT(*) FROM users WHERE is_banned = false) > 0 "
        "  THEN ((SELECT COUNT(*) FROM posts WHERE created_at >= NOW() - INTERVAL '7 days') + "
        "        (SELECT COUNT(*) FROM comments WHERE created_at >= NOW() - INTERVAL '7 days') + "
        "        (SELECT COUNT(*) FROM likes WHERE created_at >= NOW() - INTERVAL '7 days'))::float / "
        "        (SELECT COUNT(*) FROM users WHERE is_banned = false) * 100 "
        "  ELSE 0 END as engagement"
    );
    stats.engagementRate = engagement[0]["engagement"].as<double>();

    return stats;
}

void AdminService::suspendUser(const std::string& adminId, const std::string& userId, const std::string& reason) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE users SET is_active = false, suspended_at = NOW(), suspended_by = $1, suspension_reason = $2 "
        "WHERE id = $3",
        adminId, reason, userId
    );
    logAction(adminId, "suspend_user", "user", userId, reason);
}

void AdminService::banUser(const std::string& adminId, const std::string& userId, const std::string& reason) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE users SET is_banned = true, banned_at = NOW(), banned_by = $1, ban_reason = $2 "
        "WHERE id = $3",
        adminId, reason, userId
    );
    logAction(adminId, "ban_user", "user", userId, reason);
}

void AdminService::verifyUser(const std::string& adminId, const std::string& userId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE users SET is_verified = true, verified_at = NOW() WHERE id = $1",
        userId
    );
    logAction(adminId, "verify_user", "user", userId, "User verified");
}

std::vector<ReportedContent> AdminService::getReportedContent(int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;

    auto result = db->execSqlSync(
        "SELECT r.*, u.username, "
        "CASE WHEN r.content_type = 'post' THEN (SELECT content FROM posts WHERE id = r.content_id) "
        "     WHEN r.content_type = 'comment' THEN (SELECT content FROM comments WHERE id = r.content_id) "
        "     ELSE NULL END as reported_content "
        "FROM reports r "
        "JOIN users u ON r.reporter_id = u.id "
        "WHERE r.status = 'pending' "
        "ORDER BY r.created_at DESC LIMIT $1 OFFSET $2",
        limit, offset
    );

    std::vector<ReportedContent> reports;
    for (auto& row : result) {
        ReportedContent rc;
        rc.id = row["id"].as<std::string>();
        rc.contentId = row["content_id"].as<std::string>();
        rc.contentType = row["content_type"].as<std::string>();
        rc.reporterId = row["reporter_id"].as<std::string>();
        rc.reason = row["reason"].as<std::string>();
        rc.reportedAt = row["created_at"].as<std::string>();
        rc.username = row["username"].as<std::string>();
        rc.reportedContent = row["reported_content"].as<std::string>();
        reports.push_back(rc);
    }

    return reports;
}

void AdminService::removeContent(const std::string& adminId, const std::string& contentId, const std::string& contentType) {
    auto db = getDbClient();

    if (contentType == "post") {
        db->execSqlSync("UPDATE posts SET is_archived = true WHERE id = $1", contentId);
    } else if (contentType == "comment") {
        db->execSqlSync("UPDATE comments SET is_archived = true WHERE id = $1", contentId);
    }

    logAction(adminId, "remove_content", contentType, contentId, "Content removed by admin");
}

void AdminService::resolveReport(const std::string& reportId, const std::string& adminId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE reports SET status = 'resolved', resolved_by = $1, resolved_at = NOW() WHERE id = $2",
        adminId, reportId
    );
}

void AdminService::approveCompany(const std::string& adminId, const std::string& companyId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE companies SET is_approved = true, is_verified = true, verified_at = NOW() WHERE id = $1",
        companyId
    );
    logAction(adminId, "approve_company", "company", companyId, "Company approved");
}

void AdminService::rejectCompany(const std::string& adminId, const std::string& companyId, const std::string& reason) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE companies SET approval_status = 'rejected', rejection_reason = $1 WHERE id = $2",
        reason, companyId
    );
    logAction(adminId, "reject_company", "company", companyId, reason);
}

std::vector<Row> AdminService::getAdvertisementCampaigns(int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;

    auto result = db->execSqlSync(
        "SELECT ac.*, c.name as company_name "
        "FROM ad_campaigns ac "
        "JOIN companies c ON ac.company_id = c.id "
        "ORDER BY ac.created_at DESC LIMIT $1 OFFSET $2",
        limit, offset
    );

    std::vector<Row> campaigns;
    for (auto& row : result) {
        campaigns.push_back(row);
    }

    return campaigns;
}

void AdminService::approveAdvertisement(const std::string& adminId, const std::string& campaignId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE ad_campaigns SET status = 'active', approved_by = $1, approved_at = NOW() WHERE id = $2",
        adminId, campaignId
    );
    logAction(adminId, "approve_ad", "ad_campaign", campaignId, "Advertisement approved");
}

void AdminService::rejectAdvertisement(const std::string& adminId, const std::string& campaignId, const std::string& reason) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE ad_campaigns SET status = 'rejected', rejection_reason = $1 WHERE id = $2",
        reason, campaignId
    );
    logAction(adminId, "reject_ad", "ad_campaign", campaignId, reason);
}

std::vector<AuditLogEntry> AdminService::getAuditLogs(int page, int limit) {
    auto db = getDbClient();
    int offset = (page - 1) * limit;

    auto result = db->execSqlSync(
        "SELECT al.*, u.username as admin_username "
        "FROM audit_logs al "
        "JOIN users u ON al.admin_id = u.id "
        "ORDER BY al.created_at DESC LIMIT $1 OFFSET $2",
        limit, offset
    );

    std::vector<AuditLogEntry> logs;
    for (auto& row : result) {
        AuditLogEntry entry;
        entry.id = row["id"].as<std::string>();
        entry.adminId = row["admin_id"].as<std::string>();
        entry.action = row["action"].as<std::string>();
        entry.targetType = row["target_type"].as<std::string>();
        entry.targetId = row["target_id"].as<std::string>();
        entry.details = row["details"].as<std::string>();
        entry.createdAt = row["created_at"].as<std::string>();
        entry.adminUsername = row["admin_username"].as<std::string>();
        logs.push_back(entry);
    }

    return logs;
}

void AdminService::logAction(const std::string& adminId, const std::string& action,
                              const std::string& targetType, const std::string& targetId,
                              const std::string& details) {
    auto db = getDbClient();
    db->execSqlSync(
        "INSERT INTO audit_logs (admin_id, action, target_type, target_id, details) "
        "VALUES ($1, $2, $3, $4, $5)",
        adminId, action, targetType, targetId, details
    );
    LOG_INFO << "Admin action: " << action << " on " << targetType << ":" << targetId;
}