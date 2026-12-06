cmake_minimum_required (VERSION 3.11)

project(MyTinkerServer)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(
  SOURCES
  src/main.cpp
  src/tools.cpp
  src/stats.cpp
  src/stats_manager.cpp
)
include_directories(include)

add_executable(${PROJECT_NAME} ${SOURCES})

# Fetch Crow web framework
include(FetchContent)
FetchContent_Declare(
    crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
)
FetchContent_MakeAvailable(crow)

target_link_libraries(${PROJECT_NAME} PRIVATE Crow::Crow)
