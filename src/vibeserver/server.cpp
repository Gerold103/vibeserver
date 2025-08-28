#include "vibeserver/server.hpp"

#include "vibeserver/logging.hpp"
#include "vibeserver/request_beast.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>

namespace vibe
{

namespace beast = boost::beast;
namespace http = beast::http;
namespace asio = boost::asio;
namespace ip = asio::ip;
using tcp = ip::tcp;

class ServerInstance : public std::enable_shared_from_this<ServerInstance>
{
 public:
	ServerInstance(boost::asio::any_io_executor executor, ServerParams params);
	~ServerInstance();
	void start();
	void stop();
	unsigned short port() const;

 private:
	void doAccept();
	void onAccept(beast::error_code ec, tcp::socket socket);

	class Session;

	asio::strand<asio::any_io_executor> strand_;
	asio::any_io_executor executor_;
	tcp::acceptor acceptor_;
	std::string address_;
	unsigned short port_;
	std::chrono::milliseconds activityTimeout_;
	ServerRequestHandler requestHandler_;
};

class ServerInstance::Session : public std::enable_shared_from_this<ServerInstance::Session>
{
 public:
	Session(boost::asio::any_io_executor executor,
	        tcp::socket&& socket,
	        ServerRequestHandler handler,
	        std::chrono::milliseconds timeout);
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
	void resetTimer();
	void onTimeout(beast::error_code ec);

