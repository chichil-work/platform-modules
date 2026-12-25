# Демо-конфигурация "Торговля".

# Описания Record. Нужны и серверу, и клиенту.
add_library(platform_trade STATIC
    shared/include/platform/trade/TradeModule.hpp
    shared/src/TradeModule.cpp
)
# Record - каждый в своей паре файлов в records, их список собирается сам (D-056).
platform_add_records(platform_trade
    MODULE_CLASS TradeModule
    MODULE_HEADER platform/trade/TradeModule.hpp
    NAMESPACE platform::trade
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shared/src/records"
    INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shared/include"
    HEADER_DIR platform/trade/records
)
add_library(platform::trade ALIAS platform_trade)

target_include_directories(platform_trade
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/shared/include"
)
target_link_libraries(platform_trade PUBLIC platform::kernel)
platform_set_warnings(platform_trade)
platform_enable_sanitizers(platform_trade)
# Клиент и сервер найдут модуль сами (D-058).
platform_add_module(trade
    SHARED_TARGET platform_trade
    SHARED_CLASS platform::trade::TradeModule
    SHARED_HEADER platform/trade/TradeModule.hpp)

# Обновления и демо-данные модуля. Только для сервера.
if(PLATFORM_BUILD_SERVER)
    add_library(platform_trade_server STATIC
        server/include/platform/trade/TradeServerModule.hpp
        server/src/TradeDemoData.cpp
        server/src/TradeServerModule.cpp
        server/src/TradeUpdates.cpp
    )
    add_library(platform::trade_server ALIAS platform_trade_server)

    target_include_directories(platform_trade_server
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/server/include"
    )
    target_link_libraries(platform_trade_server PUBLIC platform::storage platform::trade)
    platform_set_warnings(platform_trade_server)
    platform_enable_sanitizers(platform_trade_server)
    platform_add_server_module(trade platform_trade_server)
endif()

if(PLATFORM_BUILD_TESTS)
    add_subdirectory(tests)
endif()
