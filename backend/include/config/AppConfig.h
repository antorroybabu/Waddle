#pragma once

#include <string>
#include <drogon/drogon.h>

struct AppConfig {
    // Server
    static constexpr int SERVER_PORT = 8080;
    static constexpr int HTTPS_PORT = 8443;
    static constexpr int THREAD_COUNT = 8;
    static constexpr int CLIENT_MAX_BODY_SIZE = 50 * 1024 * 1024; // 50MB
    
    // Database
    static const std::string DB_HOST;
    static constexpr int DB_PORT = 5432;
    static const std::string DB_NAME;
    static const std::string DB_USER;
    static const std::string DB_PASSWORD;
    static constexpr int DB_CONNECTION_COUNT = 20;
    
    // Redis
    static const std::string REDIS_HOST;
    static constexpr int REDIS_PORT = 6379;
    static const std::string REDIS_PASSWORD;
    static constexpr int REDIS_CONNECTION_COUNT = 10;
    
    // Elasticsearch
    static const std::string ES_HOST;
    static constexpr int ES_PORT = 9200;
    
    // JWT
    static const std::string JWT_SECRET;
    static constexpr int JWT_EXPIRATION_HOURS = 24;
    static constexpr int REFRESH_TOKEN_EXPIRATION_DAYS = 30;
    
    // AWS S3 / Object Storage
    static const std::string STORAGE_ENDPOINT;
    static const std::string STORAGE_ACCESS_KEY;
    static const std::string STORAGE_SECRET_KEY;
    static const std::string STORAGE_BUCKET;
    static const std::string STORAGE_REGION;
    
    // Rate Limiting
    static constexpr int RATE_LIMIT_REQUESTS = 100;
    static constexpr int RATE_LIMIT_WINDOW_SECONDS = 60;
    
    // Encryption
    static const std::string ENCRYPTION_KEY;
    static const std::string HMAC_SECRET;
    
    static void loadFromEnvironment();
    static void configureDrogon();
};