cmake_minimum_required(VERSION 3.20)
project(consumer LANGUAGES C)
find_package(rccwbgt 0.1 CONFIG REQUIRED)
enable_testing()
foreach(kind static shared)
    add_executable(consumer_${kind} main.c)
    target_link_libraries(consumer_${kind} PRIVATE rccwbgt::${kind})
    add_test(NAME ${kind} COMMAND consumer_${kind} "${CMAKE_CURRENT_SOURCE_DIR}/../station.csv")
endforeach()
if(WIN32)
    add_custom_command(TARGET consumer_shared POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:rccwbgt::shared> $<TARGET_FILE_DIR:consumer_shared>)
endif()
