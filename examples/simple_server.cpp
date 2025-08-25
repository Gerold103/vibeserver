#include <vibeserver/vibeserver.hpp>
#include <boost/asio/io_context.hpp>
#include <iostream>
#include <thread>

int main() {
    // Set up logging
    vibeserver::logging::Logger::setLogLevel(vibeserver::logging::LogLevel::Debug);
    
    try {
        // Create an io_context and executor
        boost::asio::io_context ioc;
        auto& executor = ioc.get_executor();

        // Create a server
        auto server = vibeserver::Server::create(executor, "0.0.0.0", 8080);
        
        // Set request handler
        server->setRequestHandler([](const vibeserver::Request& req, vibeserver::Response& res) {
            // Print request info
            std::cout << "Request: " << vibeserver::methodToString(req.method()) 
                      << " " << req.target() << std::endl;
            
            if (req.target() == "/") {
                // Simple response for root path
                res.setStatusCode(vibeserver::StatusCode::OK);
                res.addHeader("Content-Type", "text/plain");
                res.setBody("Welcome to vibeserver!");
            } else if (req.target() == "/echo" && req.method() == vibeserver::HttpMethod::POST) {
                // Echo back the request body
                res.setStatusCode(vibeserver::StatusCode::OK);
                res.addHeader("Content-Type", "text/plain");
                res.setBody(req.body());
            } else {
                // Not found
                res.setStatusCode(vibeserver::StatusCode::NotFound);
                res.addHeader("Content-Type", "text/plain");
                res.setBody("404 Not Found");
            }
        });
        
        // Start the server
        server->start();
        
        // Create a thread pool to run the io_context
        std::vector<std::thread> threads;
        const int numThreads = 4;
        threads.reserve(numThreads);
        
        for (int i = 0; i < numThreads; ++i) {
            threads.emplace_back([&ioc]() { ioc.run(); });
        }
        
        // Wait for all threads to complete
        for (auto& thread : threads) {
            thread.join();
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
