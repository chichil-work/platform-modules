# Примеры модулей заказчика. Каждый - самостоятельный проект, как в репозитории заказчика: из этого
# репозитория ему нужны только поставленные модули. Поэтому здесь он не собирается, а проверяется
# тестом: модули ставятся в отдельный каталог, и пример собирается с ними по своей инструкции.
if(BUILD_TESTING)
    set(options "")
    if(googletest_SOURCE_DIR)
        # Уже скачан, второй раз не нужен.
        list(APPEND options "-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=${googletest_SOURCE_DIR}")
    endif()
    add_test(NAME Examples.Acme
        COMMAND "${CMAKE_COMMAND}"
            "-DEXAMPLE=${CMAKE_CURRENT_SOURCE_DIR}/acme"
            "-DMODULES_BUILD=${CMAKE_BINARY_DIR}"
            "-DPLATFORM=${Platform_DIR}"
            "-DGENERATOR=${CMAKE_GENERATOR}"
            "-DCOMPILER=${CMAKE_CXX_COMPILER}"
            "-DBUILD_TYPE=${CMAKE_BUILD_TYPE}"
            "-DCTEST=${CMAKE_CTEST_COMMAND}"
            "-DOPTIONS=${options}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckExample.cmake"
    )
    # Тест с базой запускает сервер, см. add_module_test.
    set_tests_properties(Examples.Acme PROPERTIES
        TIMEOUT 300 PROCESSORS 2 RESOURCE_LOCK platform_catalog)
endif()
