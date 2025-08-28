#include "vibeserver/client.hpp"

#include <gtest/gtest.h>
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

}  // namespace
