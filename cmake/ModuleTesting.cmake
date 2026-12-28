# GoogleTest и функция add_module_test. Подключать после find_package(Platform).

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

# add_module_test(ИМЯ [RUNS_SERVER]
#     SOURCES <файлы...>
#     LIBS    <цели платформы...>
# )
# Каталог собранных модулей тест знает по макросу MODULES_DIR и загружает их оттуда по файлу, а не
# компонуется с ними: так их видят клиент и сервер.
# RUNS_SERVER - тест запускает сервер из пакета, программа - в макросе PLATFORM_SERVER.
function(add_module_test name)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "RUNS_SERVER" "" "SOURCES;LIBS")
    add_executable(${name} ${ARG_SOURCES})
    target_link_libraries(${name} PRIVATE ${ARG_LIBS} GTest::gtest_main)
    target_compile_definitions(${name} PRIVATE
        "MODULES_DIR=\"${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/modules\"")
    add_dependencies(${name} platform_module_passports)
    platform_set_warnings(${name})
    platform_enable_sanitizers(${name})
    if(WIN32)
        # Windows ищет .dll платформы рядом с программой.
        add_custom_command(TARGET ${name} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_RUNTIME_DLLS:${name}>" "$<TARGET_FILE_DIR:${name}>"
            COMMAND_EXPAND_LISTS
        )
    endif()
    set(properties "")
    if(ARG_RUNS_SERVER)
        get_filename_component(package "${Platform_DIR}/../../.." ABSOLUTE)
        target_compile_definitions(${name} PRIVATE
            "PLATFORM_SERVER=\"${package}/bin/platform_server\"")
        # По одному: список информационных баз у всех серверов общий, первый из них его создаёт.
        set(properties PROPERTIES RESOURCE_LOCK platform_catalog)
    endif()
    gtest_discover_tests(${name} DISCOVERY_MODE PRE_TEST ${properties})
endfunction()
