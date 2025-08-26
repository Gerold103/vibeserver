
#pragma once

#include <vibeserver/request.hpp>
#include <vibeserver/response.hpp>
#include <boost/asio/any_io_executor.hpp>
#include <chrono>
#include <functional>
#include <memory>
#include <string>

namespace vibe {

class ClientInstance; // Forward declaration

class Client {
public:
    using RequestCallback = std::function<void(const Response&, const std::error_code&)>;

    Client(boost::asio::any_io_executor executor, const std::string& host, const std::string& port);
    ~Client();

    void sendRequest(const Request& request, RequestCallback callback);
    void setConnectTimeout(std::chrono::milliseconds timeout);
    void setActivityTimeout(std::chrono::milliseconds timeout);

private:
    std::unique_ptr<ClientInstance> instance_;
};

} // namespace vibe
