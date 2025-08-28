#include "vibeserver/request.hpp"

#include <algorithm>
#include <stdexcept>

namespace vibe
{

Request::Request(HttpMethod method, std::string_view target) : method_(method), target_(target)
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

std::string_view Request::target() const
{
	return target_;
}

void Request::setTarget(std::string_view target)
{
	target_ = target;
}

const Request::HeadersMap& Request::headers() const
{
	return headers_;
}

void Request::addHeader(std::string_view name, std::string_view value)
{
	headers_[std::string(name)] = std::string(value);
}

bool Request::hasHeader(std::string_view name) const
{
	return headers_.find(std::string(name)) != headers_.end();
}

std::string Request::getHeader(std::string_view name) const
{
	auto it = headers_.find(std::string(name));
	if (it != headers_.end())
	{
		return it->second;
	}
	return "";
}

std::string_view Request::body() const
{
	return body_;
}

void Request::setBody(std::string_view body)
{
	body_ = body;
}

void Request::setBody(std::string&& body)
{
	body_ = std::move(body);
}

void Request::setBody(const char* str)
{
	body_ = str;
}

std::string methodToString(HttpMethod method)
{
	switch (method)
	{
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

HttpMethod stringToMethod(std::string_view method)
{
	if (method == "GET")
		return HttpMethod::GET;
	if (method == "POST")
		return HttpMethod::POST;
	if (method == "PUT")
		return HttpMethod::PUT;
	if (method == "DELETE")
		return HttpMethod::DELETE;
	if (method == "HEAD")
		return HttpMethod::HEAD;
	if (method == "OPTIONS")
		return HttpMethod::OPTIONS;
	if (method == "PATCH")
		return HttpMethod::PATCH;

	throw std::invalid_argument("Unknown HTTP method: " + std::string(method));
}

}  // namespace vibe
