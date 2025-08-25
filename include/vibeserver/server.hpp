#pragma once

#include <vibeserver/request.hpp>
#include <vibeserver/response.hpp>
#include <boost/asio/any_io_executor.hpp>
#include <chrono>
#include <functional>
#include <memory>
#include <string>

namespace vibeserver {

// Forward declarations
class ServerImpl;

class Server {
public:
    using RequestHandler = std::function<void(const Request&, Response&)>;
    using Ptr = std::unique_ptr<Server>;
    
    static Ptr create(boost::asio::any_io_executor& executor, const std::string& address, unsigned short port);
    
    virtual ~Server() = default;
    
    // Start the server asynchronously
    virtual void start() = 0;
    
    // Stop the server gracefully
    virtual void stop() = 0;
    
    // Set request handler
    virtual void setRequestHandler(RequestHandler handler) = 0;
    
    // Set activity timeout
    virtual void setActivityTimeout(std::chrono::milliseconds timeout) = 0;
};

}  // namespace vibeserver