	asio::strand<asio::any_io_executor> strand_;
	tcp::socket socket_;
	asio::steady_timer timer_;
	beast::flat_buffer buffer_;
	http::request<http::string_body> req_;
	ServerRequestHandler handler_;
	std::chrono::milliseconds timeout_;
};

// --- ServerInstance Implementation ---

ServerInstance::ServerInstance(boost::asio::any_io_executor executor, ServerParams params)
    : strand_(asio::make_strand(executor)),
      executor_(executor),
      acceptor_(strand_),
      address_(std::move(params.host)),
      port_(params.port),
      activityTimeout_(params.activityTimeout),
      requestHandler_(std::move(params.requestHandler))
{
}

ServerInstance::~ServerInstance()
{
	stop();
}

void ServerInstance::start()
{
	asio::post(strand_, [self = shared_from_this()]() {
		// Don't start if acceptor is already open
		if (self->acceptor_.is_open())
		{
			return;
		}

		// Don't start if request handler is empty
		if (!self->requestHandler_)
		{
			logDebug("Server not started: request handler is empty");
			return;
		}

		beast::error_code ec;
		tcp::endpoint endpoint(ip::make_address(self->address_), self->port_);
		self->acceptor_.open(endpoint.protocol(), ec);
		if (ec)
		{
			logDebug("Failed to open acceptor: " + ec.message());
			return;
		}
		self->acceptor_.set_option(asio::socket_base::reuse_address(true), ec);
		if (ec)
		{
			logDebug("Failed to set reuse_address option: " + ec.message());
			return;
		}
		self->acceptor_.bind(endpoint, ec);
		if (ec)
		{
			logDebug("Failed to bind acceptor: " + ec.message());
			return;
		}

		// If we bound to port 0, update with the actual port assigned by the OS
		if (self->port_ == 0)
		{
			self->port_ = self->acceptor_.local_endpoint().port();
		}
		self->acceptor_.listen(asio::socket_base::max_listen_connections, ec);
		if (ec)
		{
			logDebug("Failed to listen: " + ec.message());
			return;
		}
		self->doAccept();
		logInfo("Server started on " + self->address_ + ":" + std::to_string(self->port_));
	});
}

void ServerInstance::stop()
{
	asio::post(strand_, [self = shared_from_this()]() {
		if (self->acceptor_.is_open())
		{
			self->acceptor_.close();
			logInfo("Server stopped");
		}
	});
}

unsigned short ServerInstance::port() const
{
	return port_;
}

void ServerInstance::doAccept()
{
	acceptor_.async_accept(executor_, [self = shared_from_this()](beast::error_code ec, tcp::socket socket) {
		self->onAccept(ec, std::move(socket));
	});
}

void ServerInstance::onAccept(beast::error_code ec, tcp::socket socket)
{
	if (ec)
	{
		logDebug("Accept failed: " + ec.message());
	}
	else
	{
		std::make_shared<Session>(executor_, std::move(socket), requestHandler_, activityTimeout_)->start();
	}

	if (acceptor_.is_open())
	{
		doAccept();
	}
}

// --- Session Implementation ---

ServerInstance::Session::Session(boost::asio::any_io_executor executor,
                                 tcp::socket&& socket,
                                 ServerRequestHandler handler,
                                 std::chrono::milliseconds timeout)
    : strand_(asio::make_strand(executor)),
      socket_(std::move(socket)),
      timer_(strand_),
      handler_(std::move(handler)),
      timeout_(timeout)
{
}

void ServerInstance::Session::start()
{
	asio::post(strand_, [self = shared_from_this()]() {
		self->resetTimer();
		self->doRead();
	});
}

void ServerInstance::Session::resetTimer()
{
	timer_.expires_after(timeout_);
	timer_.async_wait([self = shared_from_this()](beast::error_code ec) { self->onTimeout(ec); });
}

void ServerInstance::Session::onTimeout(beast::error_code ec)
{
	if (ec)
	{
		// Timer was cancelled or rescheduled, do nothing
		return;
	}

	// Timeout occurred, close the socket
	doClose();
}

void ServerInstance::Session::doRead()
{
	// Check if socket is open
	if (!socket_.is_open())
	{
		return;
	}

	resetTimer();
	http::async_read(
	    socket_,
	    buffer_,
	    req_,
	    asio::bind_executor(strand_, [self = shared_from_this()](beast::error_code ec, std::size_t bytes_transferred) {
		    self->onRead(ec, bytes_transferred);
	    }));
}

void ServerInstance::Session::onRead(beast::error_code ec, std::size_t bytes_transferred)
{
	boost::ignore_unused(bytes_transferred);

	// Check if socket is still open
	if (!socket_.is_open())
	{
		return;
	}

	if (ec == http::error::end_of_stream)
	{
		return doClose();
	}

	if (ec)
	{
		logDebug("Read failed: " + ec.message());
		return;
	}

	handleRequest();
}

void ServerInstance::Session::handleRequest()
{
	// Check if socket is still open
	if (!socket_.is_open())
	{
		return;
	}

	Request request;
	request.setMethod(toHttpMethod(req_.method()));
	request.setTarget(std::string(req_.target()));

	for (const auto& field : req_)
	{
		request.addHeader(field.name_string(), field.value());
	}
	request.setBody(req_.body());

	Response response;
	handler_(request, response);

	http::response<http::string_body> res{static_cast<http::status>(response.statusCode()), req_.version()};
	res.set(http::field::server, BOOST_BEAST_VERSION_STRING);
	for (const auto& header : response.headers())
	{
		res.set(header.first, header.second);
	}
	res.body() = response.body();

	res.keep_alive(req_.keep_alive());
	if (!res.has_content_length() && !response.body().empty())
	{
		res.content_length(response.body().size());
	}
	doWrite(std::move(res));
}

void ServerInstance::Session::doWrite(http::response<http::string_body>&& res)
{
	// Check if socket is still open
	if (!socket_.is_open())
	{
		return;
	}

	resetTimer();
	auto sp = std::make_shared<http::response<http::string_body>>(std::move(res));
	http::async_write(
	    socket_,
	    *sp,
	    asio::bind_executor(strand_,
	                        [self = shared_from_this(), sp](beast::error_code ec, std::size_t bytes_transferred) {
		                        self->onWrite(sp, ec, bytes_transferred);
	                        }));
}

void ServerInstance::Session::onWrite(std::shared_ptr<http::response<http::string_body>> res,
                                      beast::error_code ec,
                                      std::size_t bytes_transferred)
{
	boost::ignore_unused(res);
	boost::ignore_unused(bytes_transferred);

	// Check if socket is still open
	if (!socket_.is_open())
	{
		return;
	}

	if (ec)
	{
		logDebug("Write failed: " + ec.message());
		return;
	}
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
	socket_.shutdown(tcp::socket::shutdown_send, ec);
	socket_.close(ec);
	timer_.cancel();
}

// --- Server forwarding ---

Server::Server(boost::asio::any_io_executor executor, ServerParams params)
    : instance_(std::make_shared<ServerInstance>(std::move(executor), std::move(params)))
{
}

Server::~Server()
{
	// The instance_->stop() is called in ServerInstance destructor
	// which is called by ~unique_ptr
}

void Server::start()
{
	instance_->start();
}

void Server::stop()
{
	instance_->stop();
}

unsigned short Server::port() const
{
	return instance_->port();
}

}  // namespace vibe
