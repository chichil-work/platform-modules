# Каждый подкаталог со своим CMakeLists.txt - модуль (D-058): новый модуль этот файл не правит.
file(GLOB children LIST_DIRECTORIES true CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*")
list(SORT children)
foreach(child IN LISTS children)
    if(EXISTS "${child}/CMakeLists.txt")
        add_subdirectory("${child}")
    endif()
endforeach()
