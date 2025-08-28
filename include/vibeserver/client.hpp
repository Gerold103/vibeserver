
#pragma once

#include "vibeserver/request.hpp"
#include "vibeserver/response.hpp"

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <boost/asio/any_io_executor.hpp>

namespace vibe
{

class ClientInstance;  // Forward declaration

class Client
{
 public:
	using RequestCallback = std::function<void(const Response&, const std::error_code&)>;

	Client(boost::asio::any_io_executor executor, std::string_view host, std::string_view port);
	~Client();

	void sendRequest(const Request& request,
	                 RequestCallback callback,
	                 std::chrono::milliseconds timeout = std::chrono::seconds(30));

 private:
	std::unique_ptr<ClientInstance> instance_;
};

}  // namespace vibe
