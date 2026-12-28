add_module_test(platform_trade_tests
    SOURCES TradeModuleTest.cpp
    LIBS platform::kernel
)
target_include_directories(platform_trade_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../shared/include")

if(PLATFORM_BUILD_SERVER)
    target_sources(platform_trade_tests PRIVATE TradeServerModuleTest.cpp)
    target_link_libraries(platform_trade_tests PRIVATE platform::storage)

    # Прежняя версия модуля для теста обновления. Отдельный проект: два модуля с одним именем в
    # одном не собрать.
    include(ExternalProject)
    set(version1 "${CMAKE_BINARY_DIR}/version1")
    ExternalProject_Add(platform_trade_version1
        SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/version1"
        BINARY_DIR "${version1}/build"
        PREFIX "${version1}/external"
        CMAKE_ARGS
            "-DPlatform_DIR=${Platform_DIR}"
            "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
            "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
            "-DCMAKE_INSTALL_PREFIX=${version1}"
            "-DPLATFORM_WARNINGS_AS_ERRORS=${PLATFORM_WARNINGS_AS_ERRORS}"
        BUILD_ALWAYS ON
    )

    # Обновление базы с прежней версии модуля и демо-данные: нужен PostgreSQL.
    add_module_test(platform_trade_server_tests RUNS_SERVER
        SOURCES TradeUpgradeTest.cpp
        LIBS platform::storage
    )
    add_dependencies(platform_trade_server_tests platform_trade_version1)
    target_include_directories(platform_trade_server_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../shared/include")
    target_compile_definitions(platform_trade_server_tests PRIVATE
        "VERSION1_MODULES_DIR=\"${version1}/lib/modules\"")
endif()
