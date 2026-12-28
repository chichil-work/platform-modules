# Пример модуля заказчика: дополняет товар торговли. Собирается с готовой платформой, к которой
# поставлен модуль trade. Как это сделать - в README.md.
cmake_minimum_required(VERSION 3.22)
project(AcmeModule LANGUAGES CXX)

option(BUILD_TESTING "Собирать тесты" ON)

find_package(Platform REQUIRED)
# Модуль, который дополняет этот: даёт цель platform::trade с его открытыми заголовками.
platform_find_module(trade)

# Общая часть: поле и его проверка. Её загружают и сервер, и клиент.
add_library(platform_acme SHARED
    shared/include/platform/acme/AcmeModule.hpp
    shared/include/platform/acme/ProductFields.hpp
    shared/src/AcmeModule.cpp
)
target_include_directories(platform_acme PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/shared/include")
target_link_libraries(platform_acme PUBLIC platform::kernel platform::trade)
platform_set_warnings(platform_acme)
platform_enable_sanitizers(platform_acme)
platform_add_module(acme
    VERSION 1.0.0
    SHARED_TARGET platform_acme
    REQUIRES "platform >=0.0.1 <1" "trade >=2 <3"
)

# Серверная часть. В пакете для Windows сервера нет, там собирается только общая.
if(PLATFORM_BUILD_SERVER)
    add_library(platform_acme_server SHARED
        server/include/platform/acme/AcmeServerModule.hpp
        server/src/AcmeServerModule.cpp
    )
    target_include_directories(platform_acme_server
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/server/include")
    target_link_libraries(platform_acme_server PUBLIC platform::storage platform_acme)
    platform_set_warnings(platform_acme_server)
    platform_enable_sanitizers(platform_acme_server)
    platform_add_server_module(acme platform_acme_server)
endif()

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
