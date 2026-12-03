# A simple web server for learning

## Prerequisites

- GCC and Make installed on a Linux system

## How to compile

- Clone the repo and run a make command (make, make run, make release)
- The binary will build to src/app (for a debug build or src/app_release for a release build)
- The server listens 0.0.0.0:8080 by default, but can be changed from header/config.h

## Features

- Responds to HTTP-requests
- Custom URL paths can be mapped to HTML files
- Multithreaded
- Debug build performance:
    Running 1m test @ http://localhost:8080/post
      4 threads and 100 connections
      Thread Stats   Avg      Stdev     Max   +/- Stdev
        Latency   843.17us  518.32us   5.36ms   77.10%
        Req/Sec    13.58k     1.68k   17.50k    64.78%
      3244539 requests in 1.00m, 1.31GB read
    Requests/sec:  53984.74
    Transfer/sec:     22.34MB

## Limitations

- Supports only get requests and gives 405 on other request types
- Not safe by any stretch of the imagination

## How to add custom URL paths

- Edit the src/config.c file's if/else chain like in the examples
- Recompile the program
