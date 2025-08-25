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
class ClientImpl;

class Client {
public:
    using RequestCallback = std::function<void(const Response&, const std::error_code&)>;
    using Ptr = std::unique_ptr<Client>;

    static Ptr create(boost::asio::any_io_executor& executor, const std::string& host, const std::string& port);
    
    virtual ~Client() = default;

    // Asynchronously send a request and receive a response
    virtual void sendRequest(const Request& request, RequestCallback callback) = 0;
    
    // Set connection timeout
    virtual void setConnectTimeout(std::chrono::milliseconds timeout) = 0;
    
    // Set activity timeout
    virtual void setActivityTimeout(std::chrono::milliseconds timeout) = 0;
};

}  // namespace vibeserver
