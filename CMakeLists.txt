cmake_minimum_required(VERSION 3.20)
project(hmc_mac LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("int main() { __int128 n = 1; static_assert(sizeof(n) == 16); return int(n - 1); }" HAVE_INT128)
if(NOT HAVE_INT128)
  message(FATAL_ERROR "The arithmetic reference requires signed __int128 support.")
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options(-Wall -Wextra)
endif()
include(CTest)
add_library(arithmetic_reference reference/arithmetic_reference.cpp)
target_include_directories(arithmetic_reference PUBLIC reference)
add_library(single_vault
  model/scripted_memory.cpp
  model/supply.cpp
  model/mac.cpp
  model/system.cpp
  model/single_vault.cpp
  model/pairing_vault.cpp
  model/address_mapping.cpp)
target_include_directories(single_vault PUBLIC model)
if(BUILD_TESTING)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_executable(test_arithmetic_reference tests/test_arithmetic_reference.cpp)
  target_link_libraries(test_arithmetic_reference PRIVATE arithmetic_reference)
  add_test(NAME directed COMMAND test_arithmetic_reference)
  add_test(NAME python_oracle COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/python_oracle.py" $<TARGET_FILE:test_arithmetic_reference>)

  add_executable(test_single_vault tests/test_single_vault.cpp)
  target_link_libraries(test_single_vault PRIVATE single_vault)
  add_test(NAME single_vault COMMAND test_single_vault)

  add_executable(test_operand_pairing tests/test_operand_pairing.cpp)
  target_link_libraries(test_operand_pairing PRIVATE single_vault)
  add_test(NAME operand_pairing COMMAND test_operand_pairing)

  add_executable(test_address_mapping tests/test_address_mapping.cpp)
  target_link_libraries(test_address_mapping PRIVATE single_vault)
  add_test(NAME address_mapping COMMAND test_address_mapping)

  add_executable(test_cycle_model tests/test_cycle_model.cpp)
  target_link_libraries(test_cycle_model PRIVATE single_vault arithmetic_reference)
  add_test(NAME cycle_model COMMAND test_cycle_model)
endif()

add_executable(hmc_bench scripts/benchmark.cpp)
target_link_libraries(hmc_bench PRIVATE single_vault arithmetic_reference)

if(BUILD_TESTING)
  add_executable(legacy_trace tests/legacy_trace.cpp)
  target_link_libraries(legacy_trace PRIVATE single_vault)
  add_test(NAME legacy_compare COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/legacy_compare.py" $<TARGET_FILE:legacy_trace> "${CMAKE_CXX_COMPILER}" "${CMAKE_OSX_SYSROOT}")
  add_test(NAME metrics COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/smoke.py" $<TARGET_FILE:hmc_bench>)
  add_executable(integrated_batch tests/integrated_batch.cpp)
  target_link_libraries(integrated_batch PRIVATE single_vault arithmetic_reference)
  add_test(NAME integrated_python COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/python_oracle.py" $<TARGET_FILE:integrated_batch>)
endif()
