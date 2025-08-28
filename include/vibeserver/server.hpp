
#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <boost/asio/any_io_executor.hpp>

#include "vibeserver/request.hpp"
#include "vibeserver/response.hpp"

namespace vibe
{

class ServerInstance;  // Forward declaration

class Server
{
 public:
	using RequestHandler = std::function<void(const Request&, Response&)>;

	Server(boost::asio::any_io_executor executor, std::string_view address, unsigned short port);
	~Server();

	void start();
	void stop();
	void setRequestHandler(RequestHandler handler);
	void setActivityTimeout(std::chrono::milliseconds timeout);
	unsigned short port() const;

 private:
	std::unique_ptr<ServerInstance> instance_;
};

}  // namespace vibe
