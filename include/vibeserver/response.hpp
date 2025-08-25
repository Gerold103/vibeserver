#pragma once

#include <map>
#include <memory>
#include <string>

namespace vibeserver {

enum class StatusCode {
    // 2xx
    OK = 200,
    Created = 201,
    Accepted = 202,
    NoContent = 204,

    // 3xx
    MovedPermanently = 301,
    Found = 302,
    SeeOther = 303,
    NotModified = 304,
    TemporaryRedirect = 307,
    PermanentRedirect = 308,

    // 4xx
    BadRequest = 400,
    Unauthorized = 401,
    Forbidden = 403,
    NotFound = 404,
    MethodNotAllowed = 405,
    RequestTimeout = 408,
    Conflict = 409,
    Gone = 410,
    LengthRequired = 411,
    PreconditionFailed = 412,
    PayloadTooLarge = 413,
    URITooLong = 414,
    UnsupportedMediaType = 415,

    // 5xx
    InternalServerError = 500,
    NotImplemented = 501,
    BadGateway = 502,
    ServiceUnavailable = 503,
    GatewayTimeout = 504
};

class Response {
public:
    using HeadersMap = std::map<std::string, std::string>;
    using Ptr = std::shared_ptr<Response>;

    Response() = default;
    explicit Response(StatusCode statusCode);

    StatusCode statusCode() const;
    void setStatusCode(StatusCode statusCode);

    const HeadersMap& headers() const;
    void addHeader(const std::string& name, const std::string& value);
    bool hasHeader(const std::string& name) const;
    std::string getHeader(const std::string& name) const;

    const std::string& body() const;
    void setBody(const std::string& body);
    void setBody(std::string&& body);

private:
    StatusCode statusCode_ = StatusCode::OK;
    HeadersMap headers_;
    std::string body_;
};

std::string statusCodeToString(StatusCode statusCode);
std::string reasonPhrase(StatusCode statusCode);

}  // namespace vibeserver
