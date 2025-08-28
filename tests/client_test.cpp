#include "vibeserver/client.hpp"
#include "vibeserver/server.hpp"

#include <gtest/gtest.h>
#include <atomic>
#include <thread>
#include <boost/asio/error.hpp>
#include <boost/asio/io_context.hpp>

namespace
{

using namespace vibe;

// Test client timeout functionality
TEST(ClientTest, RequestTimeout)
{
	// Create I/O context
	boost::asio::io_context ioc;

	// Atomic flag to block the server handler
	std::atomic<bool> serverHandlerFlag{false};

	// Set up server params
	ServerParams params;
	params.host = "127.0.0.1";
	params.port = 0;  // random port

	// Set up a blocked handler that will wait for the flag to be set
	params.requestHandler = [&](const Request& /*req*/, Response& res) {
		// Block until the flag is set
		while (!serverHandlerFlag.load())
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}

		// After unblocking, send a response
		res.setStatusCode(StatusCode::OK);
		res.setBody("Response after timeout");
	};

	// Create and start server
	Server server(ioc.get_executor(), std::move(params));
	server.start();

	// Create work to keep the io_context running
	auto work = boost::asio::make_work_guard(ioc);

	// Run I/O context in two separate threads
	// One thread will get blocked by the server handler,
	// the second thread will handle client operations including the timeout
	std::thread runner1([&ioc]() { ioc.run(); });
	std::thread runner2([&ioc]() { ioc.run(); });

	// Get the actual port that was assigned
	uint16_t serverPort = server.port();
	ASSERT_GT(serverPort, 0) << "Server port should be greater than 0";

	// Create a client that connects to our server
	Client client(ioc.get_executor(), "127.0.0.1", std::to_string(serverPort));

	// Create a request to send
	Request request(HttpMethod::GET, "/test/timeout");

	// Flag to track if callback was called
	std::atomic<bool> callbackCalled{false};
	std::error_code receivedError;

	// Set a small timeout of 10ms
	std::chrono::milliseconds requestTimeout = std::chrono::milliseconds(10);

	// Send the request with our callback and the short timeout
	client.sendRequest(
	    request,
	    [&callbackCalled, &receivedError](const Response& /*response*/, std::error_code ec) {
		    receivedError = ec;
		    callbackCalled = true;
	    },
	    requestTimeout);

	// Wait for the callback to be called (with a reasonable timeout)
	auto start = std::chrono::steady_clock::now();
	while (!callbackCalled.load() && std::chrono::steady_clock::now() - start < std::chrono::seconds(2))
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}

	// Verify the callback was called with an error
	EXPECT_TRUE(callbackCalled.load()) << "Callback was not called";
	EXPECT_TRUE(receivedError) << "Expected an error due to timeout, but no error was reported";
	EXPECT_EQ(receivedError.value(), boost::asio::error::operation_aborted) << "Expected operation_aborted error";

	// Now unblock the server handler
	serverHandlerFlag.store(true);

	// Clean up
	server.stop();
	ioc.stop();

	// Join both IO threads
	if (runner1.joinable())
	{
		runner1.join();
	}
	if (runner2.joinable())
	{
		runner2.join();
	}
}

}  // namespace
