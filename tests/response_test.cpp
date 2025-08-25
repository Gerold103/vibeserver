#include <vibeserver/response.hpp>
#include <gtest/gtest.h>

namespace {

using namespace vibeserver;

TEST(ResponseTest, DefaultConstructor) {
    Response response;
    EXPECT_EQ(StatusCode::OK, response.statusCode());
    EXPECT_TRUE(response.body().empty());
    EXPECT_TRUE(response.headers().empty());
}

TEST(ResponseTest, Constructor) {
    Response response(StatusCode::NotFound);
    EXPECT_EQ(StatusCode::NotFound, response.statusCode());
    EXPECT_TRUE(response.body().empty());
    EXPECT_TRUE(response.headers().empty());
}

TEST(ResponseTest, StatusCode) {
    Response response;
    EXPECT_EQ(StatusCode::OK, response.statusCode());
    
    response.setStatusCode(StatusCode::BadRequest);
    EXPECT_EQ(StatusCode::BadRequest, response.statusCode());
}

TEST(ResponseTest, Headers) {
    Response response;
    
    // Add headers
    response.addHeader("Content-Type", "application/json");
    response.addHeader("Server", "VibeServer");
    
    // Check headers
    EXPECT_TRUE(response.hasHeader("Content-Type"));
    EXPECT_TRUE(response.hasHeader("Server"));
    EXPECT_FALSE(response.hasHeader("Not-Present"));
    
    // Check header values
    EXPECT_EQ("application/json", response.getHeader("Content-Type"));
    EXPECT_EQ("VibeServer", response.getHeader("Server"));
    EXPECT_EQ("", response.getHeader("Not-Present"));
    
    // Check headers map
    const auto& headers = response.headers();
    EXPECT_EQ(2, headers.size());
    
    auto it = headers.find("Server");
    EXPECT_NE(headers.end(), it);
    EXPECT_EQ("VibeServer", it->second);
}

TEST(ResponseTest, Body) {
    Response response;
    
    // Test const string set
    std::string body = "Response body content";
    response.setBody(body);
    EXPECT_EQ(body, response.body());
    
    // Test move string set
    response.setBody(std::string("Moved body content"));
    EXPECT_EQ("Moved body content", response.body());
}

TEST(ResponseTest, StatusCodeToString) {
    EXPECT_EQ("200", statusCodeToString(StatusCode::OK));
    EXPECT_EQ("404", statusCodeToString(StatusCode::NotFound));
    EXPECT_EQ("500", statusCodeToString(StatusCode::InternalServerError));
}

TEST(ResponseTest, ReasonPhrase) {
    EXPECT_EQ("OK", reasonPhrase(StatusCode::OK));
    EXPECT_EQ("Not Found", reasonPhrase(StatusCode::NotFound));
    EXPECT_EQ("Internal Server Error", reasonPhrase(StatusCode::InternalServerError));
    
    // Cast to make a non-standard status code
    EXPECT_EQ("Unknown", reasonPhrase(static_cast<StatusCode>(999)));
}

}  // namespace
