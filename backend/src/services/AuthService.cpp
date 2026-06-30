#include "services/AuthService.h"
#include "config/AppConfig.h"
#include <drogon/drogon.h>
#include <jwt/jwt.hpp>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <regex>

using namespace drogon;
using namespace drogon::orm;

AuthService::AuthService() {}
AuthService::~AuthService() {}

drogon::orm::DbClientPtr AuthService::getDbClient() {
    return drogon::app().getDbClient();
}

drogon::nosql::RedisClientPtr AuthService::getRedisClient() {
    return drogon::app().getRedisClient();
}

std::string AuthService::hashPassword(const std::string& password) {
    // Generate salt
    unsigned char salt[32];
    RAND_bytes(salt, sizeof(salt));
    
    std::stringstream ss;
    for (int i = 0; i < 32; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)salt[i];
    }
    std::string saltHex = ss.str();
    
    // Hash password with salt using SHA-256
    std::string saltedPassword = saltHex + password;
    unsigned char hash[32];
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);
    EVP_DigestUpdate(ctx, saltedPassword.c_str(), saltedPassword.length());
    EVP_DigestFinal_ex(ctx, hash, nullptr);
    EVP_MD_CTX_free(ctx);
    
    std::stringstream hashSs;
    for (int i = 0; i < 32; i++) {
        hashSs << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    }
    
    return "$sha256$" + saltHex + "$" + hashSs.str();
}

bool AuthService::verifyPassword(const std::string& password, const std::string& hash) {
    // Parse stored hash format: $sha256$salt$hash
    std::regex hashRegex("\\$sha256\\$([a-f0-9]+)\\$([a-f0-9]+)");
    std::smatch match;
    if (!std::regex_match(hash, match, hashRegex)) {
        return false;
    }
    
    std::string saltHex = match[1];
    std::string storedHash = match[2];
    
    // Recompute hash
    std::string saltedPassword = saltHex + password;
    unsigned char computedHash[32];
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);
    EVP_DigestUpdate(ctx, saltedPassword.c_str(), saltedPassword.length());
    EVP_DigestFinal_ex(ctx, computedHash, nullptr);
    EVP_MD_CTX_free(ctx);
    
    std::stringstream hashSs;
    for (int i = 0; i < 32; i++) {
        hashSs << std::hex << std::setw(2) << std::setfill('0') << (int)computedHash[i];
    }
    
    return hashSs.str() == storedHash;
}

std::string AuthService::generateAccessToken(const std::string& userId, const std::string& role) {
    using namespace jwt::params;
    
    auto now = std::chrono::system_clock::now();
    auto exp = now + std::chrono::hours(AppConfig::JWT_EXPIRATION_HOURS);
    
    auto token = jwt::create()
        .set_issuer("social-platform")
        .set_type("JWT")
        .set_subject(userId)
        .set_issued_at(now)
        .set_expires_at(exp)
        .set_payload_claim("role", jwt::claim(std::string(role)))
        .sign(jwt::algorithm::hs256{AppConfig::HMAC_SECRET});
    
    return token;
}

std::string AuthService::generateRefreshToken(const std::string& userId) {
    unsigned char randomBytes[64];
    RAND_bytes(randomBytes, sizeof(randomBytes));
    
    std::stringstream ss;
    for (int i = 0; i < 64; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)randomBytes[i];
    }
    
    return "spr_" + ss.str();
}

AuthResult AuthService::registerUser(const RegisterRequest& request) {
    auto db = getDbClient();
    
    // Check if username exists
    auto usernameResult = db->execSqlSync(
        "SELECT id FROM users WHERE username = $1",
        request.username
    );
    if (!usernameResult.empty()) {
        throw std::runtime_error("Username already exists");
    }
    
    // Check if email exists
    auto emailResult = db->execSqlSync(
        "SELECT id FROM users WHERE email = $1",
        request.email
    );
    if (!emailResult.empty()) {
        throw std::runtime_error("Email already exists");
    }
    
    // Hash password
    std::string passwordHash = hashPassword(request.password);
    
    // Determine role
    std::string role = request.role.empty() ? "personal" : request.role;
    
    // Create user
    auto userResult = db->execSqlSync(
        "INSERT INTO users (username, email, password_hash, role) "
        "VALUES ($1, $2, $3, $4) RETURNING id, username, email, role",
        request.username, request.email, passwordHash, role
    );
    
    std::string userId = userResult[0]["id"].as<std::string>();
    
    // Create profile
    std::string displayName = request.displayName.empty() ? request.username : request.displayName;
    db->execSqlSync(
        "INSERT INTO profiles (user_id, display_name) VALUES ($1, $2)",
        userId, displayName
    );
    
    // Generate tokens
    std::string accessToken = generateAccessToken(userId, role);
    std::string refreshToken = generateRefreshToken(userId);
    
    // Store session
    auto expiry = std::chrono::system_clock::now() + std::chrono::hours(AppConfig::JWT_EXPIRATION_HOURS);
    db->execSqlSync(
        "INSERT INTO sessions (user_id, access_token, refresh_token, expires_at) "
        "VALUES ($1, $2, $3, $4)",
        userId, accessToken, refreshToken, expiry
    );
    
    AuthResult result;
    result.accessToken = accessToken;
    result.refreshToken = refreshToken;
    result.userId = userId;
    result.username = request.username;
    result.email = request.email;
    result.role = role;
    result.expiresIn = AppConfig::JWT_EXPIRATION_HOURS * 3600;
    
    LOG_INFO << "User registered: " << request.username;
    return result;
}

