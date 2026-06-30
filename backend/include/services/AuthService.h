#pragma once

#include <string>
#include <memory>
#include <drogon/drogon.h>

struct AuthResult {
    std::string accessToken;
    std::string refreshToken;
    std::string userId;
    std::string username;
    std::string email;
    std::string role;
    int expiresIn;
};

struct RegisterRequest {
    std::string username;
    std::string email;
    std::string password;
    std::string displayName;
    std::string role;
};

struct LoginRequest {
    std::string email;
    std::string password;
    std::string deviceInfo;
    std::string ipAddress;
};

class AuthService {
public:
    AuthService();
    ~AuthService();

    // Core authentication
    AuthResult registerUser(const RegisterRequest& request);
    AuthResult login(const LoginRequest& request);
    void logout(const std::string& userId, const std::string& accessToken);
    AuthResult refreshToken(const std::string& refreshToken);
    
    // Email verification
    void sendVerificationEmail(const std::string& userId, const std::string& email);
    bool verifyEmail(const std::string& userId, const std::string& token);
    
    // Password management
    void requestPasswordReset(const std::string& email);
    bool resetPassword(const std::string& token, const std::string& newPassword);
    bool changePassword(const std::string& userId, const std::string& oldPassword, const std::string& newPassword);
    
    // Two-factor authentication
    std::string enable2FA(const std::string& userId);
    bool verify2FA(const std::string& userId, const std::string& code);
    bool disable2FA(const std::string& userId);
    
    // Token management
    bool validateAccessToken(const std::string& token);
    bool isTokenBlacklisted(const std::string& token);
    void blacklistToken(const std::string& token, int expirySeconds);
    std::string extractUserIdFromToken(const std::string& token);
    
    // Session management
    void revokeAllSessions(const std::string& userId);
    std::vector<std::string> getActiveSessions(const std::string& userId);

private:
    std::string generateAccessToken(const std::string& userId, const std::string& role);
    std::string generateRefreshToken(const std::string& userId);
    std::string hashPassword(const std::string& password);
    bool verifyPassword(const std::string& password, const std::string& hash);
    std::string generateVerificationToken();
    std::string generateTOTPSecret();
    std::string generateTOTPCode(const std::string& secret);
    
    drogon::orm::DbClientPtr getDbClient();
    drogon::nosql::RedisClientPtr getRedisClient();
};