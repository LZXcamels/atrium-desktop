cmake_minimum_required(VERSION 3.25)
project(atrium_native VERSION 3.1.0 LANGUAGES CXX RC)
option(ATRIUM_DEVELOPMENT "Run without changing installed-app registration or Windows startup" ON)
option(ATRIUM_ASAN "Build with AddressSanitizer" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static CRT: the core starts even if no runtime is installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/utf-8;/DUNICODE;/D_UNICODE>")
# Release keeps its symbols (a .pdb beside the .exe, not shipped), so a hang or a crash can be
# read; the optimisations are the same.
add_compile_options("$<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release>>:/Zi>")
if(ATRIUM_ASAN)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/fsanitize=address>")
    add_link_options("$<$<CONFIG:Release>:/DEBUG;/INCREMENTAL:NO;/OPT:NOICF>")
else()
    add_link_options("$<$<CONFIG:Release>:/DEBUG;/OPT:REF;/OPT:ICF>")
endif()

add_subdirectory(core)

add_library(atrium_group_dividers MODULE plugins/GroupDividers/group_dividers.cpp)
target_link_libraries(atrium_group_dividers PRIVATE advapi32)
target_compile_definitions(atrium_group_dividers PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
set_target_properties(atrium_group_dividers PROPERTIES OUTPUT_NAME "Atrium.GroupDividers"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>/Plugins"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>/Plugins")
add_custom_command(TARGET atrium_group_dividers POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/plugins/GroupDividers/GroupDividers.txt"
        "$<TARGET_FILE_DIR:atrium_group_dividers>/GroupDividers.txt" VERBATIM)

option(ATRIUM_BUILD_TESTS "Build native regression checks" OFF)
if(ATRIUM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
