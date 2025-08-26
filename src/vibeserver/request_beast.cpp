#include <vibeserver/request_beast.hpp>

namespace vibe
{

namespace beast = boost::beast;
namespace http = beast::http;

boost::beast::http::verb toBeastVerb(HttpMethod method)
{
	switch (method)
	{
		case HttpMethod::GET:
			return http::verb::get;
		case HttpMethod::POST:
			return http::verb::post;
		case HttpMethod::PUT:
			return http::verb::put;
		case HttpMethod::DELETE:
			return http::verb::delete_;
		case HttpMethod::HEAD:
			return http::verb::head;
		case HttpMethod::OPTIONS:
			return http::verb::options;
		case HttpMethod::PATCH:
			return http::verb::patch;
		default:
			return http::verb::get;  // Default to GET as a safe fallback
	}
}

HttpMethod toHttpMethod(boost::beast::http::verb verb)
{
	switch (verb)
	{
		case http::verb::get:
			return HttpMethod::GET;
		case http::verb::post:
			return HttpMethod::POST;
		case http::verb::put:
			return HttpMethod::PUT;
		case http::verb::delete_:
			return HttpMethod::DELETE;
		case http::verb::head:
			return HttpMethod::HEAD;
		case http::verb::options:
			return HttpMethod::OPTIONS;
		case http::verb::patch:
			return HttpMethod::PATCH;
		default:
			return HttpMethod::GET;  // Default to GET as a safe fallback
	}
}

}  // namespace vibe
