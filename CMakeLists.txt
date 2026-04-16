cmake_minimum_required(VERSION 3.30)

project(vvulkan)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_EXTENSIONS ON)

set(CMAKE_COLOR_DIAGNOSTICS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


option(ENABLE_ADDRESS_SANITIZER "Enable the address sanitizer" FALSE)
option(ENABLE_UB_SANITIZER "Enable the Undefined Behaviour sanitizer" FALSE)


include(FetchContent)
find_package(SDL3 REQUIRED)
find_package(fmt)
find_package(Boost REQUIRED)
find_package(Vulkan REQUIRED)
FetchContent_Declare(quill GIT_REPOSITORY https://github.com/odygrd/quill GIT_TAG refs/tags/v10.1.0)
FetchContent_MakeAvailable(quill)
FetchContent_Declare(Catch2 GIT_REPOSITORY https://github.com/catchorg/Catch2.git GIT_TAG refs/tags/v3.4.0)
FetchContent_MakeAvailable(Catch2)
# FetchContent_Declare(backward GIT_REPOSITORY https://github.com/bombela/backward-cpp GIT_TAG master SYSTEM)
# FetchContent_MakeAvailable(backward)
FetchContent_Declare(cpptrace GIT_REPOSITORY https://github.com/jeremy-rifkin/cpptrace.git GIT_TAG v1.0.4)
FetchContent_MakeAvailable(cpptrace)
FetchContent_Declare(volk GIT_REPOSITORY https://github.com/zeux/volk GIT_TAG 1.4.304)
FetchContent_MakeAvailable(volk)
FetchContent_Declare(VMA GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator)
FetchContent_MakeAvailable(VMA)

FetchContent_Declare(entt GIT_REPOSITORY https://github.com/skypjack/entt GIT_TAG v3.16.0)
FetchContent_MakeAvailable(entt)

FetchContent_Declare(sol2 GIT_REPOSITORY https://github.com/ThePhD/sol2 GIT_TAG develop)
FetchContent_MakeAvailable(sol2)

set(CXX_SOURCES 
  src/defs.h
  src/app/app.h
  src/app/app.cpp
  src/gpu/context.cpp
  src/gpu/context.h
  src/gpu/utils.h
  src/system/window.h
  src/utils/error_utils.h
  src/utils/error_utils.cpp
  )

set(CXX_INCLUDE_DIRS
  src/
  )

set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g3 -ggdb3")

set(DIRECTORIES_TO_INCLUDE
  ${SDL3_INCLUDE_DIRS}
  ${Boost_INCLUDE_DIRS}
  #${Vulkan_INCLUDE_DIRS}
  Vulkan::Headers
)

set(LIBRARIES_TO_LINK
  quill::quill
  ${SDL3_LIBRARIES}
  fmt::fmt
  ${CMAKE_DL_LIBS}
  ${Boost_LIBRARY_DIRS}
  # Backward::Interface
  cpptrace::cpptrace
  #${VULKAN_LIBRARIES}
  #Vulkan::Vulkan  # We are using Volk
  volk::volk
  # stdc++_libbacktrace
  EnTT::EnTT
  sol2::sol2
  GPUOpen::VulkanMemoryAllocator
)

set(EXECUTABLE_NAME vk)
add_executable(${EXECUTABLE_NAME} ${CXX_SOURCES} src/main.cpp)
target_include_directories(${EXECUTABLE_NAME} PUBLIC ${CXX_INCLUDE_DIRS})
target_include_directories(${EXECUTABLE_NAME} PUBLIC ${DIRECTORIES_TO_INCLUDE})

target_link_libraries(${EXECUTABLE_NAME} PUBLIC ${LIBRARIES_TO_LINK} )
target_compile_options(${EXECUTABLE_NAME} PUBLIC -Wall -Wextra -Wno-missing-designated-field-initializers -Wno-nullability-completeness)
if(ENABLE_ADDRESS_SANITIZER)
  target_compile_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=address)
  target_link_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=address)
endif()
if(ENABLE_UB_SANITIZER)
  target_compile_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=undefined)
  target_link_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=undefined)
endif()

add_custom_target(run ${EXECUTABLE_NAME})


# Tests
set(TEST_EXEC_NAME vktest)
add_executable(${TEST_EXEC_NAME} ${CXX_SOURCES} src/test.cpp)
target_link_libraries(${TEST_EXEC_NAME} PRIVATE Catch2::Catch2WithMain)
target_include_directories(${TEST_EXEC_NAME} PUBLIC ${CXX_INCLUDE_DIRS})
target_include_directories(${TEST_EXEC_NAME} PUBLIC ${DIRECTORIES_TO_INCLUDE})
target_link_libraries(${TEST_EXEC_NAME} PUBLIC ${LIBRARIES_TO_LINK})
target_compile_options(${TEST_EXEC_NAME} PUBLIC -Wall -Wextra -Wno-missing-designated-field-initializers -Wno-nullability-completeness)
if(ENABLE_ADDRESS_SANITIZER)
  target_compile_options(${TEST_EXEC_NAME} PRIVATE -fsanitize=address)
  target_link_options(${TEST_EXEC_NAME} PRIVATE -fsanitize=address)
endif()
if(ENABLE_UB_SANITIZER)
  target_compile_options(${TEST_EXEC_NAME} PRIVATE -fsanitize=undefined)
  target_link_options(${TEST_EXEC_NAME} PRIVATE -fsanitize=undefined)
endif()

# add_custom_target(test ${TEST_EXEC_NAME})
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(CTest)
include(Catch)
catch_discover_tests(${TEST_EXEC_NAME})