AuthResult AuthService::login(const LoginRequest& request) {
    auto db = getDbClient();
    
    // Find user by email
    auto result = db->execSqlSync(
        "SELECT id, username, email, password_hash, role, two_factor_enabled, is_active "
        "FROM users WHERE email = $1",
        request.email
    );
    
    if (result.empty()) {
        throw std::runtime_error("Invalid email or password");
    }
    
    auto& row = result[0];
    std::string userId = row["id"].as<std::string>();
    std::string passwordHash = row["password_hash"].as<std::string>();
    bool isActive = row["is_active"].as<bool>();
    
    if (!isActive) {
        throw std::runtime_error("Account is suspended");
    }
    
    if (!verifyPassword(request.password, passwordHash)) {
        throw std::runtime_error("Invalid email or password");
    }
    
    std::string role = row["role"].as<std::string>();
    bool twoFactorEnabled = row["two_factor_enabled"].as<bool>();
    
    // Update last login
    db->execSqlSync(
        "UPDATE users SET last_login_at = NOW() WHERE id = $1",
        userId
    );
    
    // Generate tokens
    std::string accessToken = generateAccessToken(userId, role);
    std::string refreshToken = generateRefreshToken(userId);
    
    // Store session
    auto expiry = std::chrono::system_clock::now() + std::chrono::hours(AppConfig::JWT_EXPIRATION_HOURS);
    db->execSqlSync(
        "INSERT INTO sessions (user_id, access_token, refresh_token, device_info, ip_address, expires_at) "
        "VALUES ($1, $2, $3, $4, $5, $6)",
        userId, accessToken, refreshToken, request.deviceInfo, request.ipAddress, expiry
    );
    
    AuthResult authResult;
    authResult.accessToken = accessToken;
    authResult.refreshToken = refreshToken;
    authResult.userId = userId;
    authResult.username = row["username"].as<std::string>();
    authResult.email = row["email"].as<std::string>();
    authResult.role = role;
    authResult.expiresIn = AppConfig::JWT_EXPIRATION_HOURS * 3600;
    
    LOG_INFO << "User logged in: " << row["username"].as<std::string>();
    return authResult;
}

void AuthService::logout(const std::string& userId, const std::string& accessToken) {
    auto db = getDbClient();
    auto redis = getRedisClient();
    
    // Deactivate session
    db->execSqlSync(
        "UPDATE sessions SET is_active = false WHERE user_id = $1 AND access_token = $2",
        userId, accessToken
    );
    
    // Blacklist token in Redis
    int expirySeconds = AppConfig::JWT_EXPIRATION_HOURS * 3600;
    redis->execCommandSync("SET", std::string("blacklist:") + accessToken, "1", "EX", std::to_string(expirySeconds));
    
    LOG_INFO << "User logged out: " << userId;
}

AuthResult AuthService::refreshToken(const std::string& refreshToken) {
    auto db = getDbClient();
    
    // Find session by refresh token
    auto result = db->execSqlSync(
        "SELECT s.user_id, s.access_token, u.role, u.username, u.email "
        "FROM sessions s JOIN users u ON s.user_id = u.id "
        "WHERE s.refresh_token = $1 AND s.is_active = true AND s.expires_at > NOW()",
        refreshToken
    );
    
    if (result.empty()) {
        throw std::runtime_error("Invalid or expired refresh token");
    }
    
    auto& row = result[0];
    std::string userId = row["user_id"].as<std::string>();
    std::string oldAccessToken = row["access_token"].as<std::string>();
    std::string role = row["role"].as<std::string>();
    
    // Blacklist old access token
    auto redis = getRedisClient();
    redis->execCommandSync("SET", std::string("blacklist:") + oldAccessToken, "1", "EX", std::to_string(AppConfig::JWT_EXPIRATION_HOURS * 3600));
    
    // Generate new tokens
    std::string newAccessToken = generateAccessToken(userId, role);
    std::string newRefreshToken = generateRefreshToken(userId);
    
    // Update session
    auto expiry = std::chrono::system_clock::now() + std::chrono::hours(AppConfig::JWT_EXPIRATION_HOURS);
    db->execSqlSync(
        "UPDATE sessions SET access_token = $1, refresh_token = $2, expires_at = $3 "
        "WHERE refresh_token = $4",
        newAccessToken, newRefreshToken, expiry, refreshToken
    );
    
    AuthResult authResult;
    authResult.accessToken = newAccessToken;
    authResult.refreshToken = newRefreshToken;
    authResult.userId = userId;
    authResult.username = row["username"].as<std::string>();
    authResult.email = row["email"].as<std::string>();
    authResult.role = role;
    authResult.expiresIn = AppConfig::JWT_EXPIRATION_HOURS * 3600;
    
    return authResult;
}

