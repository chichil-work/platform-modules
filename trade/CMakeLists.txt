# Демо-конфигурация "Торговля".

# Описания Record. Нужны и серверу, и клиенту.
add_library(platform_trade STATIC
    shared/include/platform/trade/TradeModule.hpp
    shared/src/TradeModule.cpp
)
add_library(platform::trade ALIAS platform_trade)

target_include_directories(platform_trade
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/shared/include"
)
target_link_libraries(platform_trade PUBLIC platform::kernel)
platform_set_warnings(platform_trade)
platform_enable_sanitizers(platform_trade)

# Обновления и демо-данные модуля. Только для сервера.
add_library(platform_trade_server STATIC
    server/include/platform/trade/TradeDemoData.hpp
    server/include/platform/trade/TradeUpdates.hpp
    server/src/TradeDemoData.cpp
    server/src/TradeUpdates.cpp
)
add_library(platform::trade_server ALIAS platform_trade_server)

target_include_directories(platform_trade_server
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/server/include"
)
target_link_libraries(platform_trade_server PUBLIC platform::storage platform::trade)
platform_set_warnings(platform_trade_server)
platform_enable_sanitizers(platform_trade_server)

if(PLATFORM_BUILD_TESTS)
    add_subdirectory(tests)
endif()
