#include <vibeserver/server.hpp>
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

class ServerImpl : public Server, public std::enable_shared_from_this<ServerImpl> {
public:
    ServerImpl(asio::any_io_executor executor, const std::string& address, unsigned short port)
        : executor_(std::move(executor)),
          acceptor_(asio::make_strand(executor_)),
          address_(address),
          port_(port),
          activityTimeout_(std::chrono::seconds(60)),
          requestHandler_([](const Request&, Response& res) { 
              res.setStatusCode(StatusCode::NotImplemented); 
          })
    {
    }

    void start() override {
        beast::error_code ec;

        // Open the acceptor
        tcp::endpoint endpoint(ip::make_address(address_), port_);
        acceptor_.open(endpoint.protocol(), ec);
        if (ec) {
            logging::Logger::debug("Failed to open acceptor: " + ec.message());
            return;
        }

        // Allow address reuse
        acceptor_.set_option(asio::socket_base::reuse_address(true), ec);
        if (ec) {
            logging::Logger::debug("Failed to set reuse_address option: " + ec.message());
            return;
        }

        // Bind to the server address
        acceptor_.bind(endpoint, ec);
        if (ec) {
            logging::Logger::debug("Failed to bind acceptor: " + ec.message());
            return;
        }

        // Start listening for connections
        acceptor_.listen(asio::socket_base::max_listen_connections, ec);
        if (ec) {
            logging::Logger::debug("Failed to listen: " + ec.message());
            return;
        }

        // Start accepting connections
        doAccept();
        
        logging::Logger::info("Server started on " + address_ + ":" + std::to_string(port_));
    }

    void stop() override {
        // Close the acceptor to stop accepting new connections
        acceptor_.close();
        logging::Logger::info("Server stopped");
    }

    void setRequestHandler(RequestHandler handler) override {
        requestHandler_ = std::move(handler);
    }

    void setActivityTimeout(std::chrono::milliseconds timeout) override {
        activityTimeout_ = timeout;
    }

private:
    void doAccept() {
        acceptor_.async_accept(
            asio::make_strand(executor_),
            beast::bind_front_handler(
                &ServerImpl::onAccept,
                shared_from_this()));
    }

    void onAccept(beast::error_code ec, tcp::socket socket) {
        if (ec) {
            logging::Logger::debug("Accept failed: " + ec.message());
        } else {
            // Create a new session for this connection
            std::make_shared<Session>(
                std::move(socket),
                requestHandler_,
                activityTimeout_)
                ->start();
        }

        // Accept another connection
        if (acceptor_.is_open()) {
            doAccept();
        }
    }

    class Session : public std::enable_shared_from_this<Session> {
    public:
        Session(tcp::socket&& socket, RequestHandler& handler, std::chrono::milliseconds timeout)
            : stream_(std::move(socket)), handler_(handler), timeout_(timeout)
        {
        }

        void start() {
            // Read a request
            doRead();
        }

    private:
        void doRead() {
            // Set the timeout
            stream_.expires_after(timeout_);

            // Read the request
            http::async_read(
                stream_,
                buffer_,
                req_,
                beast::bind_front_handler(
                    &Session::onRead,
                    shared_from_this()));
        }

        void onRead(beast::error_code ec, std::size_t bytes_transferred) {
            boost::ignore_unused(bytes_transferred);

            if (ec == http::error::end_of_stream) {
                // Connection closed by the client
                return doClose();
            }

            if (ec) {
                logging::Logger::debug("Read failed: " + ec.message());
                return;
            }

            // Process the request
            handleRequest();
        }

        void handleRequest() {
            // Convert beast::http::request to our Request
            Request request;
            request.setMethod(static_cast<HttpMethod>(static_cast<int>(req_.method())));
            request.setTarget(std::string(req_.target()));
            
            // Copy headers
            for (const auto& field : req_) {
                request.addHeader(field.name_string(), field.value());
            }
            
            // Copy body
            request.setBody(req_.body());

            // Prepare response
            Response response;

            // Call the handler
            handler_(request, response);

            // Convert our Response to beast::http::response
            http::response<http::string_body> res{
                static_cast<http::status>(response.statusCode()),
                req_.version()};
            res.set(http::field::server, BOOST_BEAST_VERSION_STRING);
            
            // Copy headers
            for (const auto& header : response.headers()) {
                res.set(header.first, header.second);
            }
            
            // Copy body
            res.body() = response.body();
            
            // Keep-alive handling
            res.keep_alive(req_.keep_alive());
            
            // Add content-length if not present
            if (!res.has_content_length() && !response.body().empty()) {
                res.content_length(response.body().size());
            }

            // Send the response
            doWrite(std::move(res));
        }

        void doWrite(http::response<http::string_body>&& res) {
            // Set the timeout
            stream_.expires_after(timeout_);

            // Write the response
            auto sp = std::make_shared<http::response<http::string_body>>(std::move(res));
            
            http::async_write(
                stream_,
                *sp,
                beast::bind_front_handler(
                    &Session::onWrite,
                    shared_from_this(),
                    sp));
        }

        void onWrite(std::shared_ptr<http::response<http::string_body>> res,
                    beast::error_code ec,
                    std::size_t bytes_transferred) {
            boost::ignore_unused(res);
            boost::ignore_unused(bytes_transferred);

            if (ec) {
                logging::Logger::debug("Write failed: " + ec.message());
                return;
            }

            if (!res->keep_alive()) {
                // This was the last response, close the connection
                return doClose();
            }

            // Read another request
            req_ = {};
            doRead();
        }

        void doClose() {
            beast::error_code ec;
            stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
            // Ignore errors, the socket might already be closed
        }

    private:
        beast::tcp_stream stream_;
        beast::flat_buffer buffer_;
        http::request<http::string_body> req_;
        RequestHandler& handler_;
        std::chrono::milliseconds timeout_;
    };

private:
    asio::any_io_executor executor_;
    tcp::acceptor acceptor_;
    std::string address_;
    unsigned short port_;
    std::chrono::milliseconds activityTimeout_;
    RequestHandler requestHandler_;
};

Server::Ptr Server::create(asio::any_io_executor executor, const std::string& address, unsigned short port) {
    struct MakeSharedEnabler : public ServerImpl {
        MakeSharedEnabler(asio::any_io_executor executor, const std::string& address, unsigned short port)
            : ServerImpl(std::move(executor), address, port) {}
    };

    return std::make_unique<MakeSharedEnabler>(std::move(executor), address, port);
}

}  // namespace vibeserver
