#include <iostream>
#include <string>
#include <boost/asio/io_context.hpp>
#include <vibeserver/vibeserver.hpp>

void print_usage(const char* program_name)
{
	std::cerr << "Usage: " << program_name << " [host] [port]\n"
	          << "Default: host=localhost port=8080\n";
}

int main(int argc, char* argv[])
{
	// Set up logging
	vibe::logging::Logger::setLogLevel(vibe::logging::LogLevel::Debug);

	// Default connection parameters
	std::string host = "localhost";
	std::string port = "8080";

	// Parse command line arguments
	if (argc > 1)
	{
		host = argv[1];
	}
	if (argc > 2)
	{
		port = argv[2];
	}
	if (argc > 3)
	{
		print_usage(argv[0]);
		return 1;
	}

	std::cout << "Connecting to " << host << ":" << port << std::endl;

	try
	{
		// Create an io_context and executor
		boost::asio::io_context ioc;
		auto executor = ioc.get_executor();

		// Create a client
		vibe::Client client(executor, host, port);

		// Define request timeout for all requests
		std::chrono::milliseconds requestTimeout = std::chrono::seconds(10);

		// Create a GET request
		vibe::Request request(vibe::HttpMethod::GET, "/");
		request.addHeader("User-Agent", "VibeServer Client Example");

		// Send the request asynchronously with timeout
		client.sendRequest(
		    request,
		    [](const vibe::Response& res, const std::error_code& ec) {
			    if (ec)
			    {
				    std::cerr << "Error: " << ec.message() << std::endl;
				    return;
			    }

			    std::cout << "Response status: " << static_cast<int>(res.statusCode()) << " "
			              << vibe::reasonPhrase(res.statusCode()) << std::endl;

			    std::cout << "Headers:" << std::endl;
			    for (const auto& header : res.headers())
			    {
				    std::cout << "  " << header.first << ": " << header.second << std::endl;
			    }

			    std::cout << "Body: " << res.body() << std::endl;
		    },
		    requestTimeout);

		// Create a POST request
		vibe::Request postRequest(vibe::HttpMethod::POST, "/echo");
		postRequest.addHeader("User-Agent", "VibeServer Client Example");
		postRequest.addHeader("Content-Type", "text/plain");
		postRequest.setBody("Hello, VibeServer!");

		// Send the POST request asynchronously with timeout
		client.sendRequest(
		    postRequest,
		    [&ioc](const vibe::Response& res, const std::error_code& ec) {
			    if (ec)
			    {
				    std::cerr << "Error: " << ec.message() << std::endl;
				    return;
			    }

			    std::cout << "\nPOST Response status: " << static_cast<int>(res.statusCode()) << " "
			              << vibe::reasonPhrase(res.statusCode()) << std::endl;

			    std::cout << "Body: " << res.body() << std::endl;

			    // Stop the io_context after the last request completes
			    ioc.stop();  // More elegant way to stop the io_context
		    },
		    requestTimeout);

		// Run the io_context to perform async operations
		ioc.run();
	}
	catch (const std::exception& e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
