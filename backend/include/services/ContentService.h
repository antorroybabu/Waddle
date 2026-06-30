#pragma once

#include <string>
#include <vector>
#include <drogon/drogon.h>

struct PostMedia {
    std::string id;
    std::string postId;
    std::string mediaUrl;
    std::string mediaType;
    int width;
    int height;
    double duration;
    std::string thumbnailUrl;
    std::string altText;
    int sortOrder;
};

struct PostData {
    std::string id;
    std::string userId;
    std::string content;
    std::string contentType;
    std::string visibility;
    std::vector<PostMedia> media;
    int likeCount;
    int commentCount;
    int shareCount;
    int bookmarkCount;
    int viewCount;
    bool isLiked;
    bool isBookmarked;
    bool isPinned;
    std::string createdAt;
    std::string updatedAt;
    std::string username;
    std::string displayName;
    std::string avatarUrl;
    bool isVerified;
};

struct CommentData {
    std::string id;
    std::string postId;
    std::string userId;
    std::string content;
    std::string parentId;
    int likeCount;
    int replyCount;
    std::string createdAt;
    std::string updatedAt;
    std::string username;
    std::string displayName;
    std::string avatarUrl;
};

struct FeedItem {
    PostData post;
    std::string type; // "post", "ad", "suggested"
};

struct PaginatedPosts {
    std::vector<PostData> posts;
    int totalCount;
    int page;
    int limit;
    bool hasMore;
};

struct PaginatedComments {
    std::vector<CommentData> comments;
    int totalCount;
    int page;
    int limit;
    bool hasMore;
};

struct TrendingTopic {
    std::string topic;
    int postCount;
    std::string category;
};

class ContentService {
public:
    ContentService();
    ~ContentService();

    // Post CRUD
    PostData createPost(const std::string& userId, const std::string& content,
                        const std::string& contentType, const std::string& visibility,
                        const std::vector<std::string>& mediaUrls = {});
    PostData getPost(const std::string& postId, const std::string& userId = "");
    PostData updatePost(const std::string& postId, const std::string& userId,
                        const std::string& content, const std::string& visibility);
    void deletePost(const std::string& postId, const std::string& userId);
    
    // Feeds
    PaginatedPosts getFollowingFeed(const std::string& userId, int page, int limit);
    PaginatedPosts getDiscoveryFeed(const std::string& userId, int page, int limit);
    PaginatedPosts getUserFeed(const std::string& targetUserId, const std::string& viewerId, int page, int limit);
    
    // Interactions
    void likePost(const std::string& userId, const std::string& postId);
    void unlikePost(const std::string& userId, const std::string& postId);
    bool hasUserLiked(const std::string& userId, const std::string& postId);
    
    // Comments
    CommentData createComment(const std::string& userId, const std::string& postId,
                              const std::string& content, const std::string& parentId = "");
    PaginatedComments getComments(const std::string& postId, const std::string& userId, int page, int limit);
    void deleteComment(const std::string& commentId, const std::string& userId);
    
    // Sharing & Bookmarks
    void sharePost(const std::string& userId, const std::string& postId);
    void bookmarkPost(const std::string& userId, const std::string& postId);
    void removeBookmark(const std::string& userId, const std::string& postId);
    PaginatedPosts getBookmarks(const std::string& userId, int page, int limit);
    
    // Discovery
    std::vector<TrendingTopic> getTrendingTopics(int limit = 10);
    PaginatedPosts searchPosts(const std::string& query, int page, int limit);
    
    // Increment view
    void incrementViewCount(const std::string& postId);

private:
    PostData rowToPostData(const drogon::orm::Row& row, const std::string& userId = "");
    CommentData rowToCommentData(const drogon::orm::Row& row);
    std::vector<std::string> getBlockedUserIds(const std::string& userId);
    void invalidateFeedCache(const std::string& userId);
    std::string buildFeedCacheKey(const std::string& userId, const std::string& type, int page);
    drogon::orm::DbClientPtr getDbClient();
    drogon::nosql::RedisClientPtr getRedisClient();
};