#pragma once

#include <string>
#include <vector>
#include <drogon/drogon.h>

struct AdminStats {
    long totalUsers;
    long activeUsers;
    long totalPosts;
    long totalComments;
    long totalCompanies;
    long totalAdvertisements;
    double revenue;
    double userGrowth;
    double engagementRate;
};

struct ReportedContent {
    std::string id;
    std::string contentId;
    std::string contentType;
    std::string reporterId;
    std::string reason;
    std::string reportedAt;
    std::string username;
    std::string reportedContent;
};

struct AuditLogEntry {
    std::string id;
    std::string adminId;
    std::string action;
    std::string targetType;
    std::string targetId;
    std::string details;
    std::string createdAt;
    std::string adminUsername;
};

class AdminService {
public:
    AdminService();
    ~AdminService();

    AdminStats getDashboardStats();

    void suspendUser(const std::string& adminId, const std::string& userId, const std::string& reason);
    void banUser(const std::string& adminId, const std::string& userId, const std::string& reason);
    void verifyUser(const std::string& adminId, const std::string& userId);

    std::vector<ReportedContent> getReportedContent(int page, int limit);
    void removeContent(const std::string& adminId, const std::string& contentId, const std::string& contentType);
    void resolveReport(const std::string& reportId, const std::string& adminId);

    void approveCompany(const std::string& adminId, const std::string& companyId);
    void rejectCompany(const std::string& adminId, const std::string& companyId, const std::string& reason);

    std::vector<drogon::orm::Row> getAdvertisementCampaigns(int page, int limit);
    void approveAdvertisement(const std::string& adminId, const std::string& campaignId);
    void rejectAdvertisement(const std::string& adminId, const std::string& campaignId, const std::string& reason);

    std::vector<AuditLogEntry> getAuditLogs(int page, int limit);

private:
    void logAction(const std::string& adminId, const std::string& action,
                   const std::string& targetType, const std::string& targetId,
                   const std::string& details);
    drogon::orm::DbClientPtr getDbClient();
};