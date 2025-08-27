
#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <boost/asio/any_io_executor.hpp>
#include <vibeserver/request.hpp>
#include <vibeserver/response.hpp>

namespace vibe
{

class ClientInstance;  // Forward declaration

class Client
{
 public:
	using RequestCallback = std::function<void(const Response&, const std::error_code&)>;

	Client(boost::asio::any_io_executor executor, std::string_view host, std::string_view port);
	~Client();

	void sendRequest(const Request& request, RequestCallback callback);
	void setConnectTimeout(std::chrono::milliseconds timeout);
	void setActivityTimeout(std::chrono::milliseconds timeout);

 private:
	std::unique_ptr<ClientInstance> instance_;
};

}  // namespace vibe
