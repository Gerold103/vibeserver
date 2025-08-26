// ...existing includes...
#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <vibeserver/logging.hpp>
#include <vibeserver/server.hpp>

#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <vibeserver/logging.hpp>
#include <vibeserver/request_beast.hpp>
#include <vibeserver/server.hpp>

namespace vibe
{

namespace beast = boost::beast;
namespace http = beast::http;
namespace asio = boost::asio;
namespace ip = asio::ip;
using tcp = ip::tcp;

class ServerInstance
{
 public:
	using RequestHandler = Server::RequestHandler;

	ServerInstance(boost::asio::any_io_executor executor, const std::string& address, unsigned short port);
	void start();
	void stop();
	void setRequestHandler(RequestHandler handler);
	void setActivityTimeout(std::chrono::milliseconds timeout);
	unsigned short port() const;

 private:
	void doAccept();
	void onAccept(beast::error_code ec, tcp::socket socket);

	class Session;

	asio::any_io_executor executor_;
	tcp::acceptor acceptor_;
	std::string address_;
	unsigned short port_;
	std::chrono::milliseconds activityTimeout_;
	RequestHandler requestHandler_;
};

class ServerInstance::Session : public std::enable_shared_from_this<ServerInstance::Session>
{
 public:
	Session(tcp::socket&& socket, ServerInstance::RequestHandler& handler, std::chrono::milliseconds timeout);
	void start();

 private:
	void doRead();
	void onRead(beast::error_code ec, std::size_t bytes_transferred);
	void handleRequest();
	void doWrite(http::response<http::string_body>&& res);
	void onWrite(std::shared_ptr<http::response<http::string_body>> res,
	             beast::error_code ec,
	             std::size_t bytes_transferred);
	void doClose();