void AuthService::sendVerificationEmail(const std::string& userId, const std::string& email) {
    auto redis = getRedisClient();
    std::string token = generateVerificationToken();
    
    // Store verification token in Redis with 24h expiry
    redis->execCommandSync("SET", std::string("verify:") + userId, token, "EX", std::to_string(86400));
    
    LOG_INFO << "Verification email sent to " << email << " with token: " << token;
    // In production, integrate with email service (SendGrid, SES, etc.)
}

bool AuthService::verifyEmail(const std::string& userId, const std::string& token) {
    auto redis = getRedisClient();
    
    auto storedToken = redis->execCommandSync("GET", std::string("verify:") + userId);
    if (storedToken.empty() || storedToken != token) {
        return false;
    }
    
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE users SET email_verified_at = NOW() WHERE id = $1",
        userId
    );
    
    redis->execCommandSync("DEL", std::string("verify:") + userId);
    
    LOG_INFO << "Email verified for user: " << userId;
    return true;
}

void AuthService::requestPasswordReset(const std::string& email) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT id FROM users WHERE email = $1",
        email
    );
    
    if (result.empty()) {
        // Don't reveal whether email exists
        return;
    }
    
    std::string userId = result[0]["id"].as<std::string>();
    std::string token = generateVerificationToken();
    
    auto expiry = std::chrono::system_clock::now() + std::chrono::hours(1);
    db->execSqlSync(
        "INSERT INTO password_resets (user_id, token, expires_at) VALUES ($1, $2, $3)",
        userId, token, expiry
    );
    
    LOG_INFO << "Password reset requested for user: " << userId;
}

bool AuthService::resetPassword(const std::string& token, const std::string& newPassword) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT user_id FROM password_resets "
        "WHERE token = $1 AND is_used = false AND expires_at > NOW()",
        token
    );
    
    if (result.empty()) {
        return false;
    }
    
    std::string userId = result[0]["user_id"].as<std::string>();
    std::string passwordHash = hashPassword(newPassword);
    
    // Update password
    db->execSqlSync(
        "UPDATE users SET password_hash = $1 WHERE id = $2",
        passwordHash, userId
    );
    
    // Mark token as used
    db->execSqlSync(
        "UPDATE password_resets SET is_used = true WHERE token = $1",
        token
    );
    
    // Revoke all sessions
    revokeAllSessions(userId);
    
    LOG_INFO << "Password reset completed for user: " << userId;
    return true;
}

bool AuthService::changePassword(const std::string& userId, const std::string& oldPassword, const std::string& newPassword) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT password_hash FROM users WHERE id = $1",
        userId
    );
    
    if (result.empty()) {
        return false;
    }
    
    std::string currentHash = result[0]["password_hash"].as<std::string>();
    if (!verifyPassword(oldPassword, currentHash)) {
        return false;
    }
    
    std::string newHash = hashPassword(newPassword);
    db->execSqlSync(
        "UPDATE users SET password_hash = $1 WHERE id = $2",
        newHash, userId
    );
    
    LOG_INFO << "Password changed for user: " << userId;
    return true;
}

std::string AuthService::enable2FA(const std::string& userId) {
    std::string secret = generateTOTPSecret();
    
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE users SET two_factor_enabled = true, two_factor_secret = $1 WHERE id = $2",
        secret, userId
    );
    
    LOG_INFO << "2FA enabled for user: " << userId;
    return secret;
}

bool AuthService::verify2FA(const std::string& userId, const std::string& code) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT two_factor_secret FROM users WHERE id = $1 AND two_factor_enabled = true",
        userId
    );
    
    if (result.empty()) {
        return false;
    }
    
    std::string secret = result[0]["two_factor_secret"].as<std::string>();
    std::string expectedCode = generateTOTPCode(secret);
    
    return code == expectedCode;
}

bool AuthService::disable2FA(const std::string& userId) {
    auto db = getDbClient();
    db->execSqlSync(
        "UPDATE users SET two_factor_enabled = false, two_factor_secret = NULL WHERE id = $1",
        userId
    );
    
    LOG_INFO << "2FA disabled for user: " << userId;
    return true;
}

