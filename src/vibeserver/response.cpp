#include <vibeserver/response.hpp>
#include <unordered_map>

namespace vibeserver {

Response::Response(StatusCode statusCode)
    : statusCode_(statusCode)
{
}

StatusCode Response::statusCode() const
{
    return statusCode_;
}

void Response::setStatusCode(StatusCode statusCode)
{
    statusCode_ = statusCode;
}

const Response::HeadersMap& Response::headers() const
{
    return headers_;
}

void Response::addHeader(const std::string& name, const std::string& value)
{
    headers_[name] = value;
}

bool Response::hasHeader(const std::string& name) const
{
    return headers_.find(name) != headers_.end();
}

std::string Response::getHeader(const std::string& name) const
{
    auto it = headers_.find(name);
    if (it != headers_.end()) {
        return it->second;
    }
    return "";
}

const std::string& Response::body() const
{
    return body_;
}

void Response::setBody(const std::string& body)
{
    body_ = body;
}

void Response::setBody(std::string&& body)
{
    body_ = std::move(body);
}

std::string statusCodeToString(StatusCode statusCode)
{
    return std::to_string(static_cast<int>(statusCode));
}

std::string reasonPhrase(StatusCode statusCode)
{
    static const std::unordered_map<StatusCode, std::string> reasonPhrases = {
        {StatusCode::OK, "OK"},
        {StatusCode::Created, "Created"},
        {StatusCode::Accepted, "Accepted"},
        {StatusCode::NoContent, "No Content"},
        {StatusCode::MovedPermanently, "Moved Permanently"},
        {StatusCode::Found, "Found"},
        {StatusCode::SeeOther, "See Other"},
        {StatusCode::NotModified, "Not Modified"},
        {StatusCode::TemporaryRedirect, "Temporary Redirect"},
        {StatusCode::PermanentRedirect, "Permanent Redirect"},
        {StatusCode::BadRequest, "Bad Request"},
        {StatusCode::Unauthorized, "Unauthorized"},
        {StatusCode::Forbidden, "Forbidden"},
        {StatusCode::NotFound, "Not Found"},
        {StatusCode::MethodNotAllowed, "Method Not Allowed"},
        {StatusCode::RequestTimeout, "Request Timeout"},
        {StatusCode::Conflict, "Conflict"},
        {StatusCode::Gone, "Gone"},
        {StatusCode::LengthRequired, "Length Required"},
        {StatusCode::PreconditionFailed, "Precondition Failed"},
        {StatusCode::PayloadTooLarge, "Payload Too Large"},
        {StatusCode::URITooLong, "URI Too Long"},
        {StatusCode::UnsupportedMediaType, "Unsupported Media Type"},
        {StatusCode::InternalServerError, "Internal Server Error"},
        {StatusCode::NotImplemented, "Not Implemented"},
        {StatusCode::BadGateway, "Bad Gateway"},
        {StatusCode::ServiceUnavailable, "Service Unavailable"},
        {StatusCode::GatewayTimeout, "Gateway Timeout"}
    };

    auto it = reasonPhrases.find(statusCode);
    if (it != reasonPhrases.end()) {
        return it->second;
    }
    return "Unknown";
}

}  // namespace vibeserver
