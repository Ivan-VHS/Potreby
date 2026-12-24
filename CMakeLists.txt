cmake_minimum_required(VERSION 3.20)

project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)

# Exactly one default product target: the native tactical fighting game.
add_subdirectory(02-Current-Source/v0.4.0)
