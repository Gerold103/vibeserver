#include "vibeserver/client.hpp"
#include "vibeserver/server.hpp"

#include <gtest/gtest.h>
#include <atomic>
#include <thread>
#include <boost/asio/io_context.hpp>

namespace
{

using namespace vibe;

// Basic server creation and start/stop test
TEST(ServerTest, CreateAndDestroy)
{
	// Create I/O context
	boost::asio::io_context ioc;

	// Set up server params
	ServerParams params;
	params.host = "127.0.0.1";
	params.port = 0;  // random port

	// Create server with params
	Server server(ioc.get_executor(), std::move(params));

	// Start server
	server.start();

	// Run I/O context in a separate thread
	std::thread runner([&ioc]() { ioc.run(); });

	// Stop the server
	server.stop();

	// Stop the I/O context
	ioc.stop();

	// Wait for the runner thread to complete
	if (runner.joinable())
	{
		runner.join();
	}

	SUCCEED();
}

// Test setting timeouts
TEST(ServerTest, SetTimeouts)
{
	// Create I/O context
	boost::asio::io_context ioc;

	// Set up server params
	ServerParams params;
	params.host = "127.0.0.1";
	params.port = 0;  // random port
	params.activityTimeout = std::chrono::milliseconds(500);

	// Create server with params
	Server server(ioc.get_executor(), std::move(params));
	SUCCEED();
}

// Test server and client communication
TEST(ServerTest, ServerClientCommunication)
{

	// Create a separate IO context for this test
	boost::asio::io_context ioc;

	// Create a server instance with port 0 for auto-selection
	try
	{

		// Set up server params
		ServerParams params;
		params.host = "127.0.0.1";
		params.port = 0;  // random port

		// Set up a simple echo handler
		std::string receivedBody;
		HttpMethod receivedMethod = HttpMethod::GET;
		std::string receivedTarget;

		params.requestHandler = [&](const Request& req, Response& res) {
			receivedMethod = req.method();
			receivedTarget = req.target();
			receivedBody = req.body();

			res.setStatusCode(StatusCode::OK);
			res.setBody("Echo: " + std::string(req.body()));
		};

		// Create server with params
		Server server(ioc.get_executor(), std::move(params));

		// Start the server
		server.start();

		// Make sure there's work for the IO context to prevent it from exiting immediately

		auto work = boost::asio::make_work_guard(ioc);

		// Run I/O context in a separate thread to avoid blocking

		std::thread runner([&ioc]() {
			try
			{

				ioc.run();
			}
			catch (const std::exception& e)
			{
			}
			catch (...)
			{
			}
		});

		// Allow some time for the thread to start properly
		std::this_thread::sleep_for(std::chrono::milliseconds(100));

		// Get the actual port that was assigned
		uint16_t serverPort = server.port();

		ASSERT_GT(serverPort, 0) << "Server port should be greater than 0";

		// Create a client that connects to our server

		Client client(ioc.get_executor(), "127.0.0.1", std::to_string(serverPort));

		// Create a request to send

		Request request(HttpMethod::POST, "/test/endpoint");
		request.setBody("Hello, Server!");

		// Flag to track if callback was called
		std::atomic<bool> callbackCalled = false;

		// Create a more explicit callback that only captures what it needs
		// and avoids potential dangling references
		auto callback = [callback_ptr = &callbackCalled](const Response& response, std::error_code ec) {
			if (ec)
			{
			}
			else
			{
			}

			ASSERT_FALSE(ec) << "Request should succeed without error: " << ec.message();
			EXPECT_EQ(StatusCode::OK, response.statusCode());
			EXPECT_EQ("Echo: Hello, Server!", response.body());
			*callback_ptr = true;
		};

		// Send the request with our callback and a specific timeout
		std::chrono::milliseconds requestTimeout = std::chrono::seconds(5);

		try
		{
			client.sendRequest(request, callback, requestTimeout);
		}
		catch (const std::exception& e)
		{

			FAIL() << "Exception in client.sendRequest: " << e.what();
		}

		// Wait for the callback to be called (with timeout)

		auto start = std::chrono::steady_clock::now();
		while (!callbackCalled && std::chrono::steady_clock::now() - start < std::chrono::seconds(2))
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}

		// Verify the request was processed
		EXPECT_TRUE(callbackCalled) << "Response callback was not called";

		EXPECT_EQ(HttpMethod::POST, receivedMethod);
		EXPECT_EQ("/test/endpoint", receivedTarget);
		EXPECT_EQ("Hello, Server!", receivedBody);

		// Clean up

		server.stop();

		ioc.stop();

		if (runner.joinable())
		{
			runner.join();
		}
	}
	catch (const std::exception& e)
	{

		FAIL() << "Exception: " << e.what();
	}
	catch (...)
	{

		FAIL() << "Unknown exception";
	}
}

