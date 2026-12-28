# Собирает пример модуля заказчика так, как это сделал бы его разработчик: есть пакет платформы и
# поставленный модуль trade. Запускает тесты примера, ставит его и спрашивает сервер, годен ли он.
# Параметры - в CMakeLists.txt рядом.
cmake_minimum_required(VERSION 3.22)

function(run)
    execute_process(COMMAND ${ARGN}
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if(NOT result EQUAL 0)
        list(JOIN ARGN " " command)
        # Отдельно: в FATAL_ERROR CMake перенёс бы строки вывода по-своему.
        message("${output}")
        message(FATAL_ERROR "${command}\nкод ${result}")
    endif()
    set(output "${output}" PARENT_SCOPE)
endfunction()

get_filename_component(name "${EXAMPLE}" NAME)
set(work "${MODULES_BUILD}/examples/check-${name}")
file(REMOVE_RECURSE "${work}")
# Сюда ставятся trade и пример, сама платформа остаётся нетронутой.
set(installed "${work}/installed")
run("${CMAKE_COMMAND}" --install "${MODULES_BUILD}" --prefix "${installed}")

run("${CMAKE_COMMAND}" -S "${EXAMPLE}" -B "${work}/build" -G "${GENERATOR}"
    "-DPlatform_DIR=${PLATFORM}"
    "-DCMAKE_PREFIX_PATH=${installed}"
    "-DCMAKE_INSTALL_PREFIX=${installed}"
    "-DCMAKE_CXX_COMPILER=${COMPILER}"
    "-DCMAKE_BUILD_TYPE=${BUILD_TYPE}"
    -DPLATFORM_WARNINGS_AS_ERRORS=ON
    ${OPTIONS})
run("${CMAKE_COMMAND}" --build "${work}/build" --parallel 2)
run("${CTEST}" --test-dir "${work}/build" --output-on-failure --no-tests=error)
message("${output}")
run("${CMAKE_COMMAND}" --install "${work}/build")

# По этой строке сервер и клиент заметят, что пример собран с другими заголовками trade.
file(STRINGS "${installed}/lib/modules/${name}/module.conf" builtWith
    REGEX "^built_with = trade:[0-9a-f]+$")
if(NOT builtWith)
    message(FATAL_ERROR "В паспорте модуля ${name} нет заголовков trade")
endif()

set(server "${PLATFORM}/../../../bin/platform_server")
if(EXISTS "${server}")
    file(WRITE "${work}/server.conf" "modules_dir = ${installed}/lib/modules\n")
    run("${server}" --config "${work}/server.conf" check-modules)
    if(NOT output MATCHES "${name} [0-9.]+: годен")
        message(FATAL_ERROR "Сервер не принял модуль:\n${output}")
    endif()
endif()
