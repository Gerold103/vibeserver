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
	http::request<http::string_body> req;  // Store the request object in the connection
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
	resolver_.async_resolve(
	    host_, port_, [this, request, callback](const beast::error_code& ec, tcp::resolver::results_type results) {
		    if (ec)
		    {
			    logging::Logger::debug("Resolve failed: " + ec.message());
			    callback({}, ec);
			    return;
		    }
		    onResolve(request, callback, results);
	    });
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
	auto connection = std::make_shared<Connection>(executor_);
	connection->stream.expires_after(connectTimeout_);

	beast::get_lowest_layer(connection->stream)
	    .async_connect(results,
	                   [this, connection, request, callback](const beast::error_code& ec, tcp::endpoint endpoint) {
		                   boost::ignore_unused(endpoint);
		                   if (ec)
		                   {
			                   logging::Logger::debug("Connect failed: " + ec.message());
			                   callback({}, ec);
			                   return;
		                   }
		                   onConnect(connection, request, callback);
	                   });
}

void ClientInstance::onConnect(std::shared_ptr<Connection> connection, const Request& request, RequestCallback callback)
{
	beast::get_lowest_layer(connection->stream).expires_after(activityTimeout_);

	// Initialize request in the connection object so it stays alive during async operations
	connection->req = http::request<http::string_body>{toBeastVerb(request.method()), request.target(), 11};
	connection->req.set(http::field::host, host_);
	connection->req.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);

	for (const auto& header : request.headers())
	{
		connection->req.set(header.first, header.second);
	}

	if (!request.body().empty())
	{
		connection->req.body() = request.body();
		connection->req.prepare_payload();
	}

	http::async_write(connection->stream,
	                  connection->req,
	                  [this, connection, callback](beast::error_code ec, std::size_t bytes_transferred) {
		                  boost::ignore_unused(bytes_transferred);
		                  if (ec)
		                  {
			                  logging::Logger::debug("Write failed: " + ec.message());
			                  callback({}, ec);
			                  return;
		                  }
		                  onWrite(connection, callback);
	                  });
}

void ClientInstance::onWrite(std::shared_ptr<Connection> connection, RequestCallback callback)
{
	beast::get_lowest_layer(connection->stream).expires_after(activityTimeout_);

	http::async_read(connection->stream,
	                 connection->buffer,
	                 connection->parser,
	                 [connection, callback](beast::error_code ec, std::size_t bytes_transferred) {
		                 boost::ignore_unused(bytes_transferred);
		                 if (ec)
		                 {
			                 logging::Logger::debug("Read failed: " + ec.message());
			                 callback({}, ec);
			                 return;
		                 }

		                 auto& beastResponse = connection->parser.get();
		                 Response response(static_cast<StatusCode>(beastResponse.result_int()));

		                 for (const auto& field : beastResponse)
		                 {
			                 response.addHeader(field.name_string(), field.value());
		                 }
		                 response.setBody(beastResponse.body());

		                 callback(response, ec);
	                 });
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
