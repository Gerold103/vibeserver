#include <vibeserver/server.hpp>
#include <vibeserver/client.hpp>
#include <gtest/gtest.h>
#include <boost/asio/io_context.hpp>
#include <thread>
#include <atomic>

namespace {

using namespace vibe;

class ServerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Set up server on localhost with a random port
    server_ = std::make_unique<Server>(ioc_.get_executor(), "127.0.0.1", 0);
        
        // Simple echo handler
        server_->setRequestHandler([this](const Request& req, Response& res) {
            lastRequestMethod_ = req.method();
            lastRequestTarget_ = req.target();
            lastRequestBody_ = req.body();
            
            res.setStatusCode(StatusCode::OK);
            res.setBody("Echo: " + req.body());
        });
        
        // Start server
        server_->start();
        
        // Run I/O context in a separate thread
        runner_ = std::thread([this]() {
            ioc_.run();
        });
    }
    
    void TearDown() override {
        // Stop the server
        server_->stop();
        
        // Stop the I/O context
        ioc_.stop();
        
        // Wait for the runner thread to complete
        if (runner_.joinable()) {
            runner_.join();
        }
    }

protected:
    boost::asio::io_context ioc_;
    std::unique_ptr<Server> server_;
    std::thread runner_;
    
    // Track last request details for verification
    HttpMethod lastRequestMethod_ = HttpMethod::GET;
    std::string lastRequestTarget_;
    std::string lastRequestBody_;
};

// Basic server creation and start/stop test
TEST_F(ServerTest, CreateAndDestroy) {
    // Server is already created and started in SetUp
    // It will be stopped and destroyed in TearDown
    SUCCEED();
}

// Test setting timeouts
TEST_F(ServerTest, SetTimeouts) {
    server_->setActivityTimeout(std::chrono::milliseconds(500));
    SUCCEED();
}

}  // namespace
