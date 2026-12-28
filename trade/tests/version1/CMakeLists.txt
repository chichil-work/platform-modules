# Модуль trade версии 1: с неё тест обновляет базу на нынешнюю.
cmake_minimum_required(VERSION 3.22)
project(TradeVersion1 LANGUAGES CXX)

find_package(Platform REQUIRED)

add_library(platform_trade SHARED TradeVersion1.cpp TradeVersion1.hpp)
target_link_libraries(platform_trade PUBLIC platform::kernel)
platform_set_warnings(platform_trade)
platform_enable_sanitizers(platform_trade)
platform_add_module(trade
    VERSION 1.0.0
    SHARED_TARGET platform_trade
    REQUIRES "platform >=0.0.1 <1"
)

add_library(platform_trade_server SHARED TradeVersion1Server.cpp)
target_link_libraries(platform_trade_server PRIVATE platform::storage platform_trade)
platform_set_warnings(platform_trade_server)
platform_enable_sanitizers(platform_trade_server)
platform_add_server_module(trade platform_trade_server)
