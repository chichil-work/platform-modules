# Библиотеки модуля тест загружает по файлу, а не компонуется с ними: так их видят клиент и сервер.
platform_add_test(
    NAME platform_trade_tests
    SOURCES
        TradeModuleTest.cpp
    LIBS
        platform::kernel
)
target_include_directories(platform_trade_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../shared/include")
platform_test_loads(platform_trade_tests platform_trade PLATFORM_TRADE_LIBRARY)

if(PLATFORM_BUILD_SERVER)
    target_sources(platform_trade_tests PRIVATE TradeServerModuleTest.cpp)
    target_link_libraries(platform_trade_tests PRIVATE platform::storage)
    platform_test_loads(platform_trade_tests platform_trade_server PLATFORM_TRADE_SERVER_LIBRARY)

    # Обновление базы с прежней версии модуля и демо-данные: нужны сервер и PostgreSQL.
    platform_add_test(
        NAME platform_trade_server_tests
        SOURCES
            TradeUpgradeTest.cpp
        LIBS
            platform::server_core
            platform::trade
    )
    platform_test_modules(platform_trade_server_tests)
    # InfobaseTest.hpp и TestDatabase.hpp: временные базы для тестов.
    target_include_directories(platform_trade_server_tests PRIVATE
        "${PROJECT_SOURCE_DIR}/server/tests"
        "${PROJECT_SOURCE_DIR}/storage/tests"
    )
endif()
