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

class ClientTest : public ::testing::Test
{
 protected:
	void SetUp() override
	{
		// Create client
		client_ = std::make_unique<Client>(ioc_.get_executor(), "example.com", "80");
	}

	void TearDown() override
	{
		// Nothing to do here - client will be destroyed automatically
	}

 protected:
	boost::asio::io_context ioc_;
	std::unique_ptr<vibe::Client> client_;
};

// Basic client creation test
TEST_F(ClientTest, CreateAndDestroy)
{
	// Client is already created in SetUp
	// It will be destroyed in TearDown
	SUCCEED();
}

// Test with request timeout
TEST_F(ClientTest, RequestWithTimeout)
{
	// Create a sample request
	Request request(HttpMethod::GET, "/test");

	// We can now use the timeout parameter with each request
	std::chrono::milliseconds timeout = std::chrono::milliseconds(2000);

	// This test doesn't actually send the request, it just verifies compilation
	SUCCEED();
}

// Test request creation
TEST_F(ClientTest, CreateRequest)
{
	// Create a sample request
	Request request(HttpMethod::GET, "/api/resource");
	request.addHeader("User-Agent", "ClientTest");
	request.addHeader("Accept", "application/json");
	request.setBody("Test body");

	// Check request properties
	EXPECT_EQ(HttpMethod::GET, request.method());
	EXPECT_EQ("/api/resource", request.target());
	EXPECT_EQ("ClientTest", request.getHeader("User-Agent"));
	EXPECT_EQ("application/json", request.getHeader("Accept"));
	EXPECT_EQ("Test body", request.body());
}

// Test client timeout functionality
TEST(ClientTimeoutTest, RequestTimeout)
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

	// Run I/O context in a separate thread
	std::thread runner([&ioc]() { ioc.run(); });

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

	if (runner.joinable())
	{
		runner.join();
	}
}

}  // namespace
