#include "vibeserver/client.hpp"

#include "vibeserver/logging.hpp"
#include "vibeserver/request_beast.hpp"

#include <assert.h>
#include <boost/asio/bind_executor.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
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

class ClientInstance
{
 public:
	using RequestCallback = Client::RequestCallback;

	ClientInstance(boost::asio::any_io_executor executor, std::string_view host, std::string_view port);
	void sendRequest(const Request& request, RequestCallback callback, std::chrono::milliseconds timeout);

 private:
	struct Connection;

	boost::asio::any_io_executor executor_;
	std::string host_;
	std::string port_;
};

struct ClientInstance::Connection : public std::enable_shared_from_this<ClientInstance::Connection>
{
	explicit Connection(const asio::any_io_executor& executor,
	                    std::string_view host,
	                    std::string_view port,
	                    std::chrono::milliseconds timeout,
	                    RequestCallback callback,
	                    const Request& request);

	void start();
	void onResolve(beast::error_code ec, tcp::resolver::results_type results);
	void onConnect(beast::error_code ec, tcp::endpoint endpoint);
	void onWrite(beast::error_code ec, std::size_t bytes_transferred);
	void onRead(beast::error_code ec, std::size_t bytes_transferred);
	void onTimeout();

	void doCancel();

	// The strand ensures that handlers will not execute concurrently
	asio::strand<asio::any_io_executor> strand_;
	tcp::resolver resolver_;
	tcp::socket socket_;
	beast::flat_buffer buffer_;
	http::response_parser<http::string_body> parser_;
	http::request<http::string_body> request_;
	RequestCallback callback_;
	asio::steady_timer timer_;
	std::string host_;
	std::string port_;
	bool cancelled_;
};

// --- ClientInstance Implementation ---

ClientInstance::ClientInstance(boost::asio::any_io_executor executor, std::string_view host, std::string_view port)
    : executor_(std::move(executor)), host_(host), port_(port)
{
}

void ClientInstance::sendRequest(const Request& request, RequestCallback callback, std::chrono::milliseconds timeout)
{
	// Create a shared_ptr to a connection that will manage the entire request lifecycle
	auto connection = std::make_shared<Connection>(executor_, host_, port_, timeout, std::move(callback), request);

	// Start the async operations
	connection->start();
}

// --- Connection Implementation ---

ClientInstance::Connection::Connection(const asio::any_io_executor& executor,
                                       std::string_view host,
                                       std::string_view port,
                                       std::chrono::milliseconds timeout,
                                       RequestCallback callback,
                                       const Request& request)
    : strand_(asio::make_strand(executor)),
      resolver_(strand_),
      socket_(strand_),
      request_(http::request<http::string_body>{toBeastVerb(request.method()), request.target(), 11}),
      callback_(std::move(callback)),
      timer_(strand_),
      host_(host),
      port_(port),
      cancelled_(false)
{
	// Set HTTP headers
	request_.set(http::field::host, host_);
	request_.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);

	for (const auto& header : request.headers())
	{
		request_.set(header.first, header.second);
	}

	if (!request.body().empty())
	{
		request_.body() = request.body();
		request_.prepare_payload();
	}

	// Set up the timer expiry but don't start async wait yet (will be done in start())
	timer_.expires_after(timeout);
}

void ClientInstance::Connection::start()
{
	// Execute everything within the strand to ensure proper sequencing
	asio::dispatch(strand_, [self = shared_from_this()]() {
		// The connection cannot be cancelled at this point, since it's called right after construction
		assert(!self->cancelled_ && "Connection should not be cancelled when start() is called");

		// Start the timer
		self->timer_.async_wait([self](const beast::error_code& ec) {
			// If there's any error (like timer was cancelled), the request has likely
			// completed already and there's no need to handle the timeout
			if (!ec)
			{
				self->onTimeout();
			}
		});

		// Start the async resolve through the strand
		self->resolver_.async_resolve(
		    self->host_, self->port_, [self](const beast::error_code& ec, tcp::resolver::results_type results) {
			    self->onResolve(ec, results);
		    });
	});
}

void ClientInstance::Connection::onResolve(beast::error_code ec, tcp::resolver::results_type results)
{
	if (cancelled_)
	{
		return;
	}

	if (ec)
	{
		logDebug("Resolve failed: " + ec.message());
		callback_({}, ec);
		return;
	}

	// Connect through the strand
	asio::async_connect(
	    socket_, results, [self = shared_from_this()](const beast::error_code& ec, tcp::endpoint endpoint) {
		    self->onConnect(ec, endpoint);
	    });
}

void ClientInstance::Connection::onConnect(beast::error_code ec, tcp::endpoint endpoint)
{
	boost::ignore_unused(endpoint);

	if (cancelled_)
	{
		return;
	}

	if (ec)
	{
		logDebug("Connect failed: " + ec.message());
		callback_({}, ec);
		return;
	}

	// Write the HTTP request to the socket
	http::async_write(
	    socket_, request_, [self = shared_from_this()](beast::error_code ec, std::size_t bytes_transferred) {
		    self->onWrite(ec, bytes_transferred);
	    });
}

void ClientInstance::Connection::onWrite(beast::error_code ec, std::size_t bytes_transferred)
{
	boost::ignore_unused(bytes_transferred);

	if (cancelled_)
	{
		return;
	}

	if (ec)
	{
		logDebug("Write failed: " + ec.message());
		callback_({}, ec);
		return;
	}

	// Read the HTTP response
	http::async_read(
	    socket_, buffer_, parser_, [self = shared_from_this()](beast::error_code ec, std::size_t bytes_transferred) {
		    self->onRead(ec, bytes_transferred);
	    });
}

void ClientInstance::Connection::onRead(beast::error_code ec, std::size_t bytes_transferred)
{
	boost::ignore_unused(bytes_transferred);

	if (cancelled_)
	{
		return;
	}

	// Cancel the timer as we're done with the request
	timer_.cancel();

	if (ec)
	{
		logDebug("Read failed: " + ec.message());
		callback_({}, ec);
		return;
	}

	// Build the response and invoke the callback
	auto& beastResponse = parser_.get();
	Response response(static_cast<StatusCode>(beastResponse.result_int()));

	for (const auto& field : beastResponse)
	{
		response.addHeader(field.name_string(), field.value());
	}
	response.setBody(beastResponse.body());

	callback_(response, ec);
}

void ClientInstance::Connection::onTimeout()
{
	if (cancelled_)
	{
		return;
	}

	logDebug("Connection timeout");
	doCancel();

	// Create an operation_aborted error to return to the callback
	beast::error_code ec = asio::error::operation_aborted;
	callback_({}, ec);
}

void ClientInstance::Connection::doCancel()
{
	if (cancelled_)
	{
		return;
	}

	cancelled_ = true;

	beast::error_code ec;

	// Cancel any ongoing resolver operation
	resolver_.cancel();

	// Close the socket if it's open
	if (socket_.is_open())
	{
		socket_.close(ec);
	}

	// Cancel the timer
	timer_.cancel();
}

// --- Client forwarding ---

Client::Client(boost::asio::any_io_executor executor, std::string_view host, std::string_view port)
    : instance_(std::make_unique<ClientInstance>(std::move(executor), host, port))
{
}

Client::~Client() = default;

void Client::sendRequest(const Request& request, RequestCallback callback, std::chrono::milliseconds timeout)
{
	instance_->sendRequest(request, std::move(callback), timeout);
}

}  // namespace vibe