	beast::tcp_stream stream_;
	beast::flat_buffer buffer_;
	http::request<http::string_body> req_;
	ServerInstance::RequestHandler& handler_;
	std::chrono::milliseconds timeout_;
};

// --- ServerInstance Implementation ---

ServerInstance::ServerInstance(boost::asio::any_io_executor executor, const std::string& address, unsigned short port)
    : executor_(std::move(executor)),
      acceptor_(asio::make_strand(executor_)),
      address_(address),
      port_(port),
      activityTimeout_(std::chrono::seconds(60)),
      requestHandler_([](const Request&, Response& res) { res.setStatusCode(StatusCode::NotImplemented); })
{
}

void ServerInstance::start()
{
	beast::error_code ec;
	tcp::endpoint endpoint(ip::make_address(address_), port_);
	acceptor_.open(endpoint.protocol(), ec);
	if (ec)
	{
		logging::Logger::debug("Failed to open acceptor: " + ec.message());
		return;
	}
	acceptor_.set_option(asio::socket_base::reuse_address(true), ec);
	if (ec)
	{
		logging::Logger::debug("Failed to set reuse_address option: " + ec.message());
		return;
	}
	acceptor_.bind(endpoint, ec);
	if (ec)
	{
		logging::Logger::debug("Failed to bind acceptor: " + ec.message());
		return;
	}

	// If we bound to port 0, update with the actual port assigned by the OS
	if (port_ == 0)
	{
		port_ = acceptor_.local_endpoint().port();
	}
	acceptor_.listen(asio::socket_base::max_listen_connections, ec);
	if (ec)
	{
		logging::Logger::debug("Failed to listen: " + ec.message());
		return;
	}
	doAccept();
	logging::Logger::info("Server started on " + address_ + ":" + std::to_string(port_));
}

void ServerInstance::stop()
{
	acceptor_.close();
	logging::Logger::info("Server stopped");
}

void ServerInstance::setRequestHandler(RequestHandler handler)
{
	requestHandler_ = std::move(handler);
}

void ServerInstance::setActivityTimeout(std::chrono::milliseconds timeout)
{
	activityTimeout_ = timeout;
}

unsigned short ServerInstance::port() const
{
	return port_;
}

void ServerInstance::doAccept()
{
	std::cout << "DEBUG: Server: doAccept called" << std::endl;
	acceptor_.async_accept(asio::make_strand(executor_), [this](beast::error_code ec, tcp::socket socket) {
		std::cout << "DEBUG: Server: Accept callback triggered" << std::endl;
		onAccept(ec, std::move(socket));
	});
	std::cout << "DEBUG: Server: async_accept initiated" << std::endl;
}

void ServerInstance::onAccept(beast::error_code ec, tcp::socket socket)
{
	std::cout << "DEBUG: Server: onAccept called" << std::endl;
	if (ec)
	{
		std::cout << "DEBUG: Server: Accept failed: " << ec.message() << std::endl;
		logging::Logger::debug("Accept failed: " + ec.message());
	}
	else
	{
		std::cout << "DEBUG: Server: Creating session and starting it" << std::endl;
		std::make_shared<Session>(std::move(socket), requestHandler_, activityTimeout_)->start();
		std::cout << "DEBUG: Server: Session started" << std::endl;
	}
	if (acceptor_.is_open())
	{
		doAccept();
	}
}

// --- Session Implementation ---

ServerInstance::Session::Session(tcp::socket&& socket,
                                 ServerInstance::RequestHandler& handler,
                                 std::chrono::milliseconds timeout)
    : stream_(std::move(socket)), handler_(handler), timeout_(timeout)
{
}

void ServerInstance::Session::start()
{
	std::cout << "DEBUG: Server: Session::start called" << std::endl;
	doRead();
}

void ServerInstance::Session::doRead()
{
	std::cout << "DEBUG: Server: Session::doRead called" << std::endl;
	stream_.expires_after(timeout_);
	std::cout << "DEBUG: Server: Session timeout set" << std::endl;
	std::cout << "DEBUG: Server: Initiating async_read" << std::endl;
	http::async_read(stream_, buffer_, req_, beast::bind_front_handler(&Session::onRead, shared_from_this()));
	std::cout << "DEBUG: Server: async_read initiated" << std::endl;
}

void ServerInstance::Session::onRead(beast::error_code ec, std::size_t bytes_transferred)
{
	std::cout << "DEBUG: Server: Session::onRead called" << std::endl;
	boost::ignore_unused(bytes_transferred);
	if (ec == http::error::end_of_stream)
	{
		std::cout << "DEBUG: Server: End of stream, closing connection" << std::endl;
		return doClose();
	}
	if (ec)
	{
		std::cout << "DEBUG: Server: Read failed: " << ec.message() << std::endl;
		logging::Logger::debug("Read failed: " + ec.message());
		return;
	}
	std::cout << "DEBUG: Server: Read successful, calling handleRequest" << std::endl;
	handleRequest();
}

void ServerInstance::Session::handleRequest()
{
	std::cout << "DEBUG: Server: Session::handleRequest called" << std::endl;

	Request request;
	request.setMethod(toHttpMethod(req_.method()));
	request.setTarget(std::string(req_.target()));
	std::cout << "DEBUG: Server: Created Request with method " << static_cast<int>(request.method()) << " and target "
	          << request.target() << std::endl;

	for (const auto& field : req_)
	{
		request.addHeader(field.name_string(), field.value());
	}
	request.setBody(req_.body());
	std::cout << "DEBUG: Server: Request fully populated with headers and body" << std::endl;

	Response response;
	std::cout << "DEBUG: Server: Calling user-provided request handler" << std::endl;
	handler_(request, response);
	std::cout << "DEBUG: Server: Handler executed, status: " << static_cast<int>(response.statusCode()) << std::endl;

	http::response<http::string_body> res{static_cast<http::status>(response.statusCode()), req_.version()};
	res.set(http::field::server, BOOST_BEAST_VERSION_STRING);
	for (const auto& header : response.headers())
	{
		res.set(header.first, header.second);
	}
	res.body() = response.body();
	std::cout << "DEBUG: Server: Response body set: " << response.body() << std::endl;

	res.keep_alive(req_.keep_alive());
	if (!res.has_content_length() && !response.body().empty())
	{
		res.content_length(response.body().size());
	}
	std::cout << "DEBUG: Server: Response prepared, calling doWrite" << std::endl;
	doWrite(std::move(res));
}

void ServerInstance::Session::doWrite(http::response<http::string_body>&& res)
{
	std::cout << "DEBUG: Server: Session::doWrite called" << std::endl;
	stream_.expires_after(timeout_);
	auto sp = std::make_shared<http::response<http::string_body>>(std::move(res));
	std::cout << "DEBUG: Server: Initiating async_write" << std::endl;
	http::async_write(stream_, *sp, beast::bind_front_handler(&Session::onWrite, shared_from_this(), sp));
	std::cout << "DEBUG: Server: async_write initiated" << std::endl;
}

void ServerInstance::Session::onWrite(std::shared_ptr<http::response<http::string_body>> res,
                                      beast::error_code ec,
                                      std::size_t bytes_transferred)
{
	std::cout << "DEBUG: Server: Session::onWrite called" << std::endl;
	boost::ignore_unused(res);
	boost::ignore_unused(bytes_transferred);
	if (ec)
	{
		std::cout << "DEBUG: Server: Write failed: " << ec.message() << std::endl;
		logging::Logger::debug("Write failed: " + ec.message());
		return;
	}
	std::cout << "DEBUG: Server: Write successful" << std::endl;
	if (!res->keep_alive())
	{
		return doClose();
	}
	req_ = {};
	doRead();
}

void ServerInstance::Session::doClose()
{
	beast::error_code ec;
	stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
}

// --- Server forwarding ---

Server::Server(boost::asio::any_io_executor executor, const std::string& address, unsigned short port)
    : instance_(std::make_unique<ServerInstance>(std::move(executor), address, port))
{
}

Server::~Server() = default;

void Server::start()
{
	instance_->start();
}
void Server::stop()
{
	instance_->stop();
}
void Server::setRequestHandler(RequestHandler handler)
{
	instance_->setRequestHandler(std::move(handler));
}
void Server::setActivityTimeout(std::chrono::milliseconds timeout)
{
	instance_->setActivityTimeout(timeout);
}

unsigned short Server::port() const
{
	return instance_->port();
}

}  // namespace vibe
