#include <vibeserver/request.hpp>
#include <gtest/gtest.h>

namespace {

using namespace vibeserver;

TEST(RequestTest, DefaultConstructor) {
    Request request;
    EXPECT_EQ(HttpMethod::GET, request.method()); // Default method is typically GET
    EXPECT_TRUE(request.target().empty());
    EXPECT_TRUE(request.body().empty());
    EXPECT_TRUE(request.headers().empty());
}

TEST(RequestTest, Constructor) {
    Request request(HttpMethod::POST, "/api/data");
    EXPECT_EQ(HttpMethod::POST, request.method());
    EXPECT_EQ("/api/data", request.target());
    EXPECT_TRUE(request.body().empty());
    EXPECT_TRUE(request.headers().empty());
}

TEST(RequestTest, Headers) {
    Request request;
    
    // Add headers
    request.addHeader("Content-Type", "application/json");
    request.addHeader("Authorization", "Bearer token123");
    
    // Check headers
    EXPECT_TRUE(request.hasHeader("Content-Type"));
    EXPECT_TRUE(request.hasHeader("Authorization"));
    EXPECT_FALSE(request.hasHeader("Not-Present"));
    
    // Check header values
    EXPECT_EQ("application/json", request.getHeader("Content-Type"));
    EXPECT_EQ("Bearer token123", request.getHeader("Authorization"));
    EXPECT_EQ("", request.getHeader("Not-Present"));
    
    // Check headers map
    const auto& headers = request.headers();
    EXPECT_EQ(2, headers.size());
    
    auto it = headers.find("Content-Type");
    EXPECT_NE(headers.end(), it);
    EXPECT_EQ("application/json", it->second);
}

TEST(RequestTest, Body) {
    Request request;
    
    // Test const string set
    std::string body = "Request body content";
    request.setBody(body);
    EXPECT_EQ(body, request.body());
    
    // Test move string set
    request.setBody(std::string("Moved body content"));
    EXPECT_EQ("Moved body content", request.body());
}

TEST(RequestTest, MethodToString) {
    EXPECT_EQ("GET", methodToString(HttpMethod::GET));
    EXPECT_EQ("POST", methodToString(HttpMethod::POST));
    EXPECT_EQ("PUT", methodToString(HttpMethod::PUT));
    EXPECT_EQ("DELETE", methodToString(HttpMethod::DELETE));
    EXPECT_EQ("HEAD", methodToString(HttpMethod::HEAD));
    EXPECT_EQ("OPTIONS", methodToString(HttpMethod::OPTIONS));
    EXPECT_EQ("PATCH", methodToString(HttpMethod::PATCH));
}

TEST(RequestTest, StringToMethod) {
    EXPECT_EQ(HttpMethod::GET, stringToMethod("GET"));
    EXPECT_EQ(HttpMethod::POST, stringToMethod("POST"));
    EXPECT_EQ(HttpMethod::PUT, stringToMethod("PUT"));
    EXPECT_EQ(HttpMethod::DELETE, stringToMethod("DELETE"));
    EXPECT_EQ(HttpMethod::HEAD, stringToMethod("HEAD"));
    EXPECT_EQ(HttpMethod::OPTIONS, stringToMethod("OPTIONS"));
    EXPECT_EQ(HttpMethod::PATCH, stringToMethod("PATCH"));
    
    EXPECT_THROW(stringToMethod("INVALID"), std::invalid_argument);
}

}  // namespace
