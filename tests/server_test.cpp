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

// Stress test for multithreading
TEST(ServerTest, MultithreadingStressTest)
{
	// Create I/O context
	boost::asio::io_context ioc;

	// Set up server params
	ServerParams params;
	params.host = "127.0.0.1";
	params.port = 0;  // random port
	params.requestHandler = [](const Request& /*req*/, Response& res) {
		// Simple response with "test" body and 200 status code
		res.setStatusCode(StatusCode::OK);
		res.setBody("test");
	};

	// Create server with params
	Server server(ioc.get_executor(), std::move(params));

	// Start server
	server.start();

	// Get the assigned port
	const auto serverPort = server.port();

	// Constants for the test
	const size_t NUM_CLIENTS = 100;
	const size_t REQUESTS_PER_CLIENT = 1000;
	const size_t TOTAL_REQUESTS = NUM_CLIENTS * REQUESTS_PER_CLIENT;
	const size_t IO_THREADS = 5;

	// Track progress
	std::atomic<size_t> completedRequests{0};
	std::atomic<bool> testFailed{false};

	// Create clients
	std::vector<std::unique_ptr<Client>> clients;
	clients.reserve(NUM_CLIENTS);

	for (size_t i = 0; i < NUM_CLIENTS; ++i)
	{
		clients.push_back(std::make_unique<Client>(ioc.get_executor(), "127.0.0.1", std::to_string(serverPort)));
	}

	// Create a request to be reused
	Request request;
	request.setTarget("/");
	request.setMethod(HttpMethod::GET);

	// Forward declare the request sending function
	std::function<void(size_t, size_t)> sendClientRequests;

	// Function to send requests recursively for each client
	sendClientRequests = [&](size_t clientIdx, size_t requestsRemaining) {
		if (requestsRemaining == 0 || testFailed)
		{
			return;
		}

		clients[clientIdx]->sendRequest(
		    request, [&, clientIdx, requestsRemaining](const Response& response, const std::error_code& ec) {
			    if (ec)
			    {
				    std::cerr << "Error in client " << clientIdx << ": " << ec.message() << std::endl;
				    testFailed = true;
				    return;
			    }

			    // Verify response
			    if (response.statusCode() != StatusCode::OK || response.body() != "test")
			    {
				    std::cerr << "Invalid response from server for client " << clientIdx
				              << ". Status: " << static_cast<int>(response.statusCode())
				              << ", Body: " << response.body() << std::endl;
				    testFailed = true;
				    return;
			    }

			    // Increment counter
			    completedRequests++;

			    // Send next request
			    sendClientRequests(clientIdx, requestsRemaining - 1);
		    });
	};

	// Start all the IO threads
	std::vector<std::thread> ioThreads;
	for (size_t i = 0; i < IO_THREADS; ++i)
	{  // All threads for IO, main thread will monitor progress
		ioThreads.push_back(std::thread([&ioc]() { ioc.run(); }));
	}

	// Record the start time for RPS calculation
	auto startTime = std::chrono::steady_clock::now();

	// Start the requests for each client
	for (size_t i = 0; i < NUM_CLIENTS; ++i)
	{
		sendClientRequests(i, REQUESTS_PER_CLIENT);
	}

	// Monitor progress in the main thread
	auto lastReportTime = std::chrono::steady_clock::now();

	// Wait for all requests to complete or failure
	while (completedRequests < TOTAL_REQUESTS && !testFailed)
	{
		auto now = std::chrono::steady_clock::now();
		if (now - lastReportTime >= std::chrono::seconds(1))
		{
			float progress = static_cast<float>(completedRequests) / TOTAL_REQUESTS * 100.0f;
			std::cout << "Progress: " << completedRequests << "/" << TOTAL_REQUESTS << " (" << progress << "%)"
			          << std::endl;
			lastReportTime = now;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}

	// Stop the io_context to allow threads to exit
	ioc.stop();

	// Wait for all IO threads to finish
	for (auto& thread : ioThreads)
	{
		if (thread.joinable())
		{
			thread.join();
		}
	}

	// Calculate total time taken and RPS
	auto endTime = std::chrono::steady_clock::now();
	double elapsedSeconds = std::chrono::duration<double>(endTime - startTime).count();

	// Final progress report
	float finalProgress = static_cast<float>(completedRequests) / TOTAL_REQUESTS * 100.0f;
	double rps = completedRequests / elapsedSeconds;

	std::cout << "Final progress: " << completedRequests << "/" << TOTAL_REQUESTS << " (" << finalProgress << "%)"
	          << std::endl;
	std::cout << "Total time: " << elapsedSeconds << " seconds" << std::endl;
	std::cout << "Requests per second (RPS): " << rps << std::endl;

	// Clean up
	server.stop();

	// Make sure all requests were successful
	EXPECT_FALSE(testFailed);
	EXPECT_EQ(completedRequests, TOTAL_REQUESTS);
}

}  // namespace
