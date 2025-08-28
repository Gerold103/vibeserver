#include <iostream>
#include <thread>
#include <boost/asio/io_context.hpp>

#include "vibeserver/vibeserver.hpp"

int main()
{
	// Set up logging
	vibe::setLogLevel(vibe::LogLevel::Debug);

	try
	{
		// Create an io_context and executor
		boost::asio::io_context ioc;
		auto executor = ioc.get_executor();

		// Configure server parameters
		vibe::ServerParams params;
		params.host = "0.0.0.0";
		params.port = 0;  // OS will assign an available port
		params.activityTimeout = std::chrono::seconds(30);
		params.requestHandler = [](const vibe::Request& req, vibe::Response& res) {
			// Print request info
			std::cout << "Request: " << vibe::methodToString(req.method()) << " " << req.target() << std::endl;

			if (req.target() == "/")
			{
				// Simple response for root path
				res.setStatusCode(vibe::StatusCode::OK);
				res.addHeader("Content-Type", "text/plain");
				res.setBody("Welcome to vibeserver!");
			}
			else if (req.target() == "/echo" && req.method() == vibe::HttpMethod::POST)
			{
				// Echo back the request body
				res.setStatusCode(vibe::StatusCode::OK);
				res.addHeader("Content-Type", "text/plain");
				res.setBody(req.body());
			}
			else
			{
				// Not found
				res.setStatusCode(vibe::StatusCode::NotFound);
				res.addHeader("Content-Type", "text/plain");
				res.setBody("404 Not Found");
			}
		};

		// Create a server with the configured parameters
		vibe::Server server(executor, std::move(params));

		// Start the server
		server.start();

		// Print the actual assigned port
		std::cout << "Server started with assigned port: " << server.port() << std::endl;

		// Create a thread pool to run the io_context
		std::vector<std::thread> threads;
		const int numThreads = 4;
		threads.reserve(numThreads);

		for (int i = 0; i < numThreads; ++i)
		{
			threads.emplace_back([&ioc]() { ioc.run(); });
		}

		// Wait for all threads to complete
		for (auto& thread : threads)
		{
			thread.join();
		}
	}
	catch (const std::exception& e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}
