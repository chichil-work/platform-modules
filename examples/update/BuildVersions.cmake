# Три набора модулей, чтобы проверить обновление сервера и клиентов на настоящих базах. Исходники
# модулей не меняются: новые версии делаются из их копий.
#   1 - trade 2.0.0 и acme 1.0.0, как сейчас;
#   2 - acme 1.1.0: в товаре ещё одно поле, acme_note;
#   3 - trade 2.1.0: поле товара title называется name. acme 1.1.0 собран с ней заново.
#
#   cmake -DPLATFORM=ПАКЕТ -DSYSTEM=ubuntu-24.04 -DOUTPUT=КАТАЛОГ -P BuildVersions.cmake
# ПАКЕТ - распакованный пакет платформы для этой ОС. Под Windows SYSTEM - windows-release, запускать в
# окне x64 Native Tools. Архивы появятся в КАТАЛОГ/1, КАТАЛОГ/2 и КАТАЛОГ/3, поставки из них собирает
# MakeDeliveries.cmake.
cmake_minimum_required(VERSION 3.22)

foreach(name IN ITEMS PLATFORM SYSTEM OUTPUT)
    if("${${name}}" STREQUAL "")
        message(FATAL_ERROR "Не задан параметр ${name}")
    endif()
endforeach()
get_filename_component(PLATFORM "${PLATFORM}" ABSOLUTE)
get_filename_component(OUTPUT "${OUTPUT}" ABSOLUTE)
get_filename_component(sources "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(functions "${PLATFORM}/lib/cmake/Platform")
if(NOT EXISTS "${functions}/PackModules.cmake")
    message(FATAL_ERROR "В ${PLATFORM} нет пакета платформы")
endif()
set(work "${OUTPUT}/work")
file(REMOVE_RECURSE "${work}" "${OUTPUT}/1" "${OUTPUT}/2" "${OUTPUT}/3")

# Заменяет в файле копии одно место на другое.
function(edit file from to)
    file(READ "${file}" text)
    string(FIND "${text}" "${from}" place)
    if(place EQUAL -1)
        message(FATAL_ERROR "В ${file} больше нет \"${from}\": поправьте BuildVersions.cmake")
    endif()
    string(REPLACE "${from}" "${to}" text "${text}")
    file(WRITE "${file}" "${text}")
endfunction()

# Собирает модуль из копии source и ставит в каталоги из ARGN. Первый из них - тот, где уже стоят
# модули, от которых он зависит.
function(build source)
    list(GET ARGN 0 found)
    set(options "")
    if(WIN32)
        set(options -G Ninja -DCMAKE_CXX_COMPILER=cl)
    endif()
    message(STATUS "Собирается ${source}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${source}" -B "${source}/build" ${options}
        "-DPlatform_DIR=${functions}" "-DCMAKE_PREFIX_PATH=${found}" -DCMAKE_BUILD_TYPE=Release
        -DBUILD_TESTING=OFF
        OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${CMAKE_COMMAND}" --build "${source}/build" --parallel 2
        OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
    foreach(folder IN LISTS ARGN)
        execute_process(COMMAND "${CMAKE_COMMAND}" --install "${source}/build" --prefix "${folder}"
            OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
    endforeach()
endfunction()

foreach(version IN ITEMS trade-2.0.0 trade-2.1.0)
    file(COPY "${sources}/CMakeLists.txt" "${sources}/trade" DESTINATION "${work}/${version}")
endforeach()
foreach(version IN ITEMS acme-1.0.0 acme-1.1.0)
    file(COPY "${sources}/examples/acme/" DESTINATION "${work}/${version}" PATTERN build EXCLUDE)
endforeach()

edit("${work}/acme-1.1.0/CMakeLists.txt" "VERSION 1.0.0" "VERSION 1.1.0")
edit("${work}/acme-1.1.0/shared/src/AcmeModule.cpp" [[.title = "Скидка, %"}]]
    [[.title = "Скидка, %"},
         {.name = "acme_note", .type = kernel::FieldType::string(100), .title = "Примечание"}]])
file(COPY "${work}/acme-1.1.0/" DESTINATION "${work}/acme-1.1.0-3")

edit("${work}/trade-2.1.0/trade/CMakeLists.txt" "VERSION 2.0.0" "VERSION 2.1.0")
edit("${work}/trade-2.1.0/trade/shared/include/platform/trade/records/Product.hpp"
    [[kTitle{"title"}]] [[kTitle{"name"}]])
edit("${work}/trade-2.1.0/trade/shared/src/records/Product.cpp" [[.sortable = true,]]
    [[.previousNames = {"title"},
             .sortable = true,]])

build("${work}/trade-2.0.0" "${work}/installed/1" "${work}/installed/2")
build("${work}/acme-1.0.0" "${work}/installed/1")
build("${work}/acme-1.1.0" "${work}/installed/2")
build("${work}/trade-2.1.0" "${work}/installed/3")
build("${work}/acme-1.1.0-3" "${work}/installed/3")
foreach(number IN ITEMS 1 2 3)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DINSTALLED=${work}/installed/${number}"
        "-DSYSTEM=${SYSTEM}" "-DOUTPUT=${OUTPUT}/${number}" -P "${functions}/PackModules.cmake"
        COMMAND_ERROR_IS_FATAL ANY)
endforeach()
file(REMOVE_RECURSE "${work}")
