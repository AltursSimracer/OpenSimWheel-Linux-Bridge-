cmake_minimum_required(VERSION 3.20)
project(OpenSimWheel VERSION 1.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glfw3 QUIET)
if(NOT glfw3_FOUND)
    include(FetchContent)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
    )
    FetchContent_MakeAvailable(glfw)
endif()

file(GLOB_RECURSE OSW_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp"
)

file(GLOB_RECURSE OSW_BRIDGE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/bridges/*.cpp"
)

add_library(osw_core STATIC ${OSW_CORE_SOURCES} ${OSW_BRIDGE_SOURCES})
target_include_directories(osw_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(osw_core PUBLIC Threads::Threads)
if(WIN32)
    target_link_libraries(osw_core PUBLIC ws2_32 hid setupapi)
    target_compile_definitions(osw_core PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
endif()

file(GLOB OSW_IMGUI_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.cpp"
)

add_executable(opensimwheel_hub "${CMAKE_CURRENT_SOURCE_DIR}/src/main_hub.cpp" ${OSW_IMGUI_SOURCES})
target_include_directories(opensimwheel_hub PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
target_link_libraries(opensimwheel_hub PRIVATE osw_core glfw OpenGL::GL)

file(COPY
    "${CMAKE_CURRENT_SOURCE_DIR}/../config.ini"
    "${CMAKE_CURRENT_SOURCE_DIR}/../osw_bridge.ini"
    "${CMAKE_CURRENT_SOURCE_DIR}/../web"
    DESTINATION "${CMAKE_CURRENT_BINARY_DIR}"
)

enable_testing()
add_executable(test_osw "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_osw.cpp")
target_link_libraries(test_osw PRIVATE osw_core)
add_test(NAME OswUnitTests COMMAND test_osw)


