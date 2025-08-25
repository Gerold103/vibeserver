#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace vibeserver {

enum class HttpMethod {
    GET,
    POST,
    PUT,
    DELETE,
    HEAD,
    OPTIONS,
    PATCH
};

class Request {
public:
    using HeadersMap = std::map<std::string, std::string>;
    using Ptr = std::shared_ptr<Request>;

    Request() : method_(HttpMethod::GET), target_("/") {}
    Request(HttpMethod method, const std::string& target);

    HttpMethod method() const;
    void setMethod(HttpMethod method);

    const std::string& target() const;
    void setTarget(const std::string& target);

    const HeadersMap& headers() const;
    void addHeader(const std::string& name, const std::string& value);
    bool hasHeader(const std::string& name) const;
    std::string getHeader(const std::string& name) const;

    const std::string& body() const;
    void setBody(const std::string& body);
    void setBody(std::string&& body);

private:
    HttpMethod method_;
    std::string target_;
    HeadersMap headers_;
    std::string body_;
};

std::string methodToString(HttpMethod method);
HttpMethod stringToMethod(const std::string& method);

}  // namespace vibeserver
