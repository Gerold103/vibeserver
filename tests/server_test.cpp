#include <gtest/gtest.h>
#include <atomic>
#include <thread>
#include <boost/asio/io_context.hpp>
#include <vibeserver/client.hpp>
#include <vibeserver/server.hpp>

namespace
{

using namespace vibe;

// Basic server creation and start/stop test
TEST(ServerTest, CreateAndDestroy)
{
	// Create I/O context
	boost::asio::io_context ioc;

	// Set up server on localhost with a random port
	Server server(ioc.get_executor(), "127.0.0.1", 0);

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

	// Set up server on localhost with a random port
	Server server(ioc.get_executor(), "127.0.0.1", 0);

	server.setActivityTimeout(std::chrono::milliseconds(500));
	SUCCEED();
}

// Test server and client communication
TEST(ServerTest, ServerClientCommunication)
{
	std::cout << "DEBUG: Starting ServerClientCommunication test" << std::endl;

	// Create a separate IO context for this test
	boost::asio::io_context ioc;
	std::cout << "DEBUG: IO context created" << std::endl;

	// Create a server instance with port 0 for auto-selection
	try
	{
		std::cout << "DEBUG: Creating server" << std::endl;
		Server server(ioc.get_executor(), "127.0.0.1", 0);
		std::cout << "DEBUG: Server created" << std::endl;

		// Set up a simple echo handler
		std::string receivedBody;
		HttpMethod receivedMethod = HttpMethod::GET;
		std::string receivedTarget;

		std::cout << "DEBUG: Setting request handler" << std::endl;
		server.setRequestHandler([&](const Request& req, Response& res) {
			std::cout << "DEBUG: Handler called with method " << static_cast<int>(req.method()) << " and target "
			          << req.target() << std::endl;
			receivedMethod = req.method();
			receivedTarget = req.target();
			receivedBody = req.body();

			res.setStatusCode(StatusCode::OK);
			res.setBody("Echo: " + req.body());
			std::cout << "DEBUG: Handler completed" << std::endl;
		});

		// Start the server
		std::cout << "DEBUG: Starting server" << std::endl;
		server.start();
		std::cout << "DEBUG: Server started" << std::endl;

		// Make sure there's work for the IO context to prevent it from exiting immediately
		std::cout << "DEBUG: Creating work guard for IO context" << std::endl;
		auto work = boost::asio::make_work_guard(ioc);
		std::cout << "DEBUG: Work guard created" << std::endl;

		// Run I/O context in a separate thread to avoid blocking
		std::cout << "DEBUG: Creating IO context thread" << std::endl;
		std::thread runner([&ioc]() {
			std::cout << "DEBUG: IO context thread started" << std::endl;
			try
			{
				std::cout << "DEBUG: Before ioc.run()" << std::endl;
				ioc.run();
				std::cout << "DEBUG: IO context run completed normally" << std::endl;
			}
			catch (const std::exception& e)
			{
				std::cout << "DEBUG: Exception in IO context thread: " << e.what() << std::endl;
			}
			catch (...)
			{
				std::cout << "DEBUG: Unknown exception in IO context thread" << std::endl;
			}
			std::cout << "DEBUG: IO context thread finishing" << std::endl;
		});

		// Allow some time for the thread to start properly
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		std::cout << "DEBUG: IO context thread should be running now" << std::endl;

		// Get the actual port that was assigned
		uint16_t serverPort = server.port();
		std::cout << "DEBUG: Server port is " << serverPort << std::endl;
		ASSERT_GT(serverPort, 0) << "Server port should be greater than 0";

		// Create a client that connects to our server
		std::cout << "DEBUG: Creating client" << std::endl;
		Client client(ioc.get_executor(), "127.0.0.1", std::to_string(serverPort));
		std::cout << "DEBUG: Client created" << std::endl;

		// Create a request to send
		std::cout << "DEBUG: Creating request" << std::endl;
		Request request(HttpMethod::POST, "/test/endpoint");
		request.setBody("Hello, Server!");
		std::cout << "DEBUG: Request created" << std::endl;

		// Flag to track if callback was called
		std::atomic<bool> callbackCalled = false;

		// Create a more explicit callback that only captures what it needs
		// and avoids potential dangling references
		auto callback = [callback_ptr = &callbackCalled](const Response& response, std::error_code ec) {
			std::cout << "DEBUG: Response callback started" << std::endl;
			if (ec)
			{
				std::cout << "DEBUG: Error in callback: " << ec.message() << std::endl;
			}
			else
			{
				std::cout << "DEBUG: Response status: " << static_cast<int>(response.statusCode()) << std::endl;
				std::cout << "DEBUG: Response body: " << response.body() << std::endl;
			}

			ASSERT_FALSE(ec) << "Request should succeed without error: " << ec.message();
			EXPECT_EQ(StatusCode::OK, response.statusCode());
			EXPECT_EQ("Echo: Hello, Server!", response.body());
			*callback_ptr = true;
			std::cout << "DEBUG: Response callback completed" << std::endl;
		};

		// Send the request with our callback
		std::cout << "DEBUG: About to call client.sendRequest" << std::endl;
		try
		{
			client.sendRequest(request, callback);
			std::cout << "DEBUG: client.sendRequest returned" << std::endl;
		}
		catch (const std::exception& e)
		{
			std::cout << "DEBUG: Exception in client.sendRequest: " << e.what() << std::endl;
			FAIL() << "Exception in client.sendRequest: " << e.what();
		}
		std::cout << "DEBUG: Request sent" << std::endl;

		// Wait for the callback to be called (with timeout)
		std::cout << "DEBUG: Waiting for callback" << std::endl;
		auto start = std::chrono::steady_clock::now();
		while (!callbackCalled && std::chrono::steady_clock::now() - start < std::chrono::seconds(2))
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}
		std::cout << "DEBUG: Done waiting, callbackCalled=" << callbackCalled << std::endl;

		// Verify the request was processed
		EXPECT_TRUE(callbackCalled) << "Response callback was not called";
		std::cout << "DEBUG: Verifying received data" << std::endl;
		EXPECT_EQ(HttpMethod::POST, receivedMethod);
		EXPECT_EQ("/test/endpoint", receivedTarget);
		EXPECT_EQ("Hello, Server!", receivedBody);
		std::cout << "DEBUG: Verification complete" << std::endl;

		// Clean up
		std::cout << "DEBUG: Stopping server" << std::endl;
		server.stop();
		std::cout << "DEBUG: Stopping IO context" << std::endl;
		ioc.stop();

		std::cout << "DEBUG: Joining IO context thread" << std::endl;
		if (runner.joinable())
		{
			runner.join();
		}
		std::cout << "DEBUG: IO context thread joined" << std::endl;
	}
	catch (const std::exception& e)
	{
		std::cout << "DEBUG: Exception in test: " << e.what() << std::endl;
		FAIL() << "Exception: " << e.what();
	}
	catch (...)
	{
		std::cout << "DEBUG: Unknown exception in test" << std::endl;
		FAIL() << "Unknown exception";
	}

	std::cout << "DEBUG: Test completed" << std::endl;
}

// Test server with a custom status code response
TEST(ServerTest, ServerCustomResponse)
{
	// Create I/O context
	boost::asio::io_context ioc;

	// Create a server instance with port 0 for auto-selection
	Server server(ioc.get_executor(), "127.0.0.1", 0);

	// Set up a handler that returns different status codes based on path
	server.setRequestHandler([](const Request& req, Response& res) {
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
	});

	// Start the server
	server.start();

	// Run I/O context in a separate thread to avoid blocking
	std::thread runner([&ioc]() { ioc.run(); });

	// Get the actual port that was assigned
	uint16_t serverPort = server.port();

	// Create a client
	Client client(ioc.get_executor(), "127.0.0.1", std::to_string(serverPort));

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

		// Send the request
		client.sendRequest(request,
		                   [&callbackCalled, expectedStatus, path](const Response& response, std::error_code ec) {
			                   ASSERT_FALSE(ec) << "Request to " << path << " failed: " << ec.message();
			                   EXPECT_EQ(expectedStatus, response.statusCode()) << "For path: " << path;
			                   callbackCalled = true;
		                   });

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