bool AuthService::validateAccessToken(const std::string& token) {
    // Check if blacklisted
    auto redis = getRedisClient();
    auto blacklisted = redis->execCommandSync("EXISTS", std::string("blacklist:") + token);
    if (blacklisted == "1") {
        return false;
    }
    
    try {
        using namespace jwt::params;
        auto decoded = jwt::decode(token);
        
        auto verifier = jwt::verify()
            .allow_algorithm(jwt::algorithm::hs256{AppConfig::HMAC_SECRET})
            .with_issuer("social-platform");
        
        verifier.verify(decoded);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR << "Token validation failed: " << e.what();
        return false;
    }
}

bool AuthService::isTokenBlacklisted(const std::string& token) {
    auto redis = getRedisClient();
    auto result = redis->execCommandSync("EXISTS", std::string("blacklist:") + token);
    return result == "1";
}

void AuthService::blacklistToken(const std::string& token, int expirySeconds) {
    auto redis = getRedisClient();
    redis->execCommandSync("SET", std::string("blacklist:") + token, "1", "EX", std::to_string(expirySeconds));
}

std::string AuthService::extractUserIdFromToken(const std::string& token) {
    try {
        using namespace jwt::params;
        auto decoded = jwt::decode(token);
        return decoded.get_subject();
    } catch (const std::exception& e) {
        LOG_ERROR << "Failed to extract userId from token: " << e.what();
        return "";
    }
}

void AuthService::revokeAllSessions(const std::string& userId) {
    auto db = getDbClient();
    
    // Get all active access tokens
    auto sessions = db->execSqlSync(
        "SELECT access_token FROM sessions WHERE user_id = $1 AND is_active = true",
        userId
    );
    
    // Blacklist all tokens
    auto redis = getRedisClient();
    for (auto& row : sessions) {
        std::string token = row["access_token"].as<std::string>();
        redis->execCommandSync("SET", std::string("blacklist:") + token, "1", "EX", std::to_string(AppConfig::JWT_EXPIRATION_HOURS * 3600));
    }
    
    // Deactivate all sessions
    db->execSqlSync(
        "UPDATE sessions SET is_active = false WHERE user_id = $1",
        userId
    );
}

std::vector<std::string> AuthService::getActiveSessions(const std::string& userId) {
    auto db = getDbClient();
    
    auto result = db->execSqlSync(
        "SELECT device_info, ip_address, created_at FROM sessions "
        "WHERE user_id = $1 AND is_active = true ORDER BY created_at DESC",
        userId
    );
    
    std::vector<std::string> sessions;
    for (auto& row : result) {
        std::string session = "Device: " + row["device_info"].as<std::string>() +
                             ", IP: " + row["ip_address"].as<std::string>() +
                             ", Created: " + row["created_at"].as<std::string>();
        sessions.push_back(session);
    }
    
    return sessions;
}

std::string AuthService::generateVerificationToken() {
    unsigned char randomBytes[32];
    RAND_bytes(randomBytes, sizeof(randomBytes));
    
    std::stringstream ss;
    for (int i = 0; i < 32; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)randomBytes[i];
    }
    
    return ss.str();
}

std::string AuthService::generateTOTPSecret() {
    unsigned char randomBytes[20];
    RAND_bytes(randomBytes, sizeof(randomBytes));
    
    // Base32 encode
    const char base32[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
    std::string secret;
    for (int i = 0; i < 20; i += 5) {
        secret += base32[(randomBytes[i] & 0xF8) >> 3];
        secret += base32[((randomBytes[i] & 0x07) << 2) | ((randomBytes[i+1] & 0xC0) >> 6)];
        secret += base32[(randomBytes[i+1] & 0x3E) >> 1];
        secret += base32[((randomBytes[i+1] & 0x01) << 4) | ((randomBytes[i+2] & 0xF0) >> 4)];
        secret += base32[((randomBytes[i+2] & 0x0F) << 1) | ((randomBytes[i+3] & 0x80) >> 7)];
        secret += base32[(randomBytes[i+3] & 0x7C) >> 2];
        secret += base32[((randomBytes[i+3] & 0x03) << 3) | ((randomBytes[i+4] & 0xE0) >> 5)];
        secret += base32[randomBytes[i+4] & 0x1F];
    }
    
    return secret;
}

std::string AuthService::generateTOTPCode(const std::string& secret) {
    // Simplified TOTP - in production use proper TOTP (RFC 6238)
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    uint64_t counter = timestamp / 30;
    
    // For now return a mock 6-digit code based on the secret
    std::hash<std::string> hasher;
    auto hashed = hasher(secret + std::to_string(counter));
    int code = hashed % 1000000;
    
    std::stringstream ss;
    ss << std::setw(6) << std::setfill('0') << code;
    return ss.str();
}