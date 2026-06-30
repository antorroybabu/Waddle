#include <drogon/drogon.h>
#include <csignal>
#include <iostream>
#include "config/AppConfig.h"
#include "controllers/AuthController.h"
#include "controllers/UserController.h"
#include "controllers/ContentController.h"
#include "controllers/FeedController.h"
#include "controllers/MessagingController.h"
#include "controllers/CommunityController.h"
#include "controllers/AdminController.h"
#include "controllers/BusinessController.h"
#include "middleware/AuthMiddleware.h"

void signalHandler(int signum) {
    std::cout << "\nReceived signal " << signum << ". Shutting down gracefully..." << std::endl;
    drogon::app().quit();
}

void registerControllers() {
    // Register authentication middleware
    drogon::app().registerMiddleware(std::make_shared<AuthMiddleware>());
    
    // Register all API controllers
    drogon::app().registerController(std::make_shared<AuthController>());
    drogon::app().registerController(std::make_shared<UserController>());
    drogon::app().registerController(std::make_shared<ContentController>());
    drogon::app().registerController(std::make_shared<FeedController>());
    drogon::app().registerController(std::make_shared<MessagingController>());
    drogon::app().registerController(std::make_shared<CommunityController>());
    drogon::app().registerController(std::make_shared<AdminController>());
    drogon::app().registerController(std::make_shared<BusinessController>());
    
    std::cout << "All controllers registered successfully." << std::endl;
}

int main() {
    // Install signal handlers for graceful shutdown
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
#ifdef _WIN32
    signal(SIGBREAK, signalHandler);
#endif

    try {
        // Load configuration from environment
        AppConfig::loadFromEnvironment();
        
        // Configure Drogon framework
        AppConfig::configureDrogon();
        
        // Register all controllers
        registerControllers();
        
        std::cout << "Social Platform backend starting on port " 
                  << AppConfig::SERVER_PORT << "..." << std::endl;
        
        // Start the application (blocks until quit)
        drogon::app().run();
        
        std::cout << "Server shutdown complete." << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
}