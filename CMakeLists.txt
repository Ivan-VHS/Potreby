cmake_minimum_required(VERSION 3.20)

project(Potreby
    VERSION 0.4.0
    DESCRIPTION "Potreby — native tactical fighting game"
    LANGUAGES CXX
)

include(CTest)

# The v0.4.0 C++20 host is the single active native game.
# Historical prototypes remain source/reference material and are not built as
# additional default products.
add_subdirectory(src/02-Current-Source/v0.4.0)
