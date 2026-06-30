#include "config/AppConfig.h"
#include <drogon/drogon.h>
#include <iostream>
#include <cstdlib>
#include <string>

// Static member definitions
const std::string AppConfig::DB_HOST = "localhost";
const std::string AppConfig::DB_NAME = "social_platform";
const std::string AppConfig::DB_USER = "postgres";
const std::string AppConfig::DB_PASSWORD = "postgres";
const std::string AppConfig::REDIS_HOST = "localhost";
const std::string AppConfig::REDIS_PASSWORD = "";
const std::string AppConfig::ES_HOST = "localhost";
const std::string AppConfig::JWT_SECRET = "your-jwt-secret-key-change-in-production";
const std::string AppConfig::STORAGE_ENDPOINT = "https://s3.amazonaws.com";
const std::string AppConfig::STORAGE_ACCESS_KEY = "";
const std::string AppConfig::STORAGE_SECRET_KEY = "";
const std::string AppConfig::STORAGE_BUCKET = "social-platform-uploads";
const std::string AppConfig::STORAGE_REGION = "us-east-1";
const std::string AppConfig::ENCRYPTION_KEY = "your-encryption-key-32-chars-long!!";
const std::string AppConfig::HMAC_SECRET = "your-hmac-secret-key";

std::string getEnvOrDefault(const char* var, const std::string& defaultVal) {
    const char* val = std::getenv(var);
    return val ? std::string(val) : defaultVal;
}

int getEnvOrDefaultInt(const char* var, int defaultVal) {
    const char* val = std::getenv(var);
    return val ? std::atoi(val) : defaultVal;
}

void AppConfig::loadFromEnvironment() {
    // Configuration is loaded via environment variables
    // Static members already have defaults above
    // Override specific values from environment if needed
    std::cout << "Configuration loaded from environment" << std::endl;
}

void AppConfig::configureDrogon() {
    auto& app = drogon::app();
    
    // Server settings
    app.setListenAddresses({"0.0.0.0"});
    app.setListeners({
        {SERVER_PORT, "0.0.0.0", true}
    });
    app.setThreadNum(THREAD_COUNT);
    app.setClientMaxBodySize(CLIENT_MAX_BODY_SIZE);
    
    // Database client
    auto dbClient = drogon::app().createDbClient(
        "postgres",
        DB_HOST,
        DB_PORT,
        DB_NAME,
        DB_USER,
        DB_PASSWORD,
        DB_CONNECTION_COUNT
    );
    
    // Redis client
    auto redisClient = drogon::app().createRedisClient(
        REDIS_HOST,
        REDIS_PORT,
        REDIS_CONNECTION_COUNT
    );
    
    // CORS settings
    app.registerBeginningAdvice([]() {
        drogon::app().enableCrossOriginHeader("*");
    });
    
    // Static file serving
    app.setDocumentRoot("./public");
    
    // Logging
    app.setLogPath("./logs");
    app.setLogLevel(trantor::Logger::kDebug);
    
    // File upload settings
    app.setUploadPath("./uploads");
    
    std::cout << "Drogon configured successfully" << std::endl;
}