cmake_minimum_required(VERSION 3.20)
project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)
add_subdirectory(02-Current-Source/v0.4.0)

# Keep the release contract inside the normal CTest graph. Python remains an
# optional developer dependency, but CI installs it and therefore cannot skip
# the release-quality suite.
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(
            NAME potreby.release-quality
            COMMAND ${Python3_EXECUTABLE} -m unittest discover
                    -s tests -p test_release_quality.py -v
        )
        set_tests_properties(potreby.release-quality PROPERTIES
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        )
    endif()
endif()

set(CPACK_PACKAGE_NAME "Potreby")
set(CPACK_PACKAGE_VENDOR "Ivan-VHS")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Potreby native tactical fighting game")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
    set(POTREBY_PACKAGE_ARCH "x86_64")
else()
    set(POTREBY_PACKAGE_ARCH "${CMAKE_SYSTEM_PROCESSOR}")
endif()
set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${POTREBY_PACKAGE_ARCH}")
set(CPACK_GENERATOR "TGZ")
# Keep the package layout compatible with the installer: bin/ and share/ at
# the archive root, without CPack's default Potreby-<version>-... wrapper.
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY FALSE)
set(CPACK_PACKAGING_INSTALL_PREFIX "/")
include(CPack)
