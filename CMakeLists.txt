cmake_minimum_required(VERSION 3.20)
project(texc VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TEXC_ENABLE_SANITIZERS "Enable ASan and UBSan" OFF)

if(TEXC_ENABLE_SANITIZERS)
  if(MSVC)
    message(WARNING "Sanitizers option is primarily supported with GCC/Clang")
  else()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  endif()
endif()

function(texc_apply_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
  if(WIN32)
    target_compile_definitions(${target} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
  endif()
  if(NOT MSVC)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror -pedantic)
  endif()
endfunction()

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

foreach(_gtest_target IN ITEMS gtest gtest_main)
  if(TARGET ${_gtest_target})
    get_target_property(_gtest_includes ${_gtest_target} INTERFACE_INCLUDE_DIRECTORIES)
    if(_gtest_includes)
      set_target_properties(${_gtest_target} PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_gtest_includes}")
    endif()
  endif()
endforeach()

add_library(texc_core STATIC
  src/domain/project.cpp
  src/domain/diagnostic.cpp
  src/domain/toml_parser.cpp
  src/domain/template_engine.cpp
  src/domain/log_parser.cpp
  src/domain/tex_analyzer.cpp
  src/app/create_project.cpp
  src/app/init_project.cpp
  src/app/add_component.cpp
  src/app/manage_component.cpp
  src/app/build_project.cpp
  src/app/clean_project.cpp
  src/app/watch_project.cpp
  src/app/doctor_service.cpp
  src/app/stats_service.cpp
  src/app/open_service.cpp
)
target_include_directories(texc_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
texc_apply_warnings(texc_core)

add_library(texc_adapters STATIC
  src/adapters/outbound/local_fs.cpp
  src/adapters/outbound/subprocess_runner.cpp
  src/adapters/outbound/terminal_console.cpp
  src/adapters/outbound/disk_template_source.cpp
  src/adapters/inbound/cli/cli_app.cpp
  src/adapters/inbound/cli/commands/new_command.cpp
  src/adapters/inbound/cli/commands/init_command.cpp
  src/adapters/inbound/cli/commands/add_command.cpp
  src/adapters/inbound/cli/commands/remove_command.cpp
  src/adapters/inbound/cli/commands/rename_command.cpp
  src/adapters/inbound/cli/commands/build_command.cpp
  src/adapters/inbound/cli/commands/clean_command.cpp
  src/adapters/inbound/cli/commands/watch_command.cpp
  src/adapters/inbound/cli/commands/open_command.cpp
  src/adapters/inbound/cli/commands/utility_commands.cpp
)
target_include_directories(texc_adapters PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(texc_adapters PUBLIC texc_core)
texc_apply_warnings(texc_adapters)

add_executable(texc src/main.cpp)
target_link_libraries(texc PRIVATE texc_adapters texc_core)
texc_apply_warnings(texc)

enable_testing()
add_executable(texc_tests
  tests/unit/smoke_test.cpp
  tests/unit/domain_project_test.cpp
  tests/unit/in_memory_fs_test.cpp
  tests/unit/fake_process_runner_test.cpp
  tests/unit/fake_ports_test.cpp
  tests/unit/toml_parser_test.cpp
  tests/unit/template_engine_test.cpp
  tests/unit/log_parser_test.cpp
  tests/unit/tex_analyzer_test.cpp
  tests/unit/disk_template_source_test.cpp
  tests/unit/create_project_service_test.cpp
  tests/unit/init_project_service_test.cpp
  tests/unit/add_component_service_test.cpp
  tests/unit/manage_component_service_test.cpp
  tests/unit/build_project_service_test.cpp
  tests/unit/clean_project_service_test.cpp
  tests/unit/watch_project_service_test.cpp
  tests/unit/doctor_service_test.cpp
  tests/unit/stats_service_test.cpp
  tests/unit/open_service_test.cpp
  tests/unit/cli_app_test.cpp
  tests/unit/new_init_command_test.cpp
  tests/unit/add_command_test.cpp
  tests/unit/remove_rename_command_test.cpp
  tests/unit/build_clean_command_test.cpp
  tests/unit/watch_open_command_test.cpp
  tests/unit/utility_commands_test.cpp
  tests/integration/local_fs_test.cpp
  tests/integration/subprocess_runner_test.cpp
  tests/integration/cli_e2e_test.cpp
)
target_link_libraries(texc_tests PRIVATE texc_adapters texc_core GTest::gtest_main)
target_include_directories(texc_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(texc_tests PRIVATE TEXC_BIN="$<TARGET_FILE:texc>")
add_dependencies(texc_tests texc)
texc_apply_warnings(texc_tests)
include(GoogleTest)
gtest_discover_tests(texc_tests)
