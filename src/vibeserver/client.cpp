#include <vibeserver/client.hpp>
#include <vibeserver/logging.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>

namespace vibeserver {

namespace beast = boost::beast;
namespace http = beast::http;
namespace asio = boost::asio;
namespace ip = asio::ip;
using tcp = ip::tcp;

class ClientImpl : public Client, public std::enable_shared_from_this<ClientImpl> {
public:
    ClientImpl(asio::any_io_executor executor, const std::string& host, const std::string& port)
        : executor_(std::move(executor)),
          resolver_(executor_),
          host_(host),
          port_(port),
          connectTimeout_(std::chrono::seconds(30)),
          activityTimeout_(std::chrono::seconds(60))
    {
    }

    // Define the Connection struct
    struct Connection : public std::enable_shared_from_this<Connection> {
        explicit Connection(const asio::any_io_executor& executor)
            : stream(executor)
        {
        }

        beast::tcp_stream stream;
        beast::flat_buffer buffer;
        http::response_parser<http::string_body> parser;
    };

    void sendRequest(const Request& request, RequestCallback callback) override {
        auto sharedThis = shared_from_this();
        
        // Resolve the host name and port
        resolver_.async_resolve(
            host_, port_,
            [sharedThis, request, callback](const beast::error_code& ec, tcp::resolver::results_type results) {
                if (ec) {
                    logging::Logger::debug("Resolve failed: " + ec.message());
                    callback({}, ec);
                    return;
                }
                sharedThis->onResolve(request, callback, results);
            });
    }

    void setConnectTimeout(std::chrono::milliseconds timeout) override {
        connectTimeout_ = timeout;
    }

    void setActivityTimeout(std::chrono::milliseconds timeout) override {
        activityTimeout_ = timeout;
    }

private:
    void onResolve(const Request& request, RequestCallback callback, tcp::resolver::results_type results) {
        // Create a new connection
        auto connection = std::make_shared<Connection>(executor_);
        
        // Set up the connection with timeouts
        connection->stream.expires_after(connectTimeout_);
        
        // Connect to the endpoint
        beast::get_lowest_layer(connection->stream).async_connect(
            results,
            [this, connection, request, callback](const beast::error_code& ec, tcp::endpoint) {
                if (ec) {
                    logging::Logger::debug("Connect failed: " + ec.message());
                    callback({}, ec);
                    return;
                }
                onConnect(connection, request, callback);
            });
    }

    void onConnect(std::shared_ptr<Connection> connection, const Request& request, RequestCallback callback) {
        // Set the timeout for the operation
        beast::get_lowest_layer(connection->stream).expires_after(activityTimeout_);

        // Convert the Request to a beast::http::request
        http::request<http::string_body> req{static_cast<http::verb>(request.method()), 
                                          request.target(), 11};
        req.set(http::field::host, host_);
        req.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);
        
        // Add headers from the request
        for (const auto& header : request.headers()) {
            req.set(header.first, header.second);
        }
        
        // Set the body
        if (!request.body().empty()) {
            req.body() = request.body();
            req.prepare_payload();
        }

        // Send the request
        http::async_write(connection->stream, req,
            [this, connection, callback](beast::error_code ec, std::size_t bytes_transferred) {
                boost::ignore_unused(bytes_transferred);
                if (ec) {
                    logging::Logger::debug("Write failed: " + ec.message());
                    callback({}, ec);
                    return;
                }
                onWrite(connection, callback);
            });
    }

    void onWrite(std::shared_ptr<Connection> connection, RequestCallback callback) {
        // Set the timeout for the operation
        beast::get_lowest_layer(connection->stream).expires_after(activityTimeout_);

        // Receive the HTTP response - no need to reset parser, it's used only once per request
        http::async_read(connection->stream, connection->buffer, connection->parser,
            [connection, callback](beast::error_code ec, std::size_t bytes_transferred) {
                boost::ignore_unused(bytes_transferred);
                
                if (ec) {
                    logging::Logger::debug("Read failed: " + ec.message());
                    callback({}, ec);
                    return;
                }

                // Convert the beast::http::response to our Response
                auto& beastResponse = connection->parser.get();
                Response response(static_cast<StatusCode>(beastResponse.result_int()));
                
                // Copy headers
                for (const auto& field : beastResponse) {
                    response.addHeader(field.name_string(), field.value());
                }
                
                // Copy body
                response.setBody(beastResponse.body());
                
                // Call the callback with the response
                callback(response, ec);
            });
    }

private:
    asio::any_io_executor executor_;
    tcp::resolver resolver_;
    std::string host_;
    std::string port_;
    std::chrono::milliseconds connectTimeout_;
    std::chrono::milliseconds activityTimeout_;
};

Client::Ptr Client::create(asio::any_io_executor executor, const std::string& host, const std::string& port) {
    struct MakeSharedEnabler : public ClientImpl {
        MakeSharedEnabler(asio::any_io_executor executor, const std::string& host, const std::string& port)
            : ClientImpl(std::move(executor), host, port) {}
    };

    return std::make_unique<MakeSharedEnabler>(std::move(executor), host, port);
}

}  // namespace vibeserver
