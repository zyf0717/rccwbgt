cmake_minimum_required(VERSION 3.20)
project(rccwbgt VERSION 0.1.1 LANGUAGES C)

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

function(rccwbgt_configure_target target)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
        C_VISIBILITY_PRESET hidden)
    target_include_directories(${target} PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    if(NOT WIN32 OR MINGW)
        target_link_libraries(${target} PRIVATE m)
    endif()
endfunction()

add_library(rccwbgt_shared SHARED src/rccwbgt.c)
rccwbgt_configure_target(rccwbgt_shared)
target_compile_definitions(rccwbgt_shared PRIVATE RCCWBGT_BUILD_DLL)
set_target_properties(rccwbgt_shared PROPERTIES
    OUTPUT_NAME rccwbgt EXPORT_NAME shared SOVERSION 1 VERSION ${PROJECT_VERSION})

add_library(rccwbgt_static STATIC src/rccwbgt.c)
rccwbgt_configure_target(rccwbgt_static)
set_target_properties(rccwbgt_static PROPERTIES OUTPUT_NAME rccwbgt EXPORT_NAME static)
if(WIN32)
    set_target_properties(rccwbgt_static PROPERTIES OUTPUT_NAME rccwbgt_static)
endif()

add_library(rccwbgt::shared ALIAS rccwbgt_shared)
add_library(rccwbgt::static ALIAS rccwbgt_static)

set(rccwbgt_cmake_dir ${CMAKE_INSTALL_LIBDIR}/cmake/rccwbgt)
install(TARGETS rccwbgt_shared rccwbgt_static EXPORT rccwbgtTargets)
install(FILES include/rccwbgt.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/rccwbgt)
install(EXPORT rccwbgtTargets NAMESPACE rccwbgt:: DESTINATION ${rccwbgt_cmake_dir})
configure_package_config_file(cmake/rccwbgtConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/rccwbgtConfig.cmake
    INSTALL_DESTINATION ${rccwbgt_cmake_dir})
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/rccwbgtConfigVersion.cmake
    COMPATIBILITY SameMinorVersion)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/rccwbgtConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/rccwbgtConfigVersion.cmake
    DESTINATION ${rccwbgt_cmake_dir})

set(rccwbgt_private_libs "-lm")
if(WIN32 AND NOT MINGW)
    set(rccwbgt_private_libs "")
endif()
file(RELATIVE_PATH rccwbgt_pc_prefix "${CMAKE_INSTALL_FULL_LIBDIR}/pkgconfig"
    "${CMAKE_INSTALL_PREFIX}")
configure_file(cmake/rccwbgt.pc.in rccwbgt.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/rccwbgt.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)

# The Python wheel only needs the real shared library under a stable filename.
install(FILES $<TARGET_FILE:rccwbgt_shared> DESTINATION rccwbgt
    RENAME $<TARGET_FILE_PREFIX:rccwbgt_shared>rccwbgt$<TARGET_FILE_SUFFIX:rccwbgt_shared>
    COMPONENT python EXCLUDE_FROM_ALL)

if(BUILD_TESTING)
    find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
    add_executable(rccwbgt_test tests/test_model.c)
    target_include_directories(rccwbgt_test PRIVATE src)
    target_link_libraries(rccwbgt_test PRIVATE rccwbgt::static)
    rccwbgt_configure_target(rccwbgt_test)
    add_test(NAME model COMMAND rccwbgt_test)
    set(appendix_b_csv "${CMAKE_CURRENT_BINARY_DIR}/appendix_b.csv")
    add_test(NAME generate_appendix_b COMMAND Python3::Interpreter
        "${PROJECT_SOURCE_DIR}/tests/generate_appendix_b.py" "${appendix_b_csv}")
    set_tests_properties(generate_appendix_b PROPERTIES FIXTURES_SETUP appendix_b_data)
    add_test(NAME appendix_b COMMAND rccwbgt_test "${appendix_b_csv}")
    set_tests_properties(appendix_b PROPERTIES FIXTURES_REQUIRED appendix_b_data)

    add_executable(rccwbgt_station_test tests/consumer/main.c)
    target_link_libraries(rccwbgt_station_test PRIVATE rccwbgt::static)
    rccwbgt_configure_target(rccwbgt_station_test)
    add_test(NAME stations COMMAND rccwbgt_station_test "${PROJECT_SOURCE_DIR}/tests/station.csv")
endif()
