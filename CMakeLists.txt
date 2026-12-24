cmake_minimum_required(VERSION 3.20)

project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)

# Exactly one default product target: the native tactical fighting game.
add_subdirectory(02-Current-Source/v0.4.0)

# Keep CPack at the repository root so "cmake --build build --target package"
# is always available from the documented top-level build directory.
set(CPACK_PACKAGE_NAME "Potreby")
set(CPACK_PACKAGE_VENDOR "Ivan-VHS")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Potreby native tactical fighting game")
set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_GENERATOR "TGZ")
include(CPack)
