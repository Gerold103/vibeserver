# VibeServer

A lightweight, asynchronous HTTP client and server library for C++17.

## Features

- Fully asynchronous HTTP client and server
- HTTP 1.x support
- Modern C++ design with smart pointers and zero-copy where possible
- Minimalistic logging system
- Built on Boost Asio and Boost Beast
- Zero global state (no singletons)
- Support for timeouts and connection management
- Clean API that doesn't expose Boost Beast

## Building

VibeServer uses CMake as its build system. It automatically downloads and manages dependencies like Boost and GoogleTest.

```bash
# Create and enter build directory
mkdir build && cd build

# Configure
cmake ..

# Build
cmake --build .

# Run tests
ctest
```

## Examples

### Simple HTTP Server

```cpp
#include <vibeserver/vibeserver.hpp>
#include <boost/asio/io_context.hpp>

int main() {
    // Create I/O context
    boost::asio::io_context ioc;
    
    // Configure server parameters
    vibeserver::ServerParams params;
    params.host = "0.0.0.0";
    params.port = 8080;
    params.activityTimeout = std::chrono::seconds(60);
    
    // Set request handler
    params.requestHandler = [](const vibeserver::Request& req, vibeserver::Response& res) {
        if (req.target() == "/") {
            res.setStatusCode(vibeserver::StatusCode::OK);
            res.setBody("Hello, World!");
        } else {
            res.setStatusCode(vibeserver::StatusCode::NotFound);
            res.setBody("404 Not Found");
        }
    };
    
    // Create server
    vibeserver::Server server(ioc.get_executor(), std::move(params));
    
    // Start the server
    server.start();
    
    // Run the I/O context
    ioc.run();
    
    return 0;
}
```

### Simple HTTP Client

```cpp
#include <vibeserver/vibeserver.hpp>
#include <boost/asio/io_context.hpp>
#include <iostream>

int main() {
    // Create I/O context
    boost::asio::io_context ioc;
    
    // Create client
    auto client = vibeserver::Client::create(ioc.get_executor(), "example.com", "80");
    
    // Create request
    vibeserver::Request request(vibeserver::HttpMethod::GET, "/");
    request.addHeader("Host", "example.com");
    
    // Send request
    client->sendRequest(request, [](const vibeserver::Response& res, const std::error_code& ec) {
        if (!ec) {
            std::cout << "Status: " << static_cast<int>(res.statusCode()) << std::endl;
            std::cout << "Body: " << res.body() << std::endl;
        } else {
            std::cerr << "Error: " << ec.message() << std::endl;
        }
    });
    
    // Run the I/O context
    ioc.run();
    
    return 0;
}
```

## Design Considerations

- **Zero Copy**: The library minimizes copying data where possible.
- **Smart Pointers**: Uses `std::unique_ptr` and `std::shared_ptr` instead of raw pointers.
- **Asynchronous**: All operations are non-blocking.
- **Timeouts**: Support for connection and activity timeouts.
- **Extensibility**: Designed with future features in mind (SSL, multithreading).

## License

This project is licensed under the MIT License.
