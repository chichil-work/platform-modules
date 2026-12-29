# Три готовые поставки из одной платформы и трёх наборов модулей, см. BuildVersions.cmake.
#   cmake -DPLATFORM=ПАКЕТ -DDELIVERY=ПОСТАВКА -DLINUX_MODULES=КАТАЛОГ [-DWINDOWS_MODULES=КАТАЛОГ]
#         -DOUTPUT=КУДА -P MakeDeliveries.cmake
# ПАКЕТ - распакованный пакет платформы, ПОСТАВКА - архив platform-...-delivery.tar.gz той же сборки,
# LINUX_MODULES и WINDOWS_MODULES - каталоги с архивами модулей. Без WINDOWS_MODULES модулей не будет у
# клиентов под Windows. Всё для Linux - с Ubuntu 24.04: клиент в поставке собран на ней, модули другой
# сборки он не загрузит.
# Получатся каталоги КУДА/1, КУДА/2 и КУДА/3.
cmake_minimum_required(VERSION 3.22)

foreach(name IN ITEMS PLATFORM DELIVERY LINUX_MODULES OUTPUT)
    if("${${name}}" STREQUAL "")
        message(FATAL_ERROR "Не задан параметр ${name}")
    endif()
endforeach()
foreach(name IN ITEMS PLATFORM DELIVERY LINUX_MODULES WINDOWS_MODULES OUTPUT)
    if(NOT "${${name}}" STREQUAL "")
        get_filename_component(${name} "${${name}}" ABSOLUTE)
    endif()
endforeach()
set(work "${OUTPUT}/work")
file(REMOVE_RECURSE "${work}")

# Распаковывает архив. В result - единственный каталог, который в нём лежит.
function(extract archive name result)
    file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${work}/${name}")
    file(GLOB found LIST_DIRECTORIES true "${work}/${name}/*")
    set(${result} "${found}" PARENT_SCOPE)
endfunction()

foreach(number IN ITEMS 1 2 3)
    if(EXISTS "${OUTPUT}/${number}")
        message(FATAL_ERROR "${OUTPUT}/${number} уже есть: удалите его или задайте другой OUTPUT")
    endif()
    extract("${DELIVERY}" "platform-${number}" delivery)
    foreach(module IN ITEMS trade acme)
        file(GLOB linux "${LINUX_MODULES}/${number}/${module}-*.tar.gz")
        set(windows "")
        if(WINDOWS_MODULES)
            file(GLOB windows "${WINDOWS_MODULES}/${number}/${module}-*.zip")
        endif()
        if(NOT linux OR (WINDOWS_MODULES AND NOT windows))
            message(FATAL_ERROR "Нет архивов модуля ${module}, набор ${number}")
        endif()
        execute_process(COMMAND "${CMAKE_COMMAND}" "-DSERVER=${linux}" "-DLINUX_CLIENT=${linux}"
            "-DWINDOWS_CLIENT=${windows}" "-DOUTPUT=${work}/${module}-${number}"
            -P "${PLATFORM}/lib/cmake/Platform/BuildDelivery.cmake"
            OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
        file(GLOB archive "${work}/${module}-${number}/*-delivery.tar.gz")
        extract("${archive}" "${module}-${number}-files" files)
        file(COPY "${files}/" DESTINATION "${delivery}")
    endforeach()
    file(RENAME "${delivery}" "${OUTPUT}/${number}")
    message(STATUS "${OUTPUT}/${number}")
endforeach()
file(REMOVE_RECURSE "${work}")
