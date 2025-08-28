
#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace boost
{
namespace asio
{
class any_io_executor;
}
}  // namespace boost

#include "vibeserver/request.hpp"
#include "vibeserver/response.hpp"

namespace vibe
{

class ServerInstance;  // Forward declaration

using ServerRequestHandler = std::function<void(const Request&, Response&)>;

struct ServerParams
{
	std::string host;
	unsigned short port;
	std::chrono::milliseconds activityTimeout = std::chrono::seconds(60);
	ServerRequestHandler requestHandler;  // No default, server won't start if empty
};

class Server
{
 public:
	Server(boost::asio::any_io_executor executor, ServerParams params);
	~Server();

	void start();
	void stop();
	unsigned short port() const;

 private:
	std::unique_ptr<ServerInstance> instance_;
};

}  // namespace vibe
