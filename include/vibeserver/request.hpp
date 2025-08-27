#pragma once

#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace vibe
{

enum class HttpMethod
{
	GET,
	POST,
	PUT,
	DELETE,
	HEAD,
	OPTIONS,
	PATCH
};

class Request
{
 public:
	using HeadersMap = std::map<std::string, std::string>;
	using Ptr = std::shared_ptr<Request>;

	Request() : method_(HttpMethod::GET), target_("/")
	{
	}
	Request(HttpMethod method, std::string_view target);

	HttpMethod method() const;
	void setMethod(HttpMethod method);

	std::string_view target() const;
	void setTarget(std::string_view target);

	const HeadersMap& headers() const;
	void addHeader(std::string_view name, std::string_view value);
	bool hasHeader(std::string_view name) const;
	std::string getHeader(std::string_view name) const;

	std::string_view body() const;
	void setBody(std::string_view body);
	void setBody(std::string&& body);
	// Specific overload for string literals
	void setBody(const char* str);

 private:
	HttpMethod method_;
	std::string target_;
	HeadersMap headers_;
	std::string body_;
};

std::string methodToString(HttpMethod method);
HttpMethod stringToMethod(std::string_view method);
}  // namespace vibe
