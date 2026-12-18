cmake_minimum_required(VERSION 3.24)

project(theconquerors_reversal
    VERSION 0.1.0
    DESCRIPTION "Evidence-driven Age of Empires II: The Conquerors reconstruction workspace"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 99)
set(C_STANDARD_REQUIRED ON)

option(AOE2_BUILD_NATIVE_TESTS "Compile recovered and PC-native test translation units." ON)

set(AOE2_RETAIL_LOADER
    "${CMAKE_CURRENT_SOURCE_DIR}/orig/AGE2_X1_1_0C_EN/age2_x1.exe")
set(AOE2_RETAIL_PROTECTED_IMAGE
    "${CMAKE_CURRENT_SOURCE_DIR}/orig/AGE2_X1_1_0C_EN/age2_x1.icd")
set(AOE2_UNWRAPPED_IMAGE
    "${CMAKE_CURRENT_SOURCE_DIR}/orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe")

foreach(required_binary IN ITEMS
        AOE2_RETAIL_LOADER
        AOE2_RETAIL_PROTECTED_IMAGE
        AOE2_UNWRAPPED_IMAGE)
    if(NOT EXISTS "${${required_binary}}")
        message(FATAL_ERROR
            "Required local 1.0c binary is missing: ${${required_binary}}. "
            "Run tools/restore_originals.ps1 or place the three files under "
            "orig/AGE2_X1_1_0C_EN.")
    endif()
endforeach()

enable_testing()

