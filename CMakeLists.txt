cmake_minimum_required(VERSION 3.10)
project(crypto_arbitrage_bot C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -O3 -pthread")

# Find required packages
find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(SQLite3 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MHD REQUIRED libmicrohttpd)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/lib
    ${CURL_INCLUDE_DIRS}
    ${OPENSSL_INCLUDE_DIR}
    ${SQLite3_INCLUDE_DIRS}
    ${MHD_INCLUDE_DIRS}
)

# Source files
set(SOURCES
    src/core/main.c
    src/core/config.c
    src/exchange/exchange.c
    src/exchange/exchanges/binance.c
    src/exchange/exchanges/kraken.c
    src/exchange/exchanges/coinbase.c
    src/exchange/exchanges/kucoin.c
    src/exchange/exchanges/bybit.c
    src/exchange/exchanges/okx.c
    src/exchange/exchanges/gateio.c
    src/exchange/exchanges/htx.c
    src/exchange/exchanges/bitstamp.c
    src/exchange/exchanges/bitfinex.c
    src/network/websocket.c
    src/network/http_client.c
    src/engine/orderbook.c
    src/engine/arbitrage.c
    src/utils/auth.c
    src/utils/json_parser.c
    src/utils/logger.c
    src/dashboard/server.c
    src/dashboard/auth.c
    src/dashboard/handlers_api.c
    src/dashboard/handlers_auth.c
    src/dashboard/handlers_admin.c
    src/user/user_manager.c
    src/user/user_auth.c
    lib/cJSON.c
)

# Create executable
add_executable(arbitrage_bot ${SOURCES})

# Link libraries
target_link_libraries(arbitrage_bot
    ${CURL_LIBRARIES}
    ${OPENSSL_LIBRARIES}
    ${SQLite3_LIBRARIES}
    websockets
    ${MHD_LIBRARIES}
    m
    pthread
)