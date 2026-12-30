cmake_minimum_required(VERSION 3.20)
project(sparke_kinematics LANGUAGES CXX)

find_package(Eigen3 3.3 REQUIRED NO_MODULE)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib")

add_library(base_transformations src/base_transformations.cpp)
add_library(leg_transformations src/leg_transformations.cpp)
add_library(sparke_leg_IK src/sparke_leg_IK.cpp)
add_library(sparke_base_IK src/sparke_base_IK.cpp)

foreach(target IN ITEMS base_transformations leg_transformations sparke_leg_IK sparke_base_IK)
    target_compile_features(${target} PUBLIC cxx_std_11)
    target_include_directories(${target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
endforeach()

target_link_libraries(base_transformations PUBLIC Eigen3::Eigen)
target_link_libraries(leg_transformations PUBLIC Eigen3::Eigen)
target_link_libraries(sparke_leg_IK PUBLIC base_transformations leg_transformations)
target_link_libraries(sparke_base_IK PUBLIC sparke_leg_IK)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_kinematics tests/cpp/test_kinematics.cpp)
    target_link_libraries(test_kinematics PRIVATE sparke_base_IK)
    add_test(NAME kinematics COMMAND test_kinematics "${CMAKE_CURRENT_SOURCE_DIR}/tests/kinematics_cases.csv")
endif()
