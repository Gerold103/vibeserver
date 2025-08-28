---
applyTo: "**"
---
## Project Overview
VibeServer is a lightweight, asynchronous HTTP client and server library for C++17 and newer, built on top of Boost Asio and Boost Beast. The library abstracts away Boost Beast complexities while maintaining performance and asynchronous behavior. It is also trying to keep boost::asio public usage minimal, so the user wouldn't have to care too much about complex asio APIs.

## Architecture
- There is a server and a client, separated.
- Request/response are abstracting boost types.
- Logging module is really only needed for debugging, it is trivially implemented without anything fancy.
- The project is trying to keep all the headers as minimalistic as possible. It means using forward declarations, avoiding unnecessary includes, and doing implementations in the cpp file while only keeping pointers in the header files, where this is possible. For example, using pimpl pattern.
- The APIs are callback-centric, avoiding virtual functions and inheritance, because it is just easier to use then.
- One of the primary goals in general is code simplicity.
- The code must avoid raw pointers and use the smart ones for everything.
- Use free functions always when possible, avoid full-static classes.
- The project is using as few dependencies as possible. The only allowed ones are the standard library, boost, and gtest.
- The tests must not use mocks. The testing must use real sockets for any client and server cases.
- For multithreading it is imperative to use boost asio strands and avoid mutexes.

## Code Style & Conventions
- Namespaces: Single `vibe` namespace (no nested namespaces).
- Headers: Project headers use quotes (`#include "vibeserver/header.hpp"`).
- System/third-party headers use angle brackets (`#include <boost/asio.hpp>`).
- Leave blank line between system and project includes.
- Implementation details use `static` variables and functions in cpp files and anon namespaces for types like classes and structs.
- Use tabs for indentation. Not spaces. For more details about the intendation and formatting refer to the .clang-format file in the root folder of the project.
- For class and struct naming use 'ThisTypeOfNaming'.
- For members use 'thisTypeOfNaming_' (ends with underscore, no exceptions for any types, even for trivial structs).
- For functions, methods, variables use 'thisTypeOfNaming'.
- For namespaces use 'thistypeofnaming'.
- Always include the local headers first ("...") and system headers last (<...>).
- For each cpp file always firstly include its header, in the first line. Then after an empty line all the other headers.

## General Requirements
- Be very picky to your own code, polish it extensively, optimize everything as hard as possible, but still keep it minimalistic and linear.