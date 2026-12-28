# Модули Platform. Собираются с её пакетом: cmake --preset release -DCMAKE_PREFIX_PATH=ПАКЕТ
cmake_minimum_required(VERSION 3.22)
project(PlatformModules LANGUAGES CXX)

option(BUILD_TESTING "Собирать тесты" ON)

find_package(Platform REQUIRED)

if(BUILD_TESTING)
    enable_testing()
    include(cmake/ModuleTesting.cmake)
endif()

# Каждый подкаталог со своим CMakeLists.txt - модуль: новый модуль этот файл не правит. В examples -
# примеры модулей заказчика, они проверяются отдельно.
file(GLOB children LIST_DIRECTORIES true CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*")
list(SORT children)
foreach(child IN LISTS children)
    if(EXISTS "${child}/CMakeLists.txt")
        add_subdirectory("${child}")
    endif()
endforeach()