set(PC_PROMOTED_SOURCES)
file(GLOB_RECURSE pc_promoted_candidates CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/*.cpp")
foreach(candidate IN LISTS pc_promoted_candidates)
    cmake_path(GET candidate FILENAME candidate_filename)
    if(candidate_filename MATCHES "_test\.cpp$")
        continue()
    endif()
    list(APPEND PC_PROMOTED_SOURCES "${candidate}")
endforeach()
if(NOT PC_PROMOTED_SOURCES)
    message(FATAL_ERROR "No promoted PC-native sources were found under src/pc.")
endif()
list(SORT PC_PROMOTED_SOURCES)
list(LENGTH PC_PROMOTED_SOURCES PC_PROMOTED_SOURCE_COUNT)
message(STATUS "Promoted PC-native source translation units: ${PC_PROMOTED_SOURCE_COUNT}")

set(PC_SOURCE_GROUPS
    ai
    app
    core
    engine
    pc
    network
    render
    trade
    ui
    unit
    zone)

set(PRODUCTION_SOURCES)
set(TEST_SOURCES)
foreach(group IN LISTS PC_SOURCE_GROUPS)
    file(GLOB_RECURSE group_sources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/${group}/*.cpp")
    if(NOT group_sources)
        message(FATAL_ERROR "No C++ sources found for reconstruction group ${group}.")
    endif()
    foreach(source IN LISTS group_sources)
        cmake_path(GET source FILENAME filename)
        if(filename MATCHES "_(test|support|fixture)\\.cpp$")
            list(APPEND TEST_SOURCES "${source}")
        else()
            list(APPEND PRODUCTION_SOURCES "${source}")
        endif()
    endforeach()
endforeach()

list(REMOVE_DUPLICATES PRODUCTION_SOURCES)
list(REMOVE_DUPLICATES TEST_SOURCES)
list(LENGTH PRODUCTION_SOURCES PRODUCTION_SOURCE_COUNT)
list(LENGTH TEST_SOURCES TEST_SOURCE_COUNT)
message(STATUS "PC production source translation units: ${PRODUCTION_SOURCE_COUNT}")
message(STATUS "Recovered and PC-native test translation units: ${TEST_SOURCE_COUNT}")

function(configure_reconstruction_target target)
    target_include_directories("${target}"
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/native"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/ai"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/app"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/engine"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/kcet"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/msl"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/network"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/overlays"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/render"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/trade"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/ui"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/unit"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/zone")

    target_compile_definitions("${target}" PRIVATE
        AOE2_TARGET_PC=1
        AOE2_SOURCE_BASE=0x00400000
        AOE2_TEXT_BASE=0x00401000)

    if(MSVC)
        target_compile_options("${target}" PRIVATE
            "/FI${CMAKE_CURRENT_SOURCE_DIR}/include/reconstruction_compat.h"
            "/W3"
            "/Zc:__cplusplus"
            "/permissive-"
            "/wd4068" "/wd4100" "/wd4189" "/wd4505" "/wd4996")
    else()
        target_compile_options("${target}" PRIVATE
            "-Wno-unknown-pragmas"
            "-Wno-unused-parameter"
            "-Wno-unused-variable")
    endif()
endfunction()

add_library(aoe2_generic_reconstruction STATIC ${PRODUCTION_SOURCES})
configure_reconstruction_target(aoe2_generic_reconstruction)

add_library(aoe2_pc_promoted STATIC ${PC_PROMOTED_SOURCES})
configure_reconstruction_target(aoe2_pc_promoted)

add_executable(aoe2_pc_ai_object_identity_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ai/pc_ai_object_identity_test.cpp")
configure_reconstruction_target(aoe2_pc_ai_object_identity_test)
target_link_libraries(aoe2_pc_ai_object_identity_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_ai_object_identity_tests COMMAND aoe2_pc_ai_object_identity_test)
add_executable(aoe2_pc_conai_object_helpers_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ai/pc_conai_object_helpers_test.cpp")
configure_reconstruction_target(aoe2_pc_conai_object_helpers_test)
target_link_libraries(aoe2_pc_conai_object_helpers_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_conai_object_helpers_tests COMMAND aoe2_pc_conai_object_helpers_test)
add_executable(aoe2_pc_conai_component_serialize_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ai/pc_conai_component_serialize_test.cpp")
configure_reconstruction_target(aoe2_pc_conai_component_serialize_test)
target_link_libraries(aoe2_pc_conai_component_serialize_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_conai_component_serialize_tests COMMAND aoe2_pc_conai_component_serialize_test)
add_executable(aoe2_pc_conai_plan_helpers_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ai/pc_conai_plan_helpers_test.cpp")
configure_reconstruction_target(aoe2_pc_conai_plan_helpers_test)
target_link_libraries(aoe2_pc_conai_plan_helpers_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_conai_plan_helpers_tests COMMAND aoe2_pc_conai_plan_helpers_test)
add_executable(aoe2_pc_conai_query_methods_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ai/pc_conai_query_methods_test.cpp")
configure_reconstruction_target(aoe2_pc_conai_query_methods_test)
target_link_libraries(aoe2_pc_conai_query_methods_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_conai_query_methods_tests COMMAND aoe2_pc_conai_query_methods_test)
add_executable(aoe2_pc_conai_plan_loader_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ai/pc_conai_plan_loader_test.cpp")
configure_reconstruction_target(aoe2_pc_conai_plan_loader_test)
target_link_libraries(aoe2_pc_conai_plan_loader_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_conai_plan_loader_tests COMMAND aoe2_pc_conai_plan_loader_test)
add_executable(aoe2_pc_conai_position_lookup_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ai/pc_conai_position_lookup_test.cpp")
configure_reconstruction_target(aoe2_pc_conai_position_lookup_test)
target_link_libraries(aoe2_pc_conai_position_lookup_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_conai_position_lookup_tests COMMAND aoe2_pc_conai_position_lookup_test)
add_executable(aoe2_pc_build_ai_constructors_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ai/pc_build_ai_constructors_test.cpp")
configure_reconstruction_target(aoe2_pc_build_ai_constructors_test)
target_link_libraries(aoe2_pc_build_ai_constructors_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_build_ai_constructors_tests COMMAND aoe2_pc_build_ai_constructors_test)
add_executable(aoe2_pc_sub_list_lifecycle_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_lifecycle_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_lifecycle_test)
target_link_libraries(aoe2_pc_sub_list_lifecycle_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_lifecycle_tests COMMAND aoe2_pc_sub_list_lifecycle_test)
add_executable(aoe2_pc_sub_list_collection_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_collection_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_collection_test)
target_link_libraries(aoe2_pc_sub_list_collection_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_collection_tests COMMAND aoe2_pc_sub_list_collection_test)
add_executable(aoe2_pc_sub_list_targets_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_targets_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_targets_test)
target_link_libraries(aoe2_pc_sub_list_targets_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_targets_tests COMMAND aoe2_pc_sub_list_targets_test)
add_executable(aoe2_pc_sub_list_master_notification_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_master_notification_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_master_notification_test)
target_link_libraries(aoe2_pc_sub_list_master_notification_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_master_notification_tests COMMAND aoe2_pc_sub_list_master_notification_test)
add_executable(aoe2_pc_sub_list_action_name_accessors_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_action_name_accessors_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_action_name_accessors_test)
target_link_libraries(aoe2_pc_sub_list_action_name_accessors_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_action_name_accessors_tests COMMAND aoe2_pc_sub_list_action_name_accessors_test)
add_executable(aoe2_pc_sub_list_target_resolvers_constructors_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_target_resolvers_constructors_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_target_resolvers_constructors_test)
target_link_libraries(aoe2_pc_sub_list_target_resolvers_constructors_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_target_resolvers_constructors_tests COMMAND aoe2_pc_sub_list_target_resolvers_constructors_test)
add_executable(aoe2_pc_sub_list_move_wait_selector_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_move_wait_selector_005fe280_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_move_wait_selector_test)
target_link_libraries(aoe2_pc_sub_list_move_wait_selector_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_move_wait_selector_tests COMMAND aoe2_pc_sub_list_move_wait_selector_test)
add_executable(aoe2_pc_sub_list_action_setter_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_action_setter_005fe2d0_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_action_setter_test)
target_link_libraries(aoe2_pc_sub_list_action_setter_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_action_setter_tests COMMAND aoe2_pc_sub_list_action_setter_test)
add_executable(aoe2_pc_sub_list_action_processor_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_sub_list_action_processor_005fe480_test.cpp")
configure_reconstruction_target(aoe2_pc_sub_list_action_processor_test)
target_link_libraries(aoe2_pc_sub_list_action_processor_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_sub_list_action_processor_tests COMMAND aoe2_pc_sub_list_action_processor_test)
add_executable(aoe2_pc_render_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_render_test.cpp")
configure_reconstruction_target(aoe2_pc_render_test)
target_link_libraries(aoe2_pc_render_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_render_tests COMMAND aoe2_pc_render_test)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/pc-loader-test")
add_executable(aoe2_pc_loader_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_loader_test.cpp")
configure_reconstruction_target(aoe2_pc_loader_test)
target_link_libraries(aoe2_pc_loader_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_loader_tests COMMAND aoe2_pc_loader_test)
set_tests_properties(aoe2_pc_loader_tests PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/pc-loader-test")

add_executable(aoe2_pc_loader_retail_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_loader_retail_test.cpp")
configure_reconstruction_target(aoe2_pc_loader_retail_test)
target_link_libraries(aoe2_pc_loader_retail_test PRIVATE aoe2_pc_promoted)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/pc-edge-loader-test")
add_executable(aoe2_pc_edge_loader_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_edge_loader_test.cpp")
configure_reconstruction_target(aoe2_pc_edge_loader_test)
target_link_libraries(aoe2_pc_edge_loader_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_edge_loader_tests COMMAND aoe2_pc_edge_loader_test)
set_tests_properties(aoe2_pc_edge_loader_tests PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/pc-edge-loader-test")

add_executable(aoe2_pc_cleanup_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_cleanup_test.cpp")
configure_reconstruction_target(aoe2_pc_cleanup_test)
target_link_libraries(aoe2_pc_cleanup_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_cleanup_tests COMMAND aoe2_pc_cleanup_test)

add_executable(aoe2_pc_dynamic_slp_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_dynamic_slp_test.cpp")
configure_reconstruction_target(aoe2_pc_dynamic_slp_test)
target_link_libraries(aoe2_pc_dynamic_slp_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_dynamic_slp_tests COMMAND aoe2_pc_dynamic_slp_test)

add_executable(aoe2_pc_dynamic_slp_destructor_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_dynamic_slp_destructor_test.cpp")
configure_reconstruction_target(aoe2_pc_dynamic_slp_destructor_test)
target_link_libraries(aoe2_pc_dynamic_slp_destructor_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_dynamic_slp_destructor_tests COMMAND aoe2_pc_dynamic_slp_destructor_test)

add_executable(aoe2_pc_memory_helper_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/memory/pc_memory_helper_test.cpp")
configure_reconstruction_target(aoe2_pc_memory_helper_test)
target_link_libraries(aoe2_pc_memory_helper_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_memory_helper_tests COMMAND aoe2_pc_memory_helper_test)

add_executable(aoe2_pc_render_manager_destroy_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_render_manager_destroy_test.cpp")
configure_reconstruction_target(aoe2_pc_render_manager_destroy_test)
target_link_libraries(aoe2_pc_render_manager_destroy_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_render_manager_destroy_tests COMMAND aoe2_pc_render_manager_destroy_test)

add_executable(aoe2_pc_game_world_accessors_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/core/pc_game_world_accessors_test.cpp")
configure_reconstruction_target(aoe2_pc_game_world_accessors_test)
target_link_libraries(aoe2_pc_game_world_accessors_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_game_world_accessors_tests COMMAND aoe2_pc_game_world_accessors_test)

add_executable(aoe2_pc_shared_base_registry_transition_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/render/pc_shared_base_registry_transition_test.cpp")
configure_reconstruction_target(aoe2_pc_shared_base_registry_transition_test)
target_link_libraries(aoe2_pc_shared_base_registry_transition_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_shared_base_registry_transition_tests COMMAND aoe2_pc_shared_base_registry_transition_test)
add_executable(aoe2_pc_one_button_tech_tree_command_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ui/pc_one_button_tech_tree_command_test.cpp")
configure_reconstruction_target(aoe2_pc_one_button_tech_tree_command_test)
target_link_libraries(aoe2_pc_one_button_tech_tree_command_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_one_button_tech_tree_command_tests COMMAND aoe2_pc_one_button_tech_tree_command_test)
add_executable(aoe2_pc_one_button_tech_tree_state_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/ui/pc_one_button_tech_tree_state_test.cpp")
configure_reconstruction_target(aoe2_pc_one_button_tech_tree_state_test)
target_link_libraries(aoe2_pc_one_button_tech_tree_state_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_one_button_tech_tree_state_tests COMMAND aoe2_pc_one_button_tech_tree_state_test)
add_executable(aoe2_pc_game_session_performance_test
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/performance/pc_game_session_performance_test.cpp")
configure_reconstruction_target(aoe2_pc_game_session_performance_test)
target_link_libraries(aoe2_pc_game_session_performance_test PRIVATE aoe2_pc_promoted)
add_test(NAME aoe2_pc_game_session_performance_tests COMMAND aoe2_pc_game_session_performance_test)

if(AOE2_BUILD_NATIVE_TESTS AND TEST_SOURCES)
    add_library(aoe2_native_test_corpus OBJECT ${TEST_SOURCES})
    configure_reconstruction_target(aoe2_native_test_corpus)
endif()

find_package(Python3 COMPONENTS Interpreter REQUIRED)

add_custom_target(pc_reference_verification
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_pc_references.py"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Verifying the pinned local PC reference binaries"
    VERBATIM)
add_custom_target(pc_inventory
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/pc_inventory.py"
        "${AOE2_UNWRAPPED_IMAGE}"
        "--output-dir" "${CMAKE_CURRENT_BINARY_DIR}/pc-inventory"
    BYPRODUCTS
        "${CMAKE_CURRENT_BINARY_DIR}/pc-inventory/manifest.json"
        "${CMAKE_CURRENT_BINARY_DIR}/pc-inventory/semantic_anchors.json"
        "${CMAKE_CURRENT_BINARY_DIR}/pc-inventory/functions.csv"
        "${CMAKE_CURRENT_BINARY_DIR}/pc-inventory/strings.csv"
        "${CMAKE_CURRENT_BINARY_DIR}/pc-inventory/imports.json"
    COMMENT "Generating the PC image inventory"
    VERBATIM)
