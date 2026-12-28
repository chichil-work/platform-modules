find_package(GTest 1.11 CONFIG QUIET)
if(NOT GTest_FOUND)
    message(STATUS "GoogleTest: в системе нет, скачивается")
    include(FetchContent)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    # Та же библиотека времени выполнения, что у платформы.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(googletest)
endif()
include(GoogleTest)

add_executable(platform_acme_tests AcmeModuleTest.cpp)
target_include_directories(platform_acme_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/include")
target_link_libraries(platform_acme_tests PRIVATE
    platform::kernel platform::trade GTest::gtest_main)
# Модули тест загружает по файлу, как клиент и сервер: свой - из сборки, trade - поставленный.
target_compile_definitions(platform_acme_tests PRIVATE
    "ACME_DIR=\"${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/modules/acme\""
    "TRADE_DIR=\"${PLATFORM_trade_DIR}\""
)
add_dependencies(platform_acme_tests platform_module_passports)
platform_set_warnings(platform_acme_tests)
platform_enable_sanitizers(platform_acme_tests)

if(PLATFORM_BUILD_SERVER)
    # Сохранение в базе: нужен PostgreSQL, сервер - из пакета платформы.
    target_sources(platform_acme_tests PRIVATE AcmeServerTest.cpp)
    target_link_libraries(platform_acme_tests PRIVATE platform::storage)
    get_filename_component(package "${Platform_DIR}/../../.." ABSOLUTE)
    target_compile_definitions(platform_acme_tests PRIVATE
        "PLATFORM_SERVER=\"${package}/bin/platform_server\"")
endif()
if(WIN32)
    # Windows ищет .dll платформы рядом с программой.
    add_custom_command(TARGET platform_acme_tests POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_RUNTIME_DLLS:platform_acme_tests>" "$<TARGET_FILE_DIR:platform_acme_tests>"
        COMMAND_EXPAND_LISTS
    )
endif()
gtest_discover_tests(platform_acme_tests DISCOVERY_MODE PRE_TEST)
