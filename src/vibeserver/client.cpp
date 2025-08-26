// ...existing includes...
#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <vibeserver/client.hpp>
#include <vibeserver/logging.hpp>

#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <vibeserver/client.hpp>
#include <vibeserver/logging.hpp>
#include <vibeserver/request_beast.hpp>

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

	ClientInstance(boost::asio::any_io_executor executor, const std::string& host, const std::string& port);
	void sendRequest(const Request& request, RequestCallback callback);
	void setConnectTimeout(std::chrono::milliseconds timeout);
	void setActivityTimeout(std::chrono::milliseconds timeout);

 private:
	struct Connection;
	void onResolve(const Request& request, RequestCallback callback, tcp::resolver::results_type results);
	void onConnect(std::shared_ptr<Connection> connection, const Request& request, RequestCallback callback);
	void onWrite(std::shared_ptr<Connection> connection, RequestCallback callback);

	boost::asio::any_io_executor executor_;
	tcp::resolver resolver_;
	std::string host_;
	std::string port_;
	std::chrono::milliseconds connectTimeout_;
	std::chrono::milliseconds activityTimeout_;
};

struct ClientInstance::Connection : public std::enable_shared_from_this<ClientInstance::Connection>
{
	explicit Connection(const asio::any_io_executor& executor);
	beast::tcp_stream stream;
	beast::flat_buffer buffer;
	http::response_parser<http::string_body> parser;
	http::request<http::string_body> req; // Store the request object in the connection
};

// --- ClientInstance Implementation ---

ClientInstance::ClientInstance(boost::asio::any_io_executor executor, const std::string& host, const std::string& port)
    : executor_(std::move(executor)),
      resolver_(executor_),
      host_(host),
      port_(port),
      connectTimeout_(std::chrono::seconds(30)),
      activityTimeout_(std::chrono::seconds(60))
{
}

void ClientInstance::sendRequest(const Request& request, RequestCallback callback)
{
	std::cout << "DEBUG: Client: sendRequest called for " << static_cast<int>(request.method()) << " "
	          << request.target() << std::endl;

	resolver_.async_resolve(
	    host_, port_, [this, request, callback](const beast::error_code& ec, tcp::resolver::results_type results) {
		    std::cout << "DEBUG: Client: resolve callback triggered" << std::endl;
		    if (ec)
		    {
			    std::cout << "DEBUG: Client: Resolve failed: " << ec.message() << std::endl;
			    logging::Logger::debug("Resolve failed: " + ec.message());
			    callback({}, ec);
			    return;
		    }
		    std::cout << "DEBUG: Client: Resolve successful, calling onResolve" << std::endl;
		    onResolve(request, callback, results);
	    });
	std::cout << "DEBUG: Client: async_resolve initiated" << std::endl;
}

void ClientInstance::setConnectTimeout(std::chrono::milliseconds timeout)
{
	connectTimeout_ = timeout;
}

void ClientInstance::setActivityTimeout(std::chrono::milliseconds timeout)
{
	activityTimeout_ = timeout;
}

void ClientInstance::onResolve(const Request& request, RequestCallback callback, tcp::resolver::results_type results)
{
	std::cout << "DEBUG: Client: onResolve called" << std::endl;
	auto connection = std::make_shared<Connection>(executor_);
	std::cout << "DEBUG: Client: Connection created" << std::endl;

	connection->stream.expires_after(connectTimeout_);
	std::cout << "DEBUG: Client: Connection timeout set" << std::endl;

	std::cout << "DEBUG: Client: Initiating async_connect" << std::endl;
	beast::get_lowest_layer(connection->stream)
	    .async_connect(results,
	                   [this, connection, request, callback](const beast::error_code& ec, tcp::endpoint endpoint) {
		                   std::cout << "DEBUG: Client: Connect callback triggered" << std::endl;
		                   if (ec)
		                   {
			                   std::cout << "DEBUG: Client: Connect failed: " << ec.message() << std::endl;
			                   logging::Logger::debug("Connect failed: " + ec.message());
			                   callback({}, ec);
			                   return;
		                   }
		                   std::cout << "DEBUG: Client: Connected to " << endpoint.address().to_string() << ":"
		                             << endpoint.port() << std::endl;
		                   onConnect(connection, request, callback);
	                   });
	std::cout << "DEBUG: Client: async_connect initiated" << std::endl;
}

