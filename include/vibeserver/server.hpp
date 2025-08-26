
#pragma once

#include <vibeserver/request.hpp>
#include <vibeserver/response.hpp>
#include <boost/asio/any_io_executor.hpp>
#include <chrono>
#include <functional>
#include <memory>
#include <string>

namespace vibe {

class ServerInstance; // Forward declaration

class Server {
public:
    using RequestHandler = std::function<void(const Request&, Response&)>;

    Server(boost::asio::any_io_executor executor, const std::string& address, unsigned short port);
    ~Server();

    void start();
    void stop();
    void setRequestHandler(RequestHandler handler);
    void setActivityTimeout(std::chrono::milliseconds timeout);

private:
    std::unique_ptr<ServerInstance> instance_;
};

} // namespace vibe
