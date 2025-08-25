#include <vibeserver/request.hpp>
#include <algorithm>
#include <stdexcept>

namespace vibeserver {

Request::Request(HttpMethod method, const std::string& target)
    : method_(method), target_(target)
{
}

HttpMethod Request::method() const
{
    return method_;
}

void Request::setMethod(HttpMethod method)
{
    method_ = method;
}

const std::string& Request::target() const
{
    return target_;
}

void Request::setTarget(const std::string& target)
{
    target_ = target;
}

const Request::HeadersMap& Request::headers() const
{
    return headers_;
}

void Request::addHeader(const std::string& name, const std::string& value)
{
    headers_[name] = value;
}

bool Request::hasHeader(const std::string& name) const
{
    return headers_.find(name) != headers_.end();
}

std::string Request::getHeader(const std::string& name) const
{
    auto it = headers_.find(name);
    if (it != headers_.end()) {
        return it->second;
    }
    return "";
}

const std::string& Request::body() const
{
    return body_;
}

void Request::setBody(const std::string& body)
{
    body_ = body;
}

void Request::setBody(std::string&& body)
{
    body_ = std::move(body);
}

std::string methodToString(HttpMethod method)
{
    switch (method) {
        case HttpMethod::GET:
            return "GET";
        case HttpMethod::POST:
            return "POST";
        case HttpMethod::PUT:
            return "PUT";
        case HttpMethod::DELETE:
            return "DELETE";
        case HttpMethod::HEAD:
            return "HEAD";
        case HttpMethod::OPTIONS:
            return "OPTIONS";
        case HttpMethod::PATCH:
            return "PATCH";
        default:
            return "UNKNOWN";
    }
}

HttpMethod stringToMethod(const std::string& method)
{
    if (method == "GET") return HttpMethod::GET;
    if (method == "POST") return HttpMethod::POST;
    if (method == "PUT") return HttpMethod::PUT;
    if (method == "DELETE") return HttpMethod::DELETE;
    if (method == "HEAD") return HttpMethod::HEAD;
    if (method == "OPTIONS") return HttpMethod::OPTIONS;
    if (method == "PATCH") return HttpMethod::PATCH;
    
    throw std::invalid_argument("Unknown HTTP method: " + method);
}

}  // namespace vibeserver