void ClientInstance::onConnect(std::shared_ptr<Connection> connection, const Request& request, RequestCallback callback)
{
	std::cout << "DEBUG: Client: onConnect called" << std::endl;
	beast::get_lowest_layer(connection->stream).expires_after(activityTimeout_);
	std::cout << "DEBUG: Client: Activity timeout set" << std::endl;

	// Initialize request in the connection object so it stays alive during async operations
	connection->req = http::request<http::string_body>{toBeastVerb(request.method()), request.target(), 11};
	std::cout << "DEBUG: Client: HTTP request object created" << std::endl;

	connection->req.set(http::field::host, host_);
	connection->req.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);
	std::cout << "DEBUG: Client: Basic headers set" << std::endl;

	for (const auto& header : request.headers())
	{
		connection->req.set(header.first, header.second);
	}
	std::cout << "DEBUG: Client: Custom headers set" << std::endl;

	if (!request.body().empty())
	{
		connection->req.body() = request.body();
		connection->req.prepare_payload();
		std::cout << "DEBUG: Client: Request body set: " << request.body() << std::endl;
	}

	std::cout << "DEBUG: Client: Initiating async_write" << std::endl;
	http::async_write(
	    connection->stream, connection->req, [this, connection, callback](beast::error_code ec, std::size_t bytes_transferred) {
		    std::cout << "DEBUG: Client: Write callback triggered" << std::endl;
		    boost::ignore_unused(bytes_transferred);
		    if (ec)
		    {
			    std::cout << "DEBUG: Client: Write failed: " << ec.message() << std::endl;
			    logging::Logger::debug("Write failed: " + ec.message());
			    callback({}, ec);
			    return;
		    }
		    std::cout << "DEBUG: Client: Write successful, calling onWrite" << std::endl;
		    onWrite(connection, callback);
	    });
}

void ClientInstance::onWrite(std::shared_ptr<Connection> connection, RequestCallback callback)
{
	std::cout << "DEBUG: Client: onWrite called" << std::endl;
	beast::get_lowest_layer(connection->stream).expires_after(activityTimeout_);
	std::cout << "DEBUG: Client: Activity timeout set for read" << std::endl;

	std::cout << "DEBUG: Client: Initiating async_read for response" << std::endl;
	http::async_read(connection->stream,
	                 connection->buffer,
	                 connection->parser,
	                 [connection, callback](beast::error_code ec, std::size_t bytes_transferred) {
		                 std::cout << "DEBUG: Client: Read callback triggered" << std::endl;
		                 boost::ignore_unused(bytes_transferred);
		                 if (ec)
		                 {
			                 std::cout << "DEBUG: Client: Read failed: " << ec.message() << std::endl;
			                 logging::Logger::debug("Read failed: " + ec.message());
			                 callback({}, ec);
			                 return;
		                 }

		                 std::cout << "DEBUG: Client: Response read successful" << std::endl;
		                 auto& beastResponse = connection->parser.get();
		                 Response response(static_cast<StatusCode>(beastResponse.result_int()));
		                 std::cout << "DEBUG: Client: Response status: " << static_cast<int>(response.statusCode())
		                           << std::endl;

		                 for (const auto& field : beastResponse)
		                 {
			                 response.addHeader(field.name_string(), field.value());
		                 }
		                 response.setBody(beastResponse.body());
		                 std::cout << "DEBUG: Client: Response fully constructed, body: " << response.body()
		                           << std::endl;

		                 std::cout << "DEBUG: Client: Calling user callback" << std::endl;
		                 callback(response, ec);
		                 std::cout << "DEBUG: Client: User callback completed" << std::endl;
	                 });
	std::cout << "DEBUG: Client: async_read initiated" << std::endl;
}

ClientInstance::Connection::Connection(const asio::any_io_executor& executor) : stream(executor)
{
}

// --- Client forwarding ---

Client::Client(boost::asio::any_io_executor executor, const std::string& host, const std::string& port)
    : instance_(std::make_unique<ClientInstance>(std::move(executor), host, port))
{
}

Client::~Client() = default;

void Client::sendRequest(const Request& request, RequestCallback callback)
{
	instance_->sendRequest(request, std::move(callback));
}
void Client::setConnectTimeout(std::chrono::milliseconds timeout)
{
	instance_->setConnectTimeout(timeout);
}
void Client::setActivityTimeout(std::chrono::milliseconds timeout)
{
	instance_->setActivityTimeout(timeout);
}

}  // namespace vibe