// Test server with a custom status code response
TEST(ServerTest, ServerCustomResponse)
{
	// Create I/O context
	boost::asio::io_context ioc;

	// Set up server params
	ServerParams params;
	params.host = "127.0.0.1";
	params.port = 0;  // random port

	// Set up a handler that returns different status codes based on path
	params.requestHandler = [](const Request& req, Response& res) {
		if (req.target() == "/success")
		{
			res.setStatusCode(StatusCode::OK);
			res.setBody("Success");
		}
		else if (req.target() == "/notfound")
		{
			res.setStatusCode(StatusCode::NotFound);
			res.setBody("Resource not found");
		}
		else if (req.target() == "/error")
		{
			res.setStatusCode(StatusCode::InternalServerError);
			res.setBody("Server error");
		}
		else
		{
			res.setStatusCode(StatusCode::BadRequest);
			res.setBody("Bad request");
		}
	};

	// Create server with params
	Server server(ioc.get_executor(), std::move(params));

	// Start the server
	server.start();

	// Run I/O context in a separate thread to avoid blocking
	std::thread runner([&ioc]() { ioc.run(); });

	// Get the actual port that was assigned
	uint16_t serverPort = server.port();

	// Create a client
	Client client(ioc.get_executor(), "127.0.0.1", std::to_string(serverPort));

	// Use a standard timeout for all requests
	std::chrono::milliseconds requestTimeout = std::chrono::seconds(1);

	// Test different paths and expected responses
	std::vector<std::pair<std::string, StatusCode>> testCases = {{"/success", StatusCode::OK},
	                                                             {"/notfound", StatusCode::NotFound},
	                                                             {"/error", StatusCode::InternalServerError},
	                                                             {"/unknown", StatusCode::BadRequest}};

	for (const auto& testCase : testCases)
	{
		const auto& path = testCase.first;
		const auto expectedStatus = testCase.second;

		// Create a request for this path
		Request request(HttpMethod::GET, path);

		// Flag to track if callback was called
		std::atomic<bool> callbackCalled = false;

		// Send the request with timeout
		client.sendRequest(
		    request,
		    [&callbackCalled, expectedStatus, path](const Response& response, std::error_code ec) {
			    ASSERT_FALSE(ec) << "Request to " << path << " failed: " << ec.message();
			    EXPECT_EQ(expectedStatus, response.statusCode()) << "For path: " << path;
			    callbackCalled = true;
		    },
		    requestTimeout);

		// Wait for the callback to be called (with timeout)
		auto start = std::chrono::steady_clock::now();
		while (!callbackCalled && std::chrono::steady_clock::now() - start < std::chrono::seconds(2))
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}

		// Verify callback was called
		EXPECT_TRUE(callbackCalled) << "Response callback was not called for path: " << path;
	}

	// Clean up
	server.stop();
	ioc.stop();

	if (runner.joinable())
	{
		runner.join();
	}
}

}  // namespace
