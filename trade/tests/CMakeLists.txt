platform_add_test(
    NAME platform_trade_tests
    SOURCES
        TradeModuleTest.cpp
    LIBS
        platform::trade
)

# Обновление базы с прежней версии модуля: нужны сервер и PostgreSQL.
if(PLATFORM_BUILD_SERVER)
    platform_add_test(
        NAME platform_trade_server_tests
        SOURCES
            TradeUpgradeTest.cpp
        LIBS
            platform::server_core
            platform::trade
    )
    # InfobaseTest.hpp и TestDatabase.hpp: временные базы для тестов.
    target_include_directories(platform_trade_server_tests PRIVATE
        "${PROJECT_SOURCE_DIR}/server/tests"
        "${PROJECT_SOURCE_DIR}/storage/tests"
    )
endif()
