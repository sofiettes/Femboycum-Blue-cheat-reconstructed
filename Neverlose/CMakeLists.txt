cmake_minimum_required(VERSION 3.24)
project(NeverloseSourceOwned VERSION 0.1.0 LANGUAGES CXX)
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/uniform_random_exp_tables.inc")
  message(WARNING "The proprietary exponent data table is excluded from this release candidate. Full fc_core/DLL builds cannot complete; see BUILDING.md. Independent research/model targets remain available.")
endif()
include(CTest)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(fc_core STATIC src/config.cpp src/core.cpp src/bruteforce.cpp src/records.cpp src/uniform_random.cpp src/uniform_random_exp.cpp)
target_include_directories(fc_core PUBLIC include PRIVATE recovered/ui-controls)
if(MSVC)
  target_compile_options(fc_core PRIVATE /W4 /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_core PRIVATE /arch:SSE2)
  endif()
endif()
add_library(fc_bit_writer STATIC src/bit_writer.cpp)
target_include_directories(fc_bit_writer PUBLIC include)
if(MSVC)
  target_compile_options(fc_bit_writer PRIVATE /W4 /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_bit_writer PRIVATE /arch:SSE2)
  endif()
endif()
# Research components only. Optional authored-target backend is separate from Core/DLL.
add_library(fc_hook_transactions STATIC src/hook_transactions.cpp)
target_include_directories(fc_hook_transactions PUBLIC include)
if(MSVC)
  target_compile_options(fc_hook_transactions PRIVATE /W4 /permissive- /EHsc /Zi)
endif()
add_library(fc_hook_publication STATIC src/hook_publication.cpp)
target_link_libraries(fc_hook_publication PUBLIC fc_hook_transactions)
if(MSVC)
  target_compile_options(fc_hook_publication PRIVATE /W4 /WX /permissive- /EHsc /Zi)
endif()
add_library(fc_shot_feedback STATIC src/shot_feedback.cpp)
target_include_directories(fc_shot_feedback PUBLIC include)
if(MSVC)
  target_compile_options(fc_shot_feedback PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
endif()
add_library(fc_antiaim_veto STATIC src/antiaim_veto.cpp)
target_include_directories(fc_antiaim_veto PUBLIC include)
if(MSVC)
  target_compile_options(fc_antiaim_veto PRIVATE /W4 /WX /permissive- /EHsc /Zi)
endif()
add_library(fc_antiaim_prepare STATIC src/antiaim_prepare.cpp)
target_include_directories(fc_antiaim_prepare PUBLIC include)
if(MSVC)
  target_compile_options(fc_antiaim_prepare PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_antiaim_prepare PRIVATE /arch:SSE2)
  endif()
endif()
add_library(fc_antiaim_nested_prepare STATIC src/antiaim_nested_prepare.cpp)
target_link_libraries(fc_antiaim_nested_prepare PUBLIC fc_antiaim_prepare)
if(MSVC)
  target_compile_options(fc_antiaim_nested_prepare PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_antiaim_nested_prepare PRIVATE /arch:SSE2)
  endif()
endif()
add_library(fc_candidate_geometry STATIC src/candidate_geometry.cpp)
target_include_directories(fc_candidate_geometry PUBLIC include)
if(MSVC)
  target_compile_options(fc_candidate_geometry PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_candidate_geometry PRIVATE /arch:SSE2)
  endif()
endif()
add_library(fc_shot_result_geometry STATIC src/shot_result_geometry.cpp)
target_include_directories(fc_shot_result_geometry PUBLIC include)
if(MSVC)
  target_compile_options(fc_shot_result_geometry PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_shot_result_geometry PRIVATE /arch:SSE2)
  endif()
endif()
add_library(fc_shot_pair_selection STATIC src/shot_pair_selection.cpp)
target_include_directories(fc_shot_pair_selection PUBLIC include)
if(MSVC)
  target_compile_options(fc_shot_pair_selection PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_shot_pair_selection PRIVATE /arch:SSE2)
  endif()
endif()
add_library(fc_candidate_result STATIC src/candidate_result.cpp)
target_include_directories(fc_candidate_result PUBLIC include)
if(MSVC)
  target_compile_options(fc_candidate_result PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_candidate_result PRIVATE /arch:SSE2)
  endif()
endif()
set(FC_ORDINARY_COMPONENTS
  point_scalar
  point_scalar_loss
  point_scalar_target_gate
  point_scalar_exit
  scalar_trace
  point_ray_test
  point_scalar_transform
  point_pose_count
  point_sample_bank
  point_policy_adjust
  point_scale
  point_calculation_gates
  point_calculator
  point_construction
  client_capsule_geometry
  target_feedback_compact
  target_feedback_collection
  target_feedback_reader
  candidate_feedback
  point_worker
  target_selection
  point_worker_probe
  candidate_population
  target_selection_helpers
  candidate_dispatch
  candidate_storage
  candidate_primitive_storage
  candidate_primitive_bank
  candidate_eligibility
  candidate_constructor
  candidate_entry_collection
  candidate_history
  candidate_entry_test
  candidate_entry_state
  candidate_builder
  candidate_settings
  candidate_preparation
  candidate_native_abi
  candidate_context_history_native
  candidate_context_generator
  candidate_context_lookup_native
  candidate_primitive_bank_native
  candidate_native_leaf
  point_scale_native
  candidate_stack_probe_native
  candidate_worker_final_native
)
foreach(component IN LISTS FC_ORDINARY_COMPONENTS)
  add_library(fc_${component} STATIC src/${component}.cpp)
  target_include_directories(fc_${component} PUBLIC include)
  if(MSVC)
    target_compile_options(fc_${component} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_${component} PRIVATE /arch:SSE2)
    endif()
  endif()
endforeach()
target_link_libraries(fc_point_pose_count PUBLIC fc_point_ray_test)
target_link_libraries(fc_point_policy_adjust PUBLIC fc_point_ray_test)
target_link_libraries(fc_point_calculation_gates PUBLIC fc_candidate_geometry)
target_link_libraries(fc_point_calculator PUBLIC fc_point_ray_test)
target_link_libraries(fc_point_construction PUBLIC fc_point_ray_test fc_client_capsule_geometry)
target_link_libraries(fc_target_feedback_reader PUBLIC fc_target_feedback_compact)
target_link_libraries(fc_candidate_feedback PUBLIC fc_target_feedback_reader)
target_link_libraries(fc_point_worker PUBLIC fc_point_scalar_transform fc_point_construction fc_point_calculator fc_candidate_feedback fc_candidate_result fc_point_worker_probe fc_candidate_history)
target_link_libraries(fc_candidate_population PUBLIC fc_candidate_geometry)
target_link_libraries(fc_target_selection PUBLIC fc_target_selection_helpers)
target_link_libraries(fc_candidate_dispatch PUBLIC fc_point_worker)
target_link_libraries(fc_candidate_primitive_storage PUBLIC fc_candidate_storage)
target_link_libraries(fc_candidate_primitive_bank PUBLIC fc_candidate_primitive_storage)

target_link_libraries(fc_candidate_constructor PUBLIC fc_candidate_storage fc_candidate_population fc_candidate_entry_collection)
# The recovered collection and history clusters call each other directly.
target_link_libraries(fc_candidate_entry_collection PUBLIC fc_candidate_population fc_target_selection_helpers fc_candidate_history)
target_link_libraries(fc_candidate_history PUBLIC fc_candidate_entry_collection fc_candidate_entry_test fc_candidate_entry_state)
target_link_libraries(fc_candidate_entry_test PUBLIC fc_candidate_history fc_candidate_entry_state)
target_link_libraries(fc_candidate_entry_state PUBLIC fc_candidate_entry_collection fc_candidate_native_abi fc_candidate_native_leaf)
target_link_libraries(fc_candidate_builder PUBLIC fc_candidate_constructor fc_candidate_dispatch fc_candidate_eligibility fc_candidate_entry_collection)
target_link_libraries(fc_candidate_preparation PUBLIC fc_candidate_history fc_point_scale fc_candidate_primitive_bank)
target_link_libraries(fc_candidate_context_history_native PUBLIC fc_candidate_native_abi)
target_sources(fc_candidate_entry_state PRIVATE src/candidate_entry_state_native.cpp)
target_sources(fc_candidate_entry_state PRIVATE src/candidate_entry_state_constructor_native.cpp)

target_sources(fc_candidate_context_generator PRIVATE src/candidate_context_generator_native.cpp)
target_link_libraries(fc_candidate_context_generator PUBLIC fc_candidate_entry_state fc_candidate_native_leaf)
target_link_libraries(fc_candidate_context_lookup_native PUBLIC fc_candidate_context_generator)

target_link_libraries(fc_candidate_primitive_bank_native PUBLIC fc_candidate_native_abi)
target_link_libraries(fc_candidate_native_leaf PUBLIC fc_candidate_native_abi)
target_link_libraries(fc_point_scale_native PUBLIC fc_candidate_native_abi fc_point_scale)
target_link_libraries(fc_candidate_stack_probe_native PUBLIC fc_candidate_native_abi)
target_link_libraries(fc_candidate_worker_final_native PUBLIC
  fc_candidate_native_abi fc_candidate_stack_probe_native fc_candidate_native_leaf
  fc_candidate_context_history_native fc_candidate_context_lookup_native
  fc_candidate_primitive_bank_native fc_point_scale_native fc_candidate_entry_state)
add_library(fc_voice_message STATIC src/voice_message.cpp)
target_include_directories(fc_voice_message PUBLIC include)
if(MSVC)
  target_compile_options(fc_voice_message PRIVATE /W4 /permissive- /EHsc /Zi)
endif()
add_library(fc_voice_call STATIC src/voice_call.cpp)
target_include_directories(fc_voice_call PUBLIC include)
target_link_libraries(fc_voice_call PUBLIC fc_bit_writer fc_voice_message)
if(MSVC)
  target_compile_options(fc_voice_call PRIVATE /W4 /permissive- /EHsc /Zi /fp:strict)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_options(fc_voice_call PRIVATE /arch:SSE2)
  endif()
endif()
# Explicit ABI adapter. Supplied bindings must already match the selected native
# interfaces; this target performs no module loading or interface discovery.
if(WIN32 AND MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
  add_library(fc_scalar_trace_x86 STATIC src/scalar_trace_x86.cpp)
  target_include_directories(fc_scalar_trace_x86 PUBLIC include)
  target_compile_options(fc_scalar_trace_x86 PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  add_library(fc_voice_transport_x86 STATIC src/voice_transport_x86.cpp)
  target_link_libraries(fc_voice_transport_x86 PUBLIC fc_voice_call)
  target_compile_options(fc_voice_transport_x86 PRIVATE /W4 /WX /permissive- /EHsc /Zi)
endif()
add_library(fc_experimental SHARED src/dll.cpp)
target_link_libraries(fc_experimental PRIVATE fc_core)
target_include_directories(fc_experimental PUBLIC include)
target_compile_definitions(fc_experimental PRIVATE FC_BUILD_DLL)
set_target_properties(fc_experimental PROPERTIES OUTPUT_NAME neverlose_experimental)
if(MSVC)
  target_compile_options(fc_experimental PRIVATE /Zi /W4 /permissive- /EHsc)
  target_link_options(fc_experimental PRIVATE /DEBUG:FULL)
endif()
if(WIN32)
  target_sources(fc_experimental PRIVATE src/exports.def)
endif()
add_executable(fc_mock_slice tools/mock_slice.cpp)
target_link_libraries(fc_mock_slice PRIVATE fc_core)
if(BUILD_TESTING)
  add_subdirectory(recovered)
  add_executable(fc_foundation_tests tests/foundation_tests.cpp)
  target_link_libraries(fc_foundation_tests PRIVATE fc_core)
  add_test(NAME foundation.contracts COMMAND fc_foundation_tests)
  add_executable(fc_bruteforce_owned_tests tests/bruteforce_owned_tests.cpp)
  target_link_libraries(fc_bruteforce_owned_tests PRIVATE fc_core)
  add_test(NAME foundation.bruteforce_owned COMMAND fc_bruteforce_owned_tests)
  add_executable(fc_records_tests tests/records_tests.cpp)
  target_link_libraries(fc_records_tests PRIVATE fc_core)
  add_test(NAME foundation.records COMMAND fc_records_tests)
  add_executable(fc_uniform_random_tests tests/uniform_random_tests.cpp)
  target_link_libraries(fc_uniform_random_tests PRIVATE fc_core)
  add_test(NAME foundation.uniform_random COMMAND fc_uniform_random_tests)
  add_executable(fc_bit_writer_tests tests/bit_writer_tests.cpp)
  target_link_libraries(fc_bit_writer_tests PRIVATE fc_bit_writer)
  if(MSVC)
    target_compile_options(fc_bit_writer_tests PRIVATE /W4 /permissive- /EHsc /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_bit_writer_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.bit_writer COMMAND fc_bit_writer_tests)
  add_executable(fc_hook_transactions_tests tests/hook_transactions_tests.cpp)
  target_link_libraries(fc_hook_transactions_tests PRIVATE fc_hook_transactions)
  if(MSVC)
    target_compile_options(fc_hook_transactions_tests PRIVATE /W4 /permissive- /EHsc)
  endif()
  add_test(NAME research.hook_transactions COMMAND fc_hook_transactions_tests)
  add_executable(fc_hook_publication_tests tests/hook_publication_tests.cpp)
  target_link_libraries(fc_hook_publication_tests PRIVATE fc_hook_publication)
  if(MSVC)
    target_compile_options(fc_hook_publication_tests PRIVATE /W4 /WX /permissive- /EHsc)
  endif()
  add_test(NAME research.hook_publication COMMAND fc_hook_publication_tests)
  add_executable(fc_voice_message_tests tests/voice_message_tests.cpp)
  target_link_libraries(fc_voice_message_tests PRIVATE fc_voice_message)
  if(MSVC)
    target_compile_options(fc_voice_message_tests PRIVATE /W4 /permissive- /EHsc)
  endif()
  add_test(NAME research.voice_message COMMAND fc_voice_message_tests)
  add_executable(fc_shot_feedback_tests tests/shot_feedback_tests.cpp)
  target_link_libraries(fc_shot_feedback_tests PRIVATE fc_shot_feedback)
  if(MSVC)
    target_compile_options(fc_shot_feedback_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
  endif()
  add_test(NAME research.shot_feedback COMMAND fc_shot_feedback_tests)
  add_executable(fc_antiaim_veto_tests tests/antiaim_veto_tests.cpp)
  target_link_libraries(fc_antiaim_veto_tests PRIVATE fc_antiaim_veto)
  if(MSVC)
    target_compile_options(fc_antiaim_veto_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi)
  endif()
  add_test(NAME research.antiaim_veto COMMAND fc_antiaim_veto_tests)
  add_executable(fc_antiaim_prepare_tests tests/antiaim_prepare_tests.cpp)
  target_link_libraries(fc_antiaim_prepare_tests PRIVATE fc_antiaim_prepare)
  if(MSVC)
    target_compile_options(fc_antiaim_prepare_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_antiaim_prepare_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.antiaim_prepare COMMAND fc_antiaim_prepare_tests)
  add_executable(fc_antiaim_nested_prepare_tests tests/antiaim_nested_prepare_tests.cpp)
  target_link_libraries(fc_antiaim_nested_prepare_tests PRIVATE fc_antiaim_nested_prepare)
  if(MSVC)
    target_compile_options(fc_antiaim_nested_prepare_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_antiaim_nested_prepare_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.antiaim_nested_prepare COMMAND fc_antiaim_nested_prepare_tests)
  add_executable(fc_candidate_geometry_tests tests/candidate_geometry_tests.cpp)
  target_link_libraries(fc_candidate_geometry_tests PRIVATE fc_candidate_geometry)
  if(MSVC)
    target_compile_options(fc_candidate_geometry_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_candidate_geometry_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.candidate_geometry COMMAND fc_candidate_geometry_tests)
  add_executable(fc_shot_result_geometry_tests tests/shot_result_geometry_tests.cpp)
  target_link_libraries(fc_shot_result_geometry_tests PRIVATE fc_shot_result_geometry)
  if(MSVC)
    target_compile_options(fc_shot_result_geometry_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_shot_result_geometry_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.shot_result_geometry COMMAND fc_shot_result_geometry_tests)
  add_executable(fc_shot_pair_selection_tests tests/shot_pair_selection_tests.cpp)
  target_link_libraries(fc_shot_pair_selection_tests PRIVATE fc_shot_pair_selection)
  if(MSVC)
    target_compile_options(fc_shot_pair_selection_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_shot_pair_selection_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.shot_pair_selection COMMAND fc_shot_pair_selection_tests)
  add_executable(fc_candidate_result_tests tests/candidate_result_tests.cpp)
  target_link_libraries(fc_candidate_result_tests PRIVATE fc_candidate_result)
  if(MSVC)
    target_compile_options(fc_candidate_result_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_candidate_result_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.candidate_result COMMAND fc_candidate_result_tests)
  foreach(component IN LISTS FC_ORDINARY_COMPONENTS)
    if(component STREQUAL "candidate_stack_probe_native" OR component STREQUAL "candidate_worker_final_native")
      continue()
    endif()
    add_executable(fc_${component}_tests tests/${component}_tests.cpp)
    target_link_libraries(fc_${component}_tests PRIVATE fc_${component})
    if(MSVC)
      target_compile_options(fc_${component}_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
      if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_compile_options(fc_${component}_tests PRIVATE /arch:SSE2)
      endif()
    endif()
    add_test(NAME research.${component} COMMAND fc_${component}_tests)
  endforeach()
  # Short internal name keeps generated x86 object paths within Windows limits.
  add_executable(fc_entry_state_native_tests
    tests/candidate_entry_state_native_tests.cpp
    tests/candidate_entry_state_native_access.cpp)
  add_custom_target(fc_candidate_entry_state_native_tests DEPENDS fc_entry_state_native_tests)
  target_link_libraries(fc_entry_state_native_tests PRIVATE fc_candidate_entry_state)
  if(MSVC)
    target_compile_options(fc_entry_state_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_entry_state_native_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.candidate_entry_state_native COMMAND fc_entry_state_native_tests)
  add_executable(fc_state_ctor_tests tests/candidate_entry_state_constructor_native_tests.cpp)
  add_custom_target(fc_candidate_entry_state_constructor_native_tests DEPENDS fc_state_ctor_tests)
  target_link_libraries(fc_state_ctor_tests PRIVATE fc_candidate_entry_state)
  if(MSVC)
    target_compile_options(fc_state_ctor_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_state_ctor_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.candidate_entry_state_constructor_native COMMAND fc_state_ctor_tests)
  # Short executable names keep generated x86 object paths within Windows limits.
  add_executable(fc_stack_probe_tests tests/candidate_stack_probe_native_tests.cpp)
  add_custom_target(fc_candidate_stack_probe_native_tests DEPENDS fc_stack_probe_tests)
  target_link_libraries(fc_stack_probe_tests PRIVATE fc_candidate_stack_probe_native)
  add_test(NAME research.candidate_stack_probe_native COMMAND fc_stack_probe_tests)
  add_executable(fc_worker_final_tests tests/candidate_worker_final_native_tests.cpp)
  add_custom_target(fc_candidate_worker_final_native_tests DEPENDS fc_worker_final_tests)
  target_link_libraries(fc_worker_final_tests PRIVATE fc_candidate_worker_final_native)
  add_test(NAME research.candidate_worker_final_native COMMAND fc_worker_final_tests)
  foreach(native_final_test IN ITEMS fc_stack_probe_tests fc_worker_final_tests)
    if(MSVC)
      target_compile_options(${native_final_test} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
      if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_compile_options(${native_final_test} PRIVATE /arch:SSE2)
      endif()
    endif()
  endforeach()
  add_executable(fc_candidate_entry_angle_abi_tests tests/candidate_entry_angle_abi_tests.cpp)
  target_link_libraries(fc_candidate_entry_angle_abi_tests PRIVATE fc_candidate_entry_state)
  if(MSVC)
    target_compile_options(fc_candidate_entry_angle_abi_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_candidate_entry_angle_abi_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.candidate_entry_angle_abi COMMAND fc_candidate_entry_angle_abi_tests)
  foreach(component IN ITEMS candidate_context_generator_native candidate_context_lookup_generator_native)
    # Short internal names keep x86 compiler output paths within Windows limits.
    string(REPLACE "candidate_context_" "ctx_" short_component "${component}")
    set(test_target fc_${short_component}_tests)
    add_executable(${test_target} tests/${component}_tests.cpp)
    add_custom_target(fc_${component}_tests DEPENDS ${test_target})
    target_link_libraries(${test_target} PRIVATE fc_candidate_context_lookup_native)
    if(MSVC)
      target_compile_options(${test_target} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
      if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_compile_options(${test_target} PRIVATE /arch:SSE2)
      endif()
    endif()
    add_test(NAME research.${component} COMMAND ${test_target})
  endforeach()
  # Keep this authored test name clear of Windows installer-name heuristics.
  set_target_properties(fc_candidate_dispatch_tests PROPERTIES OUTPUT_NAME fc_candidate_jobs_tests)
  target_link_libraries(fc_candidate_primitive_bank_native_tests PRIVATE fc_candidate_primitive_bank)
  target_link_libraries(fc_point_calculator_tests PRIVATE fc_point_pose_count fc_point_scalar fc_point_scalar_transform fc_point_policy_adjust fc_point_scale fc_point_calculation_gates fc_candidate_result)
  target_link_libraries(fc_target_feedback_collection_tests PRIVATE fc_target_feedback_compact)
  target_link_libraries(fc_target_feedback_reader_tests PRIVATE fc_target_feedback_collection)
  target_link_libraries(fc_candidate_feedback_tests PRIVATE fc_target_feedback_collection)
  foreach(worker_fixture_target IN ITEMS fc_point_worker_tests fc_candidate_dispatch_tests fc_candidate_builder_tests)
    target_link_libraries(${worker_fixture_target} PRIVATE fc_point_pose_count fc_point_scalar fc_point_policy_adjust fc_point_scale fc_point_calculation_gates fc_target_feedback_collection)
  endforeach()
  target_link_libraries(fc_target_selection_tests PRIVATE fc_candidate_result)
  add_executable(fc_target_feedback_pipeline_tests tests/target_feedback_pipeline_tests.cpp)
  target_link_libraries(fc_target_feedback_pipeline_tests PRIVATE fc_target_feedback_reader fc_target_feedback_collection)
  if(MSVC)
    target_compile_options(fc_target_feedback_pipeline_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_target_feedback_pipeline_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.target_feedback_pipeline COMMAND fc_target_feedback_pipeline_tests)
  add_executable(fc_point_scalar_pipeline_tests tests/point_scalar_pipeline_tests.cpp)
  target_link_libraries(fc_point_scalar_pipeline_tests PRIVATE fc_point_scalar fc_point_scalar_loss fc_point_scalar_target_gate fc_point_scalar_exit)
  if(MSVC)
    target_compile_options(fc_point_scalar_pipeline_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(fc_point_scalar_pipeline_tests PRIVATE /arch:SSE2)
    endif()
  endif()
  add_test(NAME research.point_scalar_pipeline COMMAND fc_point_scalar_pipeline_tests)
  if(TARGET fc_scalar_trace_x86)
    add_executable(fc_scalar_trace_x86_tests tests/scalar_trace_x86_tests.cpp)
    target_link_libraries(fc_scalar_trace_x86_tests PRIVATE fc_scalar_trace_x86 fc_scalar_trace)
    target_compile_options(fc_scalar_trace_x86_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
    add_test(NAME research.scalar_trace_x86 COMMAND fc_scalar_trace_x86_tests)
  endif()
  add_executable(fc_voice_call_tests tests/voice_call_tests.cpp)
  target_link_libraries(fc_voice_call_tests PRIVATE fc_voice_call)
  if(MSVC)
    target_compile_options(fc_voice_call_tests PRIVATE /W4 /WX /permissive- /EHsc /fp:strict)
  endif()
  add_test(NAME research.voice_call COMMAND fc_voice_call_tests)
  if(TARGET fc_voice_transport_x86)
    add_executable(fc_voice_transport_x86_tests tests/voice_transport_x86_tests.cpp)
    target_link_libraries(fc_voice_transport_x86_tests PRIVATE fc_voice_transport_x86)
    target_compile_options(fc_voice_transport_x86_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi)
    add_test(NAME research.voice_transport_x86 COMMAND fc_voice_transport_x86_tests)
  endif()
  add_executable(fc_dll_tests tests/dll_tests.cpp)
  target_link_libraries(fc_dll_tests PRIVATE fc_experimental)
  add_test(NAME foundation.dll_abi COMMAND fc_dll_tests)
  add_test(NAME foundation.mock_slice COMMAND fc_mock_slice "${CMAKE_CURRENT_BINARY_DIR}/disposable.fcfg")
endif()

# Explicit investigation lane; disabled until requested at configure time.
include(cmake/LuaJitCandidate.cmake)
include(cmake/DetoursCandidate.cmake)

# Complete native Time source graph and authored source-access fixtures.
add_library(fc_candidate_history_time_native STATIC src/candidate_history_time_native.cpp)
target_include_directories(fc_candidate_history_time_native PUBLIC include)
target_link_libraries(fc_candidate_history_time_native PUBLIC fc_candidate_context_generator)
target_compile_features(fc_candidate_history_time_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_candidate_history_time_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_history_time_tests tests/candidate_history_time_native_tests.cpp tests/candidate_history_time_native_access.cpp)
 add_custom_target(fc_candidate_history_time_native_tests DEPENDS fc_history_time_tests)
 target_link_libraries(fc_history_time_tests PRIVATE fc_candidate_history_time_native)
 if(MSVC)
  target_compile_options(fc_history_time_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_time_native COMMAND fc_history_time_tests)
endif()

if(BUILD_TESTING)
 add_executable(fc_ctor_stack_role_tests tests/candidate_constructor_stack_provenance_tests.cpp)
 add_custom_target(fc_candidate_constructor_stack_provenance_tests DEPENDS fc_ctor_stack_role_tests)
 target_link_libraries(fc_ctor_stack_role_tests PRIVATE fc_candidate_entry_state)
 if(MSVC)
  target_compile_options(fc_ctor_stack_role_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_constructor_stack_provenance COMMAND fc_ctor_stack_role_tests)
endif()

# Complete native EntryTest source and distinct public/trace-copy fixtures.
target_sources(fc_candidate_entry_test PRIVATE src/candidate_entry_test_native.cpp)
target_link_libraries(fc_candidate_entry_test PUBLIC fc_candidate_context_history_native fc_candidate_context_lookup_native fc_candidate_history_time_native fc_candidate_native_leaf)
if(BUILD_TESTING)
 add_executable(fc_et_native_tests tests/candidate_entry_test_native_tests.cpp tests/candidate_entry_test_native_access.cpp)
 add_custom_target(fc_candidate_entry_test_native_tests DEPENDS fc_et_native_tests)
 target_link_libraries(fc_et_native_tests PRIVATE fc_candidate_entry_test)
 if(MSVC)
  target_compile_options(fc_et_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_entry_test_native COMMAND fc_et_native_tests)
endif()

# Complete private native History source and authored real-child fixtures.
add_library(fc_candidate_history_native STATIC src/candidate_history_native.cpp)
target_include_directories(fc_candidate_history_native PUBLIC include)
target_link_libraries(fc_candidate_history_native PUBLIC fc_candidate_history fc_candidate_entry_test fc_candidate_entry_state fc_candidate_history_time_native fc_candidate_context_history_native fc_candidate_native_leaf)
target_compile_features(fc_candidate_history_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_candidate_history_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_history_native_tests tests/candidate_history_native_tests.cpp tests/candidate_history_native_access.cpp)
 add_custom_target(fc_candidate_history_native_tests DEPENDS fc_history_native_tests)
 target_link_libraries(fc_history_native_tests PRIVATE fc_candidate_history_native)
 if(MSVC)
  target_compile_options(fc_history_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_native COMMAND fc_history_native_tests)
endif()

add_library(fc_candidate_type_native STATIC src/candidate_eligibility_native.cpp)
target_include_directories(fc_candidate_type_native PUBLIC include)
target_link_libraries(fc_candidate_type_native PUBLIC fc_candidate_native_abi)
target_compile_features(fc_candidate_type_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_candidate_type_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_type_native_tests tests/candidate_type_native_tests.cpp tests/candidate_type_native_access.cpp)
 add_custom_target(fc_candidate_type_native_tests DEPENDS fc_type_native_tests)
 target_link_libraries(fc_type_native_tests PRIVATE fc_candidate_type_native)
 if(MSVC)
  target_compile_options(fc_type_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_type_native COMMAND fc_type_native_tests)
endif()

# Complete native first307/selector71 and independent actual-entry fixtures.
add_library(fc_candidate_primitive_preparation_native STATIC src/candidate_preparation_native.cpp)
target_include_directories(fc_candidate_primitive_preparation_native PUBLIC include)
target_link_libraries(fc_candidate_primitive_preparation_native PUBLIC fc_candidate_history_native fc_point_scale_native fc_candidate_primitive_bank_native fc_candidate_context_generator)
target_compile_features(fc_candidate_primitive_preparation_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_candidate_primitive_preparation_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_first_native_tests tests/candidate_first_native_tests.cpp tests/candidate_preparation_native_access.cpp)
 add_executable(fc_selector_native_tests tests/candidate_selector_native_tests.cpp tests/candidate_preparation_native_access.cpp)
 add_custom_target(fc_candidate_primitive_preparation_native_tests DEPENDS fc_first_native_tests)
 add_custom_target(fc_candidate_preparation_selector_native_tests DEPENDS fc_selector_native_tests)
 foreach(target fc_first_native_tests fc_selector_native_tests)
  target_link_libraries(${target} PRIVATE fc_candidate_primitive_preparation_native)
  if(MSVC)
   target_compile_options(${target} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  endif()
 endforeach()
 add_test(NAME research.candidate_primitive_preparation_native COMMAND fc_first_native_tests)
 add_test(NAME research.candidate_preparation_selector_native COMMAND fc_selector_native_tests)
endif()

# Native Settings with shared FP and math source.
add_library(fc_candidate_native_fp_state STATIC src/candidate_native_fp_state.cpp)
target_include_directories(fc_candidate_native_fp_state PUBLIC include)
target_link_libraries(fc_candidate_native_fp_state PUBLIC fc_candidate_native_abi)
target_compile_features(fc_candidate_native_fp_state PUBLIC cxx_std_20)
add_library(fc_runtime_math_native STATIC src/runtime_math.cpp)
target_include_directories(fc_runtime_math_native PUBLIC include)
target_link_libraries(fc_runtime_math_native PUBLIC fc_candidate_native_fp_state)
add_library(fc_candidate_settings_native STATIC src/candidate_settings_native.cpp)
target_include_directories(fc_candidate_settings_native PUBLIC include)
target_link_libraries(fc_candidate_settings_native PUBLIC fc_runtime_math_native)
if(MSVC)
 foreach(item fc_candidate_native_fp_state fc_runtime_math_native fc_candidate_settings_native)
  target_compile_options(${item} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endforeach()
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_settings_native_tests tests/candidate_settings_native_tests.cpp tests/candidate_settings_native_access.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_candidate_settings_native_tests PRIVATE fc_candidate_settings_native)
 add_executable(fc_runtime_math_native_tests tests/runtime_math_tests.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_runtime_math_native_tests PRIVATE fc_runtime_math_native)
 add_executable(fc_candidate_native_fp_state_tests tests/candidate_native_fp_state_tests.cpp)
 target_link_libraries(fc_candidate_native_fp_state_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  foreach(item fc_candidate_settings_native_tests fc_runtime_math_native_tests fc_candidate_native_fp_state_tests)
   target_compile_options(${item} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  endforeach()
 endif()
 add_test(NAME research.candidate_settings_native COMMAND fc_candidate_settings_native_tests)
 add_test(NAME research.runtime_math_native COMMAND fc_runtime_math_native_tests "${CMAKE_CURRENT_BINARY_DIR}/math-coverage.txt" "${CMAKE_CURRENT_BINARY_DIR}/math-source-events.jsonl")
 add_test(NAME research.candidate_native_fp_state COMMAND fc_candidate_native_fp_state_tests)
endif()

# Exact frozen scalar4 instruction fixtures, independent of Settings policy.
if(BUILD_TESTING)
 add_executable(fc_native_scalar_sse_tests tests/native_scalar_sse_tests.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_native_scalar_sse_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_scalar_sse_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_scalar_sse COMMAND fc_native_scalar_sse_tests)
endif()

# Complete condition26/getter2 native entries and actual public-entry fixtures.
add_library(fc_candidate_worker_leaves_native STATIC src/candidate_worker_leaves_native.cpp)
target_include_directories(fc_candidate_worker_leaves_native PUBLIC include)
target_link_libraries(fc_candidate_worker_leaves_native PUBLIC fc_candidate_native_abi)
target_compile_features(fc_candidate_worker_leaves_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_candidate_worker_leaves_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_worker_leaf_tests tests/candidate_worker_leaves_native_tests.cpp tests/candidate_worker_leaves_native_access.cpp)
 add_custom_target(fc_candidate_worker_leaves_native_tests DEPENDS fc_worker_leaf_tests)
 target_link_libraries(fc_worker_leaf_tests PRIVATE fc_candidate_worker_leaves_native)
 if(MSVC)
  target_compile_options(fc_worker_leaf_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_worker_leaves_native COMMAND fc_worker_leaf_tests)
endif()

# Test-only UCOMISS instruction probe and both Feedback comparison corridors.
if(BUILD_TESTING)
 add_executable(fc_native_ucomiss_tests tests/native_ucomiss_tests.cpp tests/ucomiss_fixture_fp.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_native_ucomiss_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_ucomiss_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_ucomiss COMMAND fc_native_ucomiss_tests)
endif()

# Native feedback query74: actual output-memory virtuals and shared-call coordination.
add_library(fc_candidate_feedback_query_native STATIC src/candidate_feedback_query_native.cpp)
target_include_directories(fc_candidate_feedback_query_native PUBLIC include)
target_link_libraries(fc_candidate_feedback_query_native PUBLIC fc_candidate_context_generator fc_candidate_native_fp_state)
target_compile_features(fc_candidate_feedback_query_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_candidate_feedback_query_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_q74_tests tests/candidate_feedback_query_native_tests.cpp tests/candidate_feedback_query_native_access.cpp)
 add_custom_target(fc_candidate_feedback_query_native_tests DEPENDS fc_q74_tests)
 target_link_libraries(fc_q74_tests PRIVATE fc_candidate_feedback_query_native)
 if(MSVC)
  target_compile_options(fc_q74_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_feedback_query_native COMMAND fc_q74_tests)
endif()

# Test-only single-instruction masked scalar22..26 adapter and selected suffixes.
if(BUILD_TESTING)
 add_executable(fc_native_scalar_five_tests tests/native_scalar_five_tests.cpp tests/scalar_five_fixture_fp.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_native_scalar_five_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_scalar_five_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_scalar_five COMMAND fc_native_scalar_five_tests)
endif()

# FC_LARGE108_ADDITIVE_CMAKE_BEGIN
target_sources(fc_candidate_native_fp_state PRIVATE src/candidate_native_fp_large_image.cpp)
if(BUILD_TESTING)
 add_executable(fc_native_large_image_state_tests tests/native_large_image_state_tests.cpp)
 add_executable(fc_native_large_image_backend_tests tests/native_large_image_backend_tests.cpp)
 foreach(item fc_native_large_image_state_tests fc_native_large_image_backend_tests)
  target_link_libraries(${item} PRIVATE fc_candidate_native_fp_state)
  if(MSVC)
   target_compile_options(${item} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  endif()
 endforeach()
 add_test(NAME research.native_large_image_state COMMAND fc_native_large_image_state_tests)
 add_test(NAME research.native_large_image_backend COMMAND fc_native_large_image_backend_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native_large_image")
endif()
# FC_LARGE108_ADDITIVE_CMAKE_END

# Complete resource53 source; supplementary access copy remains test-only.
add_library(fc_candidate_resource_native STATIC src/candidate_resource_native.cpp)
target_include_directories(fc_candidate_resource_native PUBLIC include)
target_link_libraries(fc_candidate_resource_native PUBLIC fc_candidate_native_fp_state)
target_compile_features(fc_candidate_resource_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_candidate_resource_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_r53_tests tests/candidate_resource_native_tests.cpp tests/candidate_resource_native_access.cpp)
 add_custom_target(fc_candidate_resource_native_tests DEPENDS fc_r53_tests)
 target_link_libraries(fc_r53_tests PRIVATE fc_candidate_resource_native)
 if(MSVC)
  target_compile_options(fc_r53_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_resource_native COMMAND fc_r53_tests)
endif()

# Complete selected31+recursive61 native property lookup; trace source is test-only.
add_library(fc_candidate_property_lookup_native STATIC src/candidate_property_lookup_native.cpp)
target_link_libraries(fc_candidate_property_lookup_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_property_lookup_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_property_lookup_native_tests tests/candidate_property_lookup_native_tests.cpp tests/candidate_property_lookup_native_trace.cpp)
 target_link_libraries(fc_candidate_property_lookup_native_tests PRIVATE fc_candidate_property_lookup_native)
 if(MSVC)
  target_compile_options(fc_candidate_property_lookup_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_property_lookup_native COMMAND fc_candidate_property_lookup_native_tests)
endif()

# Full selected779 armor source; trace inclusion is supplementary test-only.
add_library(fc_point_scalar_armor_native STATIC src/point_scalar_armor_native.cpp)
target_link_libraries(fc_point_scalar_armor_native PUBLIC fc_candidate_resource_native fc_candidate_property_lookup_native fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_point_scalar_armor_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_point_scalar_armor_native_tests tests/point_scalar_armor_native_tests.cpp tests/point_scalar_armor_native_trace.cpp)
 target_link_libraries(fc_point_scalar_armor_native_tests PRIVATE fc_point_scalar_armor_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_armor_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_armor_native COMMAND fc_point_scalar_armor_native_tests)
endif()

# Dedicated ordinary FLD32 fixture is test-only; production archive contains no adapter.
if(BUILD_TESTING)
 add_executable(fc_native_fld32_tests tests/native_fld32_tests.cpp tests/native_fld32_fixture.cpp)
 target_link_libraries(fc_native_fld32_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_fld32_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_fld32 COMMAND fc_native_fld32_tests)
endif()

# Full selected402 adjustment source, ordinary numeric instruction composition.
add_library(fc_point_scalar_adjustment_native STATIC src/point_scalar_adjustment_native.cpp)
target_link_libraries(fc_point_scalar_adjustment_native PUBLIC fc_point_scalar_armor_native)
if(MSVC)
 target_compile_options(fc_point_scalar_adjustment_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_point_scalar_adjustment_native_tests tests/point_scalar_adjustment_native_tests.cpp tests/point_scalar_adjustment_native_trace.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_fld32_fixture.cpp)
 target_link_libraries(fc_point_scalar_adjustment_native_tests PRIVATE fc_point_scalar_adjustment_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_adjustment_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_adjustment_native COMMAND fc_point_scalar_adjustment_native_tests)
endif()

# Ordinary packed MULPS28; the machine adapter remains test-only.
if(BUILD_TESTING)
 add_executable(fc_native_mulps_tests tests/native_mulps_tests.cpp tests/native_mulps_fixture.cpp tests/scalar_five_fixture_fp.cpp)
 target_link_libraries(fc_native_mulps_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_mulps_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_mulps COMMAND fc_native_mulps_tests)
endif()

# Dedicated memory-form opcode21 adapter remains test-only.
if(BUILD_TESTING)
 add_executable(fc_native_ucomiss_memory_tests tests/native_ucomiss_memory_tests.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_native_ucomiss_memory_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_ucomiss_memory_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_ucomiss_memory COMMAND fc_native_ucomiss_memory_tests)
endif()

# Shared FP input ownership and live-versus-retained callback lifetime.
if(BUILD_TESTING)
 add_executable(fc_native_fp_input_lifetime_tests tests/native_fp_input_lifetime_tests.cpp)
 target_link_libraries(fc_native_fp_input_lifetime_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_fp_input_lifetime_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_fp_input_lifetime COMMAND fc_native_fp_input_lifetime_tests)
endif()

# FC_SECONDARY_NATIVE_ADDITIVE_BEGIN
add_library(fc_point_secondary_factor_native STATIC src/point_secondary_factor_native.cpp)
target_link_libraries(fc_point_secondary_factor_native PUBLIC fc_point_scalar_adjustment_native)
if(MSVC)
 target_compile_options(fc_point_secondary_factor_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_point_secondary_factor_native_tests tests/point_secondary_factor_native_tests.cpp tests/point_secondary_factor_native_trace.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_fld32_fixture.cpp)
 target_link_libraries(fc_point_secondary_factor_native_tests PRIVATE fc_point_secondary_factor_native)
 if(MSVC)
  target_compile_options(fc_point_secondary_factor_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_secondary_factor_native COMMAND fc_point_secondary_factor_native_tests)
endif()
# FC_SECONDARY_NATIVE_ADDITIVE_END

# FC_PRESCREEN_NATIVE_ADDITIVE_BEGIN
add_library(fc_point_prescreen_native STATIC src/point_prescreen_native.cpp)
target_link_libraries(fc_point_prescreen_native PUBLIC fc_point_scalar_adjustment_native)
if(MSVC)
 target_compile_options(fc_point_prescreen_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_point_prescreen_native_tests tests/point_prescreen_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_fld32_fixture.cpp)
 target_link_libraries(fc_point_prescreen_native_tests PRIVATE fc_point_prescreen_native)
 if(MSVC)
  target_compile_options(fc_point_prescreen_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_prescreen_native COMMAND fc_point_prescreen_native_tests)
endif()
# FC_PRESCREEN_NATIVE_ADDITIVE_END

# FC_COMPACT_FEEDBACK_NATIVE_ADDITIVE_BEGIN
add_library(fc_target_feedback_compact_native STATIC src/target_feedback_compact_native.cpp)
target_link_libraries(fc_target_feedback_compact_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_target_feedback_compact_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_target_feedback_compact_native_tests tests/target_feedback_compact_native_tests.cpp)
 target_link_libraries(fc_target_feedback_compact_native_tests PRIVATE fc_target_feedback_compact_native)
 if(MSVC)
  target_compile_options(fc_target_feedback_compact_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.target_feedback_compact_native COMMAND fc_target_feedback_compact_native_tests)
endif()
# FC_COMPACT_FEEDBACK_NATIVE_ADDITIVE_END

# FC_FEEDBACK_CACHE_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_feedback_cache_native STATIC src/candidate_feedback_cache_native.cpp)
target_link_libraries(fc_candidate_feedback_cache_native PUBLIC fc_candidate_feedback_gate_native fc_target_feedback_compact_native)
if(MSVC)
 target_compile_options(fc_candidate_feedback_cache_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_feedback_cache_native_tests tests/candidate_feedback_cache_native_tests.cpp tests/candidate_feedback_cache_native_trace.cpp)
 target_link_libraries(fc_candidate_feedback_cache_native_tests PRIVATE fc_candidate_feedback_cache_native)
 if(MSVC)
  target_compile_options(fc_candidate_feedback_cache_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_feedback_cache_native COMMAND fc_candidate_feedback_cache_native_tests)
endif()
# FC_FEEDBACK_CACHE_NATIVE_ADDITIVE_END

# FC_FEEDBACK_GATE_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_feedback_gate_native STATIC src/candidate_feedback_gate_native.cpp)
target_link_libraries(fc_candidate_feedback_gate_native PUBLIC fc_candidate_property_lookup_native)
if(MSVC)
 target_compile_options(fc_candidate_feedback_gate_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_feedback_gate_native_tests tests/candidate_feedback_gate_native_tests.cpp)
 target_link_libraries(fc_candidate_feedback_gate_native_tests PRIVATE fc_candidate_feedback_gate_native)
 if(MSVC)
  target_compile_options(fc_candidate_feedback_gate_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_feedback_gate_native COMMAND fc_candidate_feedback_gate_native_tests)
endif()
# FC_FEEDBACK_GATE_NATIVE_ADDITIVE_END

# FC_FEEDBACK_STAGE_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_feedback_native STATIC src/candidate_feedback_native.cpp)
target_link_libraries(fc_candidate_feedback_native PUBLIC fc_candidate_feedback_query_native fc_point_prescreen_native fc_candidate_feedback_cache_native)
if(MSVC)
 target_compile_options(fc_candidate_feedback_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_feedback_native_tests tests/candidate_feedback_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_fld32_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_candidate_feedback_native_tests PRIVATE fc_candidate_feedback_native)
 if(MSVC)
  target_compile_options(fc_candidate_feedback_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_feedback_native COMMAND fc_candidate_feedback_native_tests)
endif()
# FC_FEEDBACK_STAGE_NATIVE_ADDITIVE_END

# FC_ENTITY_HANDLE_SHARED_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_entity_handle_native STATIC src/candidate_entity_handle_native.cpp)
target_link_libraries(fc_candidate_entity_handle_native PUBLIC fc_candidate_context_generator fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_entity_handle_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_entity_handle_native_tests tests/candidate_entity_handle_native_tests.cpp)
 target_link_libraries(fc_candidate_entity_handle_native_tests PRIVATE fc_candidate_entity_handle_native)
 if(MSVC)
  target_compile_options(fc_candidate_entity_handle_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_entity_handle_native COMMAND fc_candidate_entity_handle_native_tests)
endif()
# FC_ENTITY_HANDLE_SHARED_NATIVE_ADDITIVE_END

# FC_COOKIE_SHARED_ADDITIVE_BEGIN
add_library(fc_candidate_native_cookie_shared STATIC src/candidate_native_cookie_shared.cpp)
target_link_libraries(fc_candidate_native_cookie_shared PUBLIC fc_candidate_native_fp_state)
foreach(item fc_candidate_entity_handle_native fc_candidate_feedback_native fc_candidate_feedback_query_native)
 target_link_libraries(${item} PUBLIC fc_candidate_native_cookie_shared)
endforeach()
if(MSVC)
 target_compile_options(fc_candidate_native_cookie_shared PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_native_cookie_shared_tests tests/candidate_native_cookie_shared_tests.cpp)
 target_link_libraries(fc_candidate_native_cookie_shared_tests PRIVATE fc_candidate_native_cookie_shared)
 if(MSVC)
  target_compile_options(fc_candidate_native_cookie_shared_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_native_cookie_shared COMMAND fc_candidate_native_cookie_shared_tests)
endif()
# FC_COOKIE_SHARED_ADDITIVE_END

# FC_FEEDBACK_PREDICATE_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_feedback_predicate_native STATIC src/candidate_feedback_predicate_native.cpp)
target_link_libraries(fc_candidate_feedback_predicate_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_feedback_predicate_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_feedback_predicate_native_tests tests/candidate_feedback_predicate_native_tests.cpp tests/scalar_five_fixture_fp.cpp tests/native_ucomiss_memory_fixture.cpp)
 target_link_libraries(fc_candidate_feedback_predicate_native_tests PRIVATE fc_candidate_feedback_predicate_native)
 if(MSVC)
  target_compile_options(fc_candidate_feedback_predicate_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_feedback_predicate_native COMMAND fc_candidate_feedback_predicate_native_tests)
endif()
# FC_FEEDBACK_PREDICATE_NATIVE_ADDITIVE_END

# FC_COLLECTION_FEEDBACK_NATIVE_ADDITIVE_BEGIN
add_library(fc_target_feedback_collection_native STATIC src/target_feedback_collection_native.cpp)
target_link_libraries(fc_target_feedback_collection_native PUBLIC fc_candidate_property_lookup_native fc_candidate_native_fp_state)
target_link_libraries(fc_target_feedback_compact_native PUBLIC fc_target_feedback_collection_native)
if(MSVC)
 target_compile_options(fc_target_feedback_collection_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_COLLECTION_FEEDBACK_NATIVE_ADDITIVE_END

# FC_FEEDBACK_READER_NATIVE_ADDITIVE_BEGIN
add_library(fc_target_feedback_reader_native STATIC src/target_feedback_reader_native.cpp)
target_link_libraries(fc_target_feedback_reader_native PUBLIC fc_candidate_feedback_gate_native fc_target_feedback_compact_native fc_candidate_feedback_query_native fc_candidate_context_history_native fc_candidate_native_leaf fc_candidate_entity_handle_native fc_candidate_float_classification_native fc_candidate_feedback_predicate_native)
target_link_libraries(fc_candidate_feedback_cache_native PUBLIC fc_target_feedback_reader_native)
if(MSVC)
 target_compile_options(fc_target_feedback_reader_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_FEEDBACK_READER_NATIVE_ADDITIVE_END

# FC_FEEDBACK_COLLECTION_NATIVE_TEST_ADDITIVE_BEGIN
if(BUILD_TESTING)
 add_executable(fc_target_feedback_collection_native_tests tests/target_feedback_collection_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_ucomiss_memory_fixture.cpp)
 target_link_libraries(fc_target_feedback_collection_native_tests PRIVATE fc_target_feedback_collection_native fc_target_feedback_compact_native)
 if(MSVC)
  target_compile_options(fc_target_feedback_collection_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.target_feedback_collection_native COMMAND fc_target_feedback_collection_native_tests)
endif()
# FC_FEEDBACK_COLLECTION_NATIVE_TEST_ADDITIVE_END

# FC_FLOAT_CLASSIFICATION_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_float_classification_native STATIC src/candidate_float_classification_native.cpp)
target_link_libraries(fc_candidate_float_classification_native PUBLIC fc_candidate_native_fp_state)
target_link_libraries(fc_target_feedback_collection_native PUBLIC fc_candidate_float_classification_native)
if(MSVC)
 target_compile_options(fc_candidate_float_classification_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_float_classification_native_tests tests/candidate_float_classification_native_tests.cpp)
 target_link_libraries(fc_candidate_float_classification_native_tests PRIVATE fc_candidate_float_classification_native)
 if(MSVC)
  target_compile_options(fc_candidate_float_classification_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_float_classification_native COMMAND fc_candidate_float_classification_native_tests)
endif()
# FC_FLOAT_CLASSIFICATION_NATIVE_ADDITIVE_END

# FC_FEEDBACK_READER_NATIVE_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_target_feedback_reader_native_tests tests/target_feedback_reader_native_tests.cpp tests/target_feedback_reader_native_trace.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_target_feedback_reader_native_tests PRIVATE fc_target_feedback_reader_native fc_target_feedback_reader fc_candidate_feedback_cache_native)
 if(MSVC)
  target_compile_options(fc_target_feedback_reader_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.target_feedback_reader_native COMMAND fc_target_feedback_reader_native_tests)
endif()
# FC_FEEDBACK_READER_NATIVE_TESTS_END

# FC_POINTER_INSERT_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_pointer_insert_native STATIC src/candidate_pointer_insert_native.cpp)
target_link_libraries(fc_candidate_pointer_insert_native PUBLIC fc_candidate_native_fp_state)
target_link_libraries(fc_target_feedback_collection_native PUBLIC fc_candidate_pointer_insert_native)
if(MSVC)
 target_compile_options(fc_candidate_pointer_insert_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_pointer_insert_native_tests tests/candidate_pointer_insert_native_tests.cpp)
 target_link_libraries(fc_candidate_pointer_insert_native_tests PRIVATE fc_candidate_pointer_insert_native)
 if(MSVC)
  target_compile_options(fc_candidate_pointer_insert_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_pointer_insert_native COMMAND fc_candidate_pointer_insert_native_tests)
endif()
# FC_POINTER_INSERT_NATIVE_ADDITIVE_END

# FC_FEEDBACK_VECTOR_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_feedback_vector_native STATIC src/candidate_feedback_vector_native.cpp)
target_link_libraries(fc_candidate_feedback_vector_native PUBLIC fc_candidate_pointer_insert_native)
target_link_libraries(fc_target_feedback_reader_native PUBLIC fc_candidate_feedback_vector_native)
if(MSVC)
 target_compile_options(fc_candidate_feedback_vector_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_feedback_vector_native_tests tests/candidate_feedback_vector_native_tests.cpp)
 target_link_libraries(fc_candidate_feedback_vector_native_tests PRIVATE fc_candidate_feedback_vector_native)
 if(MSVC)
  target_compile_options(fc_candidate_feedback_vector_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_feedback_vector_native COMMAND fc_candidate_feedback_vector_native_tests)
endif()
# FC_FEEDBACK_VECTOR_NATIVE_ADDITIVE_END

# FC_ANGLE_VECTORS_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_angle_vectors_native STATIC src/candidate_angle_vectors_native.cpp)
target_link_libraries(fc_candidate_angle_vectors_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_angle_vectors_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_angle_vectors_native_tests tests/candidate_angle_vectors_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp)
 target_link_libraries(fc_candidate_angle_vectors_native_tests PRIVATE fc_candidate_angle_vectors_native)
 if(MSVC)
  target_compile_options(fc_candidate_angle_vectors_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_angle_vectors_native COMMAND fc_candidate_angle_vectors_native_tests)
endif()
# FC_ANGLE_VECTORS_NATIVE_ADDITIVE_END

# FC_RAW80_NATIVE_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_raw80_tests tests/native_raw80_tests.cpp tests/native_raw80_fixture.cpp)
 target_link_libraries(fc_native_raw80_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_raw80_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_raw80 COMMAND fc_native_raw80_tests)
endif()
# FC_RAW80_NATIVE_TESTS_END

# FC_ANGLE_DIFFERENCE_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_angle_difference_native STATIC src/candidate_angle_difference_native.cpp)
target_link_libraries(fc_candidate_angle_difference_native PUBLIC fc_candidate_native_fp_state fc_candidate_float_classification_native fc_candidate_native_cookie_shared)
if(MSVC)
 target_compile_options(fc_candidate_angle_difference_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_angle_difference_native_tests tests/candidate_angle_difference_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_fld32_fixture.cpp tests/native_raw80_fixture.cpp)
 target_link_libraries(fc_candidate_angle_difference_native_tests PRIVATE fc_candidate_angle_difference_native)
 if(MSVC)
  target_compile_options(fc_candidate_angle_difference_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_angle_difference_native COMMAND fc_candidate_angle_difference_native_tests)
endif()
# FC_ANGLE_DIFFERENCE_NATIVE_ADDITIVE_END

# FC_ACTOR_RESOURCE_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_actor_resource_native STATIC src/candidate_actor_resource_native.cpp)
target_link_libraries(fc_candidate_actor_resource_native PUBLIC fc_candidate_native_fp_state fc_candidate_property_lookup_native)
if(MSVC)
 target_compile_options(fc_candidate_actor_resource_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_actor_resource_native_tests tests/candidate_actor_resource_native_tests.cpp)
 target_link_libraries(fc_candidate_actor_resource_native_tests PRIVATE fc_candidate_actor_resource_native)
 if(MSVC)
  target_compile_options(fc_candidate_actor_resource_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_actor_resource_native COMMAND fc_candidate_actor_resource_native_tests)
endif()
# FC_ACTOR_RESOURCE_NATIVE_ADDITIVE_END

# FC_HISTORY_SUPPRESSION_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_history_suppression_native STATIC src/candidate_history_suppression_native.cpp)
target_link_libraries(fc_candidate_history_suppression_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_history_suppression_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_history_suppression_native_tests tests/candidate_history_suppression_native_tests.cpp)
 target_link_libraries(fc_candidate_history_suppression_native_tests PRIVATE fc_candidate_history_suppression_native)
 if(MSVC)
  target_compile_options(fc_candidate_history_suppression_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_suppression_native COMMAND fc_candidate_history_suppression_native_tests)
endif()
# FC_HISTORY_SUPPRESSION_NATIVE_ADDITIVE_END

# FC_FILTER_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_filter_native STATIC src/candidate_filter_native.cpp)
target_link_libraries(fc_candidate_filter_native PUBLIC fc_candidate_native_abi)
if(MSVC)
 target_compile_options(fc_candidate_filter_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_filter_native_tests tests/candidate_filter_native_tests.cpp)
 target_link_libraries(fc_candidate_filter_native_tests PRIVATE fc_candidate_filter_native fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_candidate_filter_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_filter_native COMMAND fc_candidate_filter_native_tests)
endif()
# FC_FILTER_NATIVE_ADDITIVE_END

# FC_FEEDBACK_SELECTION_NATIVE_ADDITIVE_BEGIN
add_library(fc_target_feedback_selection_native STATIC src/target_feedback_selection_native.cpp)
target_link_libraries(fc_target_feedback_selection_native PUBLIC fc_candidate_property_lookup_native fc_candidate_float_classification_native fc_candidate_history_suppression_native fc_candidate_angle_vectors_native fc_candidate_angle_normalization_native fc_candidate_angle_difference_native fc_candidate_direction_angles_native)
if(MSVC)
 target_compile_options(fc_target_feedback_selection_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_FEEDBACK_SELECTION_NATIVE_ADDITIVE_END

# FC_PACKED_ADD_SUB29_30_TEST_BEGIN
# Exact single-instruction ADDPS/SUBPS adapters remain test-only.
if(BUILD_TESTING)
 add_executable(fc_native_packed_add_sub_tests tests/native_packed_add_sub_tests.cpp tests/native_packed_add_sub_fixture.cpp)
 target_link_libraries(fc_native_packed_add_sub_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_packed_add_sub_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_packed_add_sub COMMAND fc_native_packed_add_sub_tests)
endif()
# FC_PACKED_ADD_SUB29_30_TEST_END

# FC_FEEDBACK_SELECTION_NATIVE_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_target_feedback_selection_native_tests tests/target_feedback_selection_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_fld32_fixture.cpp tests/native_raw80_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_target_feedback_selection_native_tests PRIVATE fc_target_feedback_selection_native)
 if(MSVC)
  target_compile_options(fc_target_feedback_selection_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.target_feedback_selection_native COMMAND fc_target_feedback_selection_native_tests)
endif()
# FC_FEEDBACK_SELECTION_NATIVE_TESTS_END

# FC_SCALAR_MIN_MAX31_32_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_scalar_min_max_tests tests/native_scalar_min_max_tests.cpp tests/native_scalar_min_max_fixture.cpp)
 target_link_libraries(fc_native_scalar_min_max_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_scalar_min_max_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_scalar_min_max COMMAND fc_native_scalar_min_max_tests)
endif()
# FC_SCALAR_MIN_MAX31_32_TEST_END

# FC_ANGLE_NORMALIZATION_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_angle_normalization_native STATIC src/candidate_angle_normalization_native.cpp)
target_link_libraries(fc_candidate_angle_normalization_native PUBLIC fc_candidate_native_fp_state fc_candidate_float_classification_native fc_candidate_native_cookie_shared)
if(MSVC)
 target_compile_options(fc_candidate_angle_normalization_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_angle_normalization_native_tests tests/candidate_angle_normalization_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_scalar_min_max_fixture.cpp)
 target_link_libraries(fc_candidate_angle_normalization_native_tests PRIVATE fc_candidate_angle_normalization_native)
 if(MSVC)
  target_compile_options(fc_candidate_angle_normalization_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_angle_normalization_native COMMAND fc_candidate_angle_normalization_native_tests)
endif()
# FC_ANGLE_NORMALIZATION_NATIVE_ADDITIVE_END

# FC_CMPEQPS35_NATIVE_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_cmpeqps_tests tests/native_cmpeqps_tests.cpp tests/native_cmpeqps_fixture.cpp)
 target_link_libraries(fc_native_cmpeqps_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_cmpeqps_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_cmpeqps COMMAND fc_native_cmpeqps_tests)
endif()
# FC_CMPEQPS35_NATIVE_TESTS_END

# FC_TARGET_FEEDBACK_UPDATE_NATIVE_ADDITIVE_BEGIN
add_library(fc_target_feedback_update_native STATIC src/target_feedback_update_native.cpp)
target_link_libraries(fc_target_feedback_update_native PUBLIC fc_candidate_native_fp_state fc_candidate_history_suppression_native fc_candidate_float_classification_native fc_candidate_native_cookie_shared fc_candidate_direction_angles_native fc_candidate_filter_native fc_candidate_actor_resource_native)
if(MSVC)
 target_compile_options(fc_target_feedback_update_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_TARGET_FEEDBACK_UPDATE_NATIVE_ADDITIVE_END

# FC_FEEDBACK_POLICY_SOURCE_JOINS_BEGIN
target_link_libraries(fc_target_feedback_reader_native PUBLIC fc_target_feedback_selection_native fc_target_feedback_update_native)
# FC_FEEDBACK_POLICY_SOURCE_JOINS_END

# FC_DIRECTION_ANGLES_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_direction_angles_native STATIC src/candidate_direction_angles_native.cpp)
target_link_libraries(fc_candidate_direction_angles_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_direction_angles_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_direction_angles_native_tests tests/candidate_direction_angles_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_ucomiss_memory_fixture.cpp)
 target_link_libraries(fc_candidate_direction_angles_native_tests PRIVATE fc_candidate_direction_angles_native)
 if(MSVC)
  target_compile_options(fc_candidate_direction_angles_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_direction_angles_native COMMAND fc_candidate_direction_angles_native_tests)
endif()
# FC_DIRECTION_ANGLES_NATIVE_ADDITIVE_END

# FC_TARGET_FEEDBACK_UPDATE_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_target_feedback_update_native_tests tests/target_feedback_update_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_target_feedback_update_native_tests PRIVATE fc_target_feedback_update_native)
 if(MSVC)
  target_compile_options(fc_target_feedback_update_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.target_feedback_update_native COMMAND fc_target_feedback_update_native_tests)
endif()
# FC_TARGET_FEEDBACK_UPDATE_NATIVE_TEST_END

# FC_FEEDBACK_POLICY_SOURCE_JOIN_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_feedback_policy_source_join_tests tests/feedback_policy_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_fld32_fixture.cpp tests/native_raw80_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_feedback_policy_source_join_tests PRIVATE fc_candidate_feedback_native fc_target_feedback_selection_native)
 if(MSVC)
  target_compile_options(fc_feedback_policy_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.feedback_policy_source_join COMMAND fc_feedback_policy_source_join_tests)
endif()
# FC_FEEDBACK_POLICY_SOURCE_JOIN_TESTS_END

# FC_FEEDBACK_UPDATE_SOURCE_JOIN_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_feedback_update_source_join_tests tests/feedback_update_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_feedback_update_source_join_tests PRIVATE fc_target_feedback_update_native fc_candidate_feedback_cache_native)
 target_sources(fc_feedback_update_source_join_tests PRIVATE tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_fld32_fixture.cpp)
 if(MSVC)
  target_compile_options(fc_feedback_update_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.feedback_update_source_join COMMAND fc_feedback_update_source_join_tests)
endif()
# FC_FEEDBACK_UPDATE_SOURCE_JOIN_TEST_END

# FC_VECTOR_ROTATION_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_vector_rotation_native STATIC src/candidate_vector_rotation_native.cpp)
target_link_libraries(fc_candidate_vector_rotation_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_vector_rotation_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_vector_rotation_native_tests tests/candidate_vector_rotation_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp)
 target_link_libraries(fc_candidate_vector_rotation_native_tests PRIVATE fc_candidate_vector_rotation_native)
 if(MSVC)
  target_compile_options(fc_candidate_vector_rotation_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_vector_rotation_native COMMAND fc_candidate_vector_rotation_native_tests)
endif()
# FC_VECTOR_ROTATION_NATIVE_ADDITIVE_END

# FC_RSQRTSS36_NATIVE_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_rsqrtss_tests tests/native_rsqrtss_tests.cpp tests/native_rsqrtss_fixture.cpp)
 target_link_libraries(fc_native_rsqrtss_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_rsqrtss_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_rsqrtss COMMAND fc_native_rsqrtss_tests)
endif()
# FC_RSQRTSS36_NATIVE_TESTS_END

# FC_FEEDBACK_BOUNDS_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_feedback_bounds_native STATIC src/candidate_feedback_bounds_native.cpp)
target_link_libraries(fc_candidate_feedback_bounds_native PUBLIC fc_candidate_property_lookup_native fc_candidate_vector_rotation_native)
if(MSVC)
 target_compile_options(fc_candidate_feedback_bounds_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_feedback_bounds_native_tests tests/candidate_feedback_bounds_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_candidate_feedback_bounds_native_tests PRIVATE fc_candidate_feedback_bounds_native)
 if(MSVC)
  target_compile_options(fc_candidate_feedback_bounds_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_feedback_bounds_native COMMAND fc_candidate_feedback_bounds_native_tests)
endif()
# FC_FEEDBACK_BOUNDS_NATIVE_ADDITIVE_END

# FC_HISTORY_SHARED_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_context_shared_native STATIC src/candidate_context_shared_native.cpp)
target_link_libraries(fc_candidate_context_shared_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_context_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
add_library(fc_candidate_history_shared_native STATIC src/candidate_history_shared_native.cpp)
target_link_libraries(fc_candidate_history_shared_native PUBLIC fc_candidate_native_fp_state fc_candidate_history_suppression_native fc_candidate_property_lookup_native fc_candidate_context_shared_native)
if(MSVC)
 target_compile_options(fc_candidate_history_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_HISTORY_SHARED_NATIVE_ADDITIVE_END

# FC_HISTORY_SHARED_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_candidate_history_shared_native_tests tests/candidate_history_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_candidate_history_shared_native_tests PRIVATE fc_candidate_history_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_history_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_shared_native COMMAND fc_candidate_history_shared_native_tests)
endif()
# FC_HISTORY_SHARED_NATIVE_TEST_END



# FC_CMPNEQSS37_NATIVE_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_cmpneqss_tests tests/native_cmpneqss_tests.cpp tests/native_cmpneqss_fixture.cpp)
 target_link_libraries(fc_native_cmpneqss_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_cmpneqss_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_cmpneqss COMMAND fc_native_cmpneqss_tests)
endif()
# FC_CMPNEQSS37_NATIVE_TESTS_END

# FC_POINT_SCALAR_NATIVE_ADDITIVE_BEGIN
add_library(fc_point_scalar_native STATIC src/point_scalar_native.cpp)
target_link_libraries(fc_point_scalar_native PUBLIC fc_point_scalar_adjustment_native fc_candidate_property_lookup_native)
if(MSVC)
 target_compile_options(fc_point_scalar_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_POINT_SCALAR_NATIVE_ADDITIVE_END

# FC_HISTORY_TIME_SHARED_NATIVE_BEGIN
add_library(fc_candidate_history_time_shared_native STATIC src/candidate_history_time_shared_native.cpp)
target_link_libraries(fc_candidate_history_time_shared_native PUBLIC fc_candidate_entity_handle_native fc_candidate_property_lookup_native)
if(MSVC)
 target_compile_options(fc_candidate_history_time_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_HISTORY_TIME_SHARED_NATIVE_END

# FC_HISTORY_TIME_SHARED_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_candidate_history_time_shared_native_tests tests/candidate_history_time_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_candidate_history_time_shared_native_tests PRIVATE fc_candidate_history_time_shared_native fc_candidate_history_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_history_time_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_time_shared_native COMMAND fc_candidate_history_time_shared_native_tests)
endif()
# FC_HISTORY_TIME_SHARED_NATIVE_TEST_END




# FC_POINT_SCALAR_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_point_scalar_native_tests tests/point_scalar_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_point_scalar_native_tests PRIVATE fc_point_scalar_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_native COMMAND fc_point_scalar_native_tests)
endif()
# FC_POINT_SCALAR_NATIVE_TEST_END

# FC_UPDATE_RECOVERED_SOURCE_LINKS_BEGIN
target_link_libraries(fc_target_feedback_update_native PUBLIC fc_candidate_feedback_bounds_native fc_candidate_history_shared_native fc_point_scalar_native)
# FC_UPDATE_RECOVERED_SOURCE_LINKS_END

# FC_UPDATE_RECOVERED_SOURCE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_target_feedback_update_source_native_tests tests/target_feedback_update_source_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_target_feedback_update_source_native_tests PRIVATE fc_target_feedback_update_native)
 if(MSVC)
  target_compile_options(fc_target_feedback_update_source_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.target_feedback_update_source_native COMMAND fc_target_feedback_update_source_native_tests)
endif()
# FC_UPDATE_RECOVERED_SOURCE_TEST_END

# FC_SCALAR_PRIMARY_TRACE_NATIVE_ADDITIVE_BEGIN
add_library(fc_scalar_primary_trace_native STATIC src/scalar_primary_trace_native.cpp)
target_link_libraries(fc_scalar_primary_trace_native PUBLIC fc_candidate_native_fp_state fc_candidate_native_cookie_shared)
if(MSVC)
 target_compile_options(fc_scalar_primary_trace_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_scalar_primary_trace_native_tests tests/scalar_primary_trace_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_scalar_primary_trace_native_tests PRIVATE fc_scalar_primary_trace_native)
 if(MSVC)
  target_compile_options(fc_scalar_primary_trace_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.scalar_primary_trace_native COMMAND fc_scalar_primary_trace_native_tests)
endif()
# FC_SCALAR_PRIMARY_TRACE_NATIVE_ADDITIVE_END

# FC_SCALAR_PRIMARY_SOURCE_LINK_BEGIN
target_link_libraries(fc_point_scalar_native PUBLIC fc_scalar_primary_trace_native)
# FC_SCALAR_PRIMARY_SOURCE_LINK_END

# FC_SIMD38_40_NATIVE_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_cmple_tests tests/native_cmple_tests.cpp tests/native_cmple_fixture.cpp)
 target_link_libraries(fc_native_cmple_tests PRIVATE fc_candidate_native_fp_state)
 add_executable(fc_native_rsqrtps_tests tests/native_rsqrtps_tests.cpp tests/native_rsqrtps_fixture.cpp)
 target_link_libraries(fc_native_rsqrtps_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_cmple_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  target_compile_options(fc_native_rsqrtps_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_cmple COMMAND fc_native_cmple_tests)
 add_test(NAME research.native_rsqrtps COMMAND fc_native_rsqrtps_tests)
endif()
# FC_SIMD38_40_NATIVE_TESTS_END

# FC_ENTRY_TEST_SHARED_NATIVE_ADDITIVE_BEGIN
add_library(fc_candidate_entry_test_shared_native STATIC src/candidate_entry_test_shared_native.cpp)
target_link_libraries(fc_candidate_entry_test_shared_native PUBLIC fc_candidate_property_lookup_native fc_candidate_context_shared_native)
if(MSVC)
 target_compile_options(fc_candidate_entry_test_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_ENTRY_TEST_SHARED_NATIVE_ADDITIVE_END

# FC_ENTRY_TEST_SHARED_NATIVE_TESTS_BEGIN
if(BUILD_TESTING)
 add_executable(fc_candidate_entry_test_shared_native_tests tests/candidate_entry_test_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_candidate_entry_test_shared_native_tests PRIVATE fc_candidate_entry_test_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_entry_test_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_entry_test_shared_native COMMAND fc_candidate_entry_test_shared_native_tests)
endif()
# FC_ENTRY_TEST_SHARED_NATIVE_TESTS_END

# FC_HISTORY_INDEX_SHARED_NATIVE_BEGIN
add_library(fc_candidate_history_index_shared_native STATIC src/candidate_history_index_shared_native.cpp)
target_link_libraries(fc_candidate_history_index_shared_native PUBLIC fc_candidate_native_cookie_shared)
if(MSVC)
 target_compile_options(fc_candidate_history_index_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_HISTORY_INDEX_SHARED_NATIVE_END

# FC_ENTRY_TEST_INDEX_SOURCE_JOIN_BEGIN
target_link_libraries(fc_candidate_entry_test_shared_native PUBLIC fc_candidate_history_index_shared_native)
# FC_ENTRY_TEST_INDEX_SOURCE_JOIN_END

# FC_ENTRY_TEST_INDEX_SOURCE_JOIN_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_entry_history_index_source_join_tests tests/entry_history_index_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_entry_history_index_source_join_tests PRIVATE fc_candidate_entry_test_shared_native)
 if(MSVC)
  target_compile_options(fc_entry_history_index_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.entry_history_index_source_join COMMAND fc_entry_history_index_source_join_tests)
endif()
# FC_ENTRY_TEST_INDEX_SOURCE_JOIN_TEST_END

# FC_HISTORY_ENTRY_SOURCE_JOIN_BEGIN
target_link_libraries(fc_candidate_history_shared_native PUBLIC fc_candidate_entry_test_shared_native)
if(BUILD_TESTING)
 add_executable(fc_history_entry_source_join_tests tests/history_entry_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_history_entry_source_join_tests PRIVATE fc_candidate_history_shared_native)
 if(MSVC)
  target_compile_options(fc_history_entry_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.history_entry_source_join COMMAND fc_history_entry_source_join_tests)
endif()
# FC_HISTORY_ENTRY_SOURCE_JOIN_END

# FC_HISTORY_INDEX_SHARED_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_candidate_history_index_shared_native_tests tests/candidate_history_index_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_candidate_history_index_shared_native_tests PRIVATE fc_candidate_history_index_shared_native fc_candidate_history_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_history_index_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_index_shared_native COMMAND fc_candidate_history_index_shared_native_tests)
endif()
# FC_HISTORY_INDEX_SHARED_NATIVE_TEST_END

# FC_MATRIX_PROCESSOR_SHARED_NATIVE_BEGIN
add_library(fc_candidate_matrix_processor_shared_native STATIC src/candidate_matrix_processor_shared_native.cpp)
target_link_libraries(fc_candidate_matrix_processor_shared_native PUBLIC fc_candidate_history_suppression_native fc_candidate_angle_vectors_native fc_candidate_property_lookup_native)
if(MSVC)
 target_compile_options(fc_candidate_matrix_processor_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_MATRIX_PROCESSOR_SHARED_NATIVE_END

# FC_MATRIX_PROCESSOR_SHARED_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_candidate_matrix_processor_shared_native_tests tests/candidate_matrix_processor_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_candidate_matrix_processor_shared_native_tests PRIVATE fc_candidate_matrix_processor_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_matrix_processor_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_matrix_processor_shared_native COMMAND fc_candidate_matrix_processor_shared_native_tests)
endif()
# FC_MATRIX_PROCESSOR_SHARED_NATIVE_TEST_END

# FC_ENTRY_MATRIX_SOURCE_JOIN_BEGIN
target_link_libraries(fc_candidate_entry_test_shared_native PUBLIC fc_candidate_matrix_processor_shared_native)
if(BUILD_TESTING)
 add_executable(fc_entry_matrix_source_join_tests tests/entry_matrix_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_entry_matrix_source_join_tests PRIVATE fc_candidate_entry_test_shared_native)
 if(MSVC)
  target_compile_options(fc_entry_matrix_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.entry_matrix_source_join COMMAND fc_entry_matrix_source_join_tests)
endif()
# FC_ENTRY_MATRIX_SOURCE_JOIN_END

# FC_SCALAR_WITHOUT_TRACE_NATIVE_ADDITIVE_BEGIN
add_library(fc_scalar_without_target_trace_native STATIC src/scalar_without_target_trace_native.cpp)
target_link_libraries(fc_scalar_without_target_trace_native PUBLIC fc_candidate_native_fp_state fc_candidate_property_lookup_native)
if(MSVC)
 target_compile_options(fc_scalar_without_target_trace_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_SCALAR_WITHOUT_TRACE_NATIVE_ADDITIVE_END

# FC_SCALAR_TRACE_SOURCE_JOIN_LINK_BEGIN
target_link_libraries(fc_point_scalar_native PUBLIC fc_scalar_without_target_trace_native)
# FC_SCALAR_TRACE_SOURCE_JOIN_LINK_END

# FC_SCALAR_TRACE_SOURCE_JOIN_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_point_scalar_trace_source_join_tests tests/point_scalar_trace_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_point_scalar_trace_source_join_tests PRIVATE fc_point_scalar_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_trace_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_trace_source_join COMMAND fc_point_scalar_trace_source_join_tests)
endif()
# FC_SCALAR_TRACE_SOURCE_JOIN_TEST_END

# FC_SCALAR_TARGET_GATE_SHARED_NATIVE_BEGIN
add_library(fc_point_scalar_target_gate_shared_native STATIC src/point_scalar_target_gate_shared_native.cpp)
target_link_libraries(fc_point_scalar_target_gate_shared_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_point_scalar_target_gate_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_point_scalar_target_gate_shared_native_tests tests/point_scalar_target_gate_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_point_scalar_target_gate_shared_native_tests PRIVATE fc_point_scalar_target_gate_shared_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_target_gate_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_target_gate_shared_native COMMAND fc_point_scalar_target_gate_shared_native_tests)
endif()
# FC_SCALAR_TARGET_GATE_SHARED_NATIVE_END

# FC_SCALAR_FACTOR_SHARED_NATIVE_BEGIN
add_library(fc_point_scalar_factor_shared_native STATIC src/point_scalar_factor_shared_native.cpp)
target_link_libraries(fc_point_scalar_factor_shared_native PUBLIC fc_candidate_native_fp_state fc_candidate_property_lookup_native)
if(MSVC)
 target_compile_options(fc_point_scalar_factor_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_point_scalar_factor_shared_native_tests tests/point_scalar_factor_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_point_scalar_factor_shared_native_tests PRIVATE fc_point_scalar_factor_shared_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_factor_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_factor_shared_native COMMAND fc_point_scalar_factor_shared_native_tests)
endif()
# FC_SCALAR_FACTOR_SHARED_NATIVE_END

# FC_SCALAR_CONNECTED_SOURCE_JOIN_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_point_scalar_connected_source_join_tests tests/point_scalar_connected_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_point_scalar_connected_source_join_tests PRIVATE fc_point_scalar_native fc_point_scalar_target_gate_shared_native fc_point_scalar_factor_shared_native fc_point_scalar_loss_shared_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_connected_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_connected_source_join COMMAND fc_point_scalar_connected_source_join_tests)
endif()
# FC_SCALAR_CONNECTED_SOURCE_JOIN_TEST_END

# FC_LOSS_EXIT_SOURCE_JOIN_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_loss_exit_source_join_tests tests/loss_exit_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_loss_exit_source_join_tests PRIVATE fc_point_scalar_native fc_point_scalar_loss_shared_native fc_point_scalar_exit_shared_native)
 if(MSVC)
  target_compile_options(fc_loss_exit_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.loss_exit_source_join COMMAND fc_loss_exit_source_join_tests)
endif()
# FC_LOSS_EXIT_SOURCE_JOIN_TEST_END

# FC_RELATION_SHARED_NATIVE_BEGIN
add_library(fc_candidate_relation_shared_native STATIC src/candidate_relation_shared_native.cpp)
target_link_libraries(fc_candidate_relation_shared_native PUBLIC fc_candidate_native_fp_state fc_candidate_property_lookup_native)
if(MSVC)
 target_compile_options(fc_candidate_relation_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_relation_shared_native_tests tests/candidate_relation_shared_native_tests.cpp)
 target_link_libraries(fc_candidate_relation_shared_native_tests PRIVATE fc_candidate_relation_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_relation_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_relation_shared_native COMMAND fc_candidate_relation_shared_native_tests)
endif()
# FC_RELATION_SHARED_NATIVE_END

# FC_SCALAR_WITHOUT_TRACE_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_scalar_without_target_trace_native_tests tests/scalar_without_target_trace_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_scalar_without_target_trace_native_tests PRIVATE fc_scalar_without_target_trace_native)
 if(MSVC)
  target_compile_options(fc_scalar_without_target_trace_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.scalar_without_target_trace_native COMMAND fc_scalar_without_target_trace_native_tests)
endif()
# FC_SCALAR_WITHOUT_TRACE_NATIVE_TEST_END

# FC_HISTORY_LOOKUP_SHARED_NATIVE_BEGIN
add_library(fc_candidate_history_lookup_shared_native STATIC src/candidate_history_lookup_shared_native.cpp)
target_link_libraries(fc_candidate_history_lookup_shared_native PUBLIC fc_candidate_native_cookie_shared)
if(MSVC)
 target_compile_options(fc_candidate_history_lookup_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_HISTORY_LOOKUP_SHARED_NATIVE_END

# FC_HISTORY_LOOKUP_SHARED_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_candidate_history_lookup_shared_native_tests tests/candidate_history_lookup_shared_native_tests.cpp)
 target_link_libraries(fc_candidate_history_lookup_shared_native_tests PRIVATE fc_candidate_history_lookup_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_history_lookup_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_lookup_shared_native COMMAND fc_candidate_history_lookup_shared_native_tests)
endif()
# FC_HISTORY_LOOKUP_SHARED_NATIVE_TEST_END

# FC_UPDATE_CONNECTED_HISTORY_JOIN_BEGIN
if(BUILD_TESTING)
 add_executable(fc_update_connected_history_source_join_tests tests/update_connected_history_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_update_connected_history_source_join_tests PRIVATE fc_target_feedback_update_native)
 if(MSVC)
  target_compile_options(fc_update_connected_history_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.update_connected_history_source_join COMMAND fc_update_connected_history_source_join_tests)
endif()
# FC_UPDATE_CONNECTED_HISTORY_JOIN_END

# FC_HISTORY_CONNECTED_SOURCE_JOIN_BEGIN
if(BUILD_TESTING)
 add_executable(fc_history_connected_source_join_tests tests/history_connected_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_history_connected_source_join_tests PRIVATE fc_candidate_history_shared_native)
 if(MSVC)
  target_compile_options(fc_history_connected_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.history_connected_source_join COMMAND fc_history_connected_source_join_tests)
endif()
# FC_HISTORY_CONNECTED_SOURCE_JOIN_END

# FC_ENTRY_CONNECTED_SOURCE_JOIN_BEGIN
target_link_libraries(fc_candidate_entry_test_shared_native PUBLIC fc_candidate_history_lookup_shared_native)
if(BUILD_TESTING)
 add_executable(fc_entry_connected_source_join_tests tests/entry_connected_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_entry_connected_source_join_tests PRIVATE fc_candidate_entry_test_shared_native)
 if(MSVC)
  target_compile_options(fc_entry_connected_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.entry_connected_source_join COMMAND fc_entry_connected_source_join_tests)
endif()
# FC_ENTRY_CONNECTED_SOURCE_JOIN_END

# FC_HISTORY_GENERATOR_SHARED_NATIVE_BEGIN
add_library(fc_candidate_history_generator_shared_native STATIC src/candidate_history_generator_shared_native.cpp)
target_link_libraries(fc_candidate_history_generator_shared_native PUBLIC fc_candidate_native_fp_state fc_candidate_float_classification_native)
if(MSVC)
 target_compile_options(fc_candidate_history_generator_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_HISTORY_GENERATOR_SHARED_NATIVE_END

# FC_HISTORY_GENERATOR_SHARED_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_candidate_history_generator_shared_native_tests tests/candidate_history_generator_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_candidate_history_generator_shared_native_tests PRIVATE fc_candidate_history_generator_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_history_generator_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_generator_shared_native COMMAND fc_candidate_history_generator_shared_native_tests)
endif()
# FC_HISTORY_GENERATOR_SHARED_NATIVE_TEST_END

# FC_LOOKUP_GENERATOR_SOURCE_JOIN_BEGIN
target_link_libraries(fc_candidate_history_lookup_shared_native PUBLIC fc_candidate_history_generator_shared_native)
if(BUILD_TESTING)
 add_executable(fc_lookup_generator_source_join_tests tests/lookup_generator_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_lookup_generator_source_join_tests PRIVATE fc_candidate_history_lookup_shared_native)
 if(MSVC)
  target_compile_options(fc_lookup_generator_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.lookup_generator_source_join COMMAND fc_lookup_generator_source_join_tests)
endif()
# FC_LOOKUP_GENERATOR_SOURCE_JOIN_END

# FC_POINT_SCALAR_LOSS_SHARED_NATIVE_BEGIN
add_library(fc_point_scalar_loss_shared_native STATIC src/point_scalar_loss_shared_native.cpp)
target_link_libraries(fc_point_scalar_loss_shared_native PUBLIC fc_candidate_native_fp_state fc_candidate_native_cookie_shared)
if(MSVC)
 target_compile_options(fc_point_scalar_loss_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_point_scalar_loss_shared_native_tests tests/point_scalar_loss_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_point_scalar_loss_shared_native_tests PRIVATE fc_point_scalar_loss_shared_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_loss_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_loss_shared_native COMMAND fc_point_scalar_loss_shared_native_tests)
endif()
# FC_POINT_SCALAR_LOSS_SHARED_NATIVE_END

# FC_FEEDBACK_CONNECTED_POLICY_JOIN_BEGIN
if(BUILD_TESTING)
 add_executable(fc_feedback_connected_policy_source_join_tests tests/feedback_connected_policy_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_fld32_fixture.cpp tests/native_raw80_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_feedback_connected_policy_source_join_tests PRIVATE fc_candidate_feedback_native fc_target_feedback_selection_native)
 add_executable(fc_feedback_connected_update_source_join_tests tests/feedback_connected_update_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_feedback_connected_update_source_join_tests PRIVATE fc_target_feedback_update_native fc_candidate_feedback_cache_native fc_candidate_feedback_native)
 if(MSVC)
  target_compile_options(fc_feedback_connected_policy_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  target_compile_options(fc_feedback_connected_update_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.feedback_connected_policy_source_join COMMAND fc_feedback_connected_policy_source_join_tests)
 add_test(NAME research.feedback_connected_update_source_join COMMAND fc_feedback_connected_update_source_join_tests)
endif()
# FC_FEEDBACK_CONNECTED_POLICY_JOIN_END

# FC_SCALAR_CONNECTED_SOURCE_LINK_BEGIN
target_link_libraries(fc_point_scalar_native PUBLIC fc_point_scalar_target_gate_shared_native fc_point_scalar_factor_shared_native fc_point_scalar_loss_shared_native)
# FC_SCALAR_CONNECTED_SOURCE_LINK_END

# FC_SCALAR_CONNECTED_OUTER_TEST_ADAPTERS_BEGIN
if(BUILD_TESTING)
 foreach(connected_target fc_update_connected_history_source_join_tests fc_feedback_connected_policy_source_join_tests fc_feedback_connected_update_source_join_tests)
  target_sources(${connected_target} PRIVATE tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp)
 endforeach()
endif()
# FC_SCALAR_CONNECTED_OUTER_TEST_ADAPTERS_END

# FC_GROWTH_EXIT_SOURCE_LINKS_BEGIN
target_link_libraries(fc_candidate_history_generator_shared_native PUBLIC fc_candidate_history_growth_shared_native)
target_link_libraries(fc_point_scalar_loss_shared_native PUBLIC fc_point_scalar_exit_shared_native)
# FC_GROWTH_EXIT_SOURCE_LINKS_END

# FC_SCALAR_EXIT_SHARED_NATIVE_BEGIN
add_library(fc_point_scalar_exit_shared_native STATIC src/point_scalar_exit_shared_native.cpp)
target_link_libraries(fc_point_scalar_exit_shared_native PUBLIC fc_candidate_native_fp_state fc_candidate_filter_native fc_scalar_primary_trace_native fc_candidate_native_cookie_shared)
if(MSVC)
 target_compile_options(fc_point_scalar_exit_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_point_scalar_exit_shared_native_tests tests/point_scalar_exit_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_point_scalar_exit_shared_native_tests PRIVATE fc_point_scalar_exit_shared_native)
 if(MSVC)
  target_compile_options(fc_point_scalar_exit_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.point_scalar_exit_shared_native COMMAND fc_point_scalar_exit_shared_native_tests)
endif()
# FC_SCALAR_EXIT_SHARED_NATIVE_END
# FC_HISTORY_GROWTH_SHARED_NATIVE_BEGIN
add_library(fc_candidate_history_growth_shared_native STATIC src/candidate_history_growth_shared_native.cpp)
target_link_libraries(fc_candidate_history_growth_shared_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_candidate_history_growth_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_history_growth_shared_native_tests tests/candidate_history_growth_shared_native_tests.cpp)
 target_link_libraries(fc_candidate_history_growth_shared_native_tests PRIVATE fc_candidate_history_growth_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_history_growth_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_history_growth_shared_native COMMAND fc_candidate_history_growth_shared_native_tests)
endif()
# FC_HISTORY_GROWTH_SHARED_NATIVE_END

# FC_MOVEMENT_TRACE_SHARED_NATIVE_BEGIN
add_library(fc_candidate_movement_trace_shared_native STATIC src/candidate_movement_trace_shared_native.cpp)
target_link_libraries(fc_candidate_movement_trace_shared_native PUBLIC fc_candidate_native_fp_state fc_candidate_native_cookie_shared)
if(MSVC)
 target_compile_options(fc_candidate_movement_trace_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_candidate_movement_trace_shared_native_tests tests/candidate_movement_trace_shared_native_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_candidate_movement_trace_shared_native_tests PRIVATE fc_candidate_movement_trace_shared_native)
 if(MSVC)
  target_compile_options(fc_candidate_movement_trace_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.candidate_movement_trace_shared_native COMMAND fc_candidate_movement_trace_shared_native_tests)
endif()
# FC_MOVEMENT_TRACE_SHARED_NATIVE_END

# FC_RELATION_SOURCE_LINK_BEGIN
target_link_libraries(fc_point_scalar_loss_shared_native PUBLIC fc_candidate_relation_shared_native)
# FC_RELATION_SOURCE_LINK_END



# FC_LOSS_RELATION_SOURCE_JOIN_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_loss_relation_source_join_tests tests/loss_relation_source_join_tests.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_loss_relation_source_join_tests PRIVATE fc_point_scalar_native fc_point_scalar_loss_shared_native fc_point_scalar_exit_shared_native fc_candidate_relation_shared_native)
 if(MSVC)
  target_compile_options(fc_loss_relation_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.loss_relation_source_join COMMAND fc_loss_relation_source_join_tests)
endif()
# FC_LOSS_RELATION_SOURCE_JOIN_TEST_END

# FC_FMOD_X87_PROTOCOL_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_fmod_x87_protocol_tests tests/native_fmod_x87_protocol_tests.cpp)
 target_link_libraries(fc_native_fmod_x87_protocol_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_fmod_x87_protocol_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_fmod_x87_protocol COMMAND fc_native_fmod_x87_protocol_tests)
endif()
# FC_FMOD_X87_PROTOCOL_TEST_END

# FC_NATIVE_FMOD_SHARED_NATIVE_BEGIN
add_library(fc_native_fmod_shared_native STATIC src/native_fmod_shared_native.cpp)
target_link_libraries(fc_native_fmod_shared_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_native_fmod_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
# FC_NATIVE_FMOD_SHARED_NATIVE_END

# FC_NATIVE_FMOD_X87_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_fmod_x87_tests tests/native_fmod_x87_tests.cpp tests/native_fmod_x87_fixture.cpp)
 target_link_libraries(fc_native_fmod_x87_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_fmod_x87_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_fmod_x87 COMMAND fc_native_fmod_x87_tests)
endif()
# FC_NATIVE_FMOD_X87_TEST_END

# FC_NATIVE_FMOD_SHARED_NATIVE_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_fmod_shared_native_tests tests/native_fmod_shared_native_tests.cpp tests/native_fmod_x87_fixture.cpp)
 target_link_libraries(fc_native_fmod_shared_native_tests PRIVATE fc_native_fmod_shared_native)
 if(MSVC)
  target_compile_options(fc_native_fmod_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_fmod_shared_native COMMAND fc_native_fmod_shared_native_tests)
endif()
# FC_NATIVE_FMOD_SHARED_NATIVE_TEST_END

# FC_ANGLE_FMOD_SOURCE_LINK_BEGIN
target_link_libraries(fc_candidate_angle_normalization_native PUBLIC fc_native_fmod_shared_native)
target_link_libraries(fc_candidate_angle_difference_native PUBLIC fc_native_fmod_shared_native)
# FC_ANGLE_FMOD_SOURCE_LINK_END

# FC_ANGLE_NORMALIZATION_FMOD_SOURCE_JOIN_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_angle_normalization_fmod_source_join_tests tests/angle_normalization_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_scalar_min_max_fixture.cpp)
 target_link_libraries(fc_angle_normalization_fmod_source_join_tests PRIVATE fc_candidate_angle_normalization_native fc_native_fmod_shared_native)
 if(MSVC)
  target_compile_options(fc_angle_normalization_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.angle_normalization_fmod_source_join COMMAND fc_angle_normalization_fmod_source_join_tests)
endif()
# FC_ANGLE_NORMALIZATION_FMOD_SOURCE_JOIN_TEST_END

# FC_ANGLE_DIFFERENCE_FMOD_SOURCE_JOIN_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_angle_difference_fmod_source_join_tests tests/angle_difference_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_fld32_fixture.cpp tests/native_raw80_fixture.cpp)
 target_link_libraries(fc_angle_difference_fmod_source_join_tests PRIVATE fc_candidate_angle_difference_native fc_native_fmod_shared_native)
 if(MSVC)
  target_compile_options(fc_angle_difference_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.angle_difference_fmod_source_join COMMAND fc_angle_difference_fmod_source_join_tests)
endif()
# FC_ANGLE_DIFFERENCE_FMOD_SOURCE_JOIN_TEST_END

# FC_GENERATOR_FMOD_SOURCE_JOIN_BEGIN
target_link_libraries(fc_candidate_history_generator_shared_native PUBLIC fc_native_fmod_shared_native)
if(BUILD_TESTING)
 add_executable(fc_generator_fmod_source_join_tests tests/generator_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_generator_fmod_source_join_tests PRIVATE fc_candidate_history_generator_shared_native)
 if(MSVC)
  target_compile_options(fc_generator_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.generator_fmod_source_join COMMAND fc_generator_fmod_source_join_tests)
endif()
# FC_GENERATOR_FMOD_SOURCE_JOIN_END

# FC_SELECTION_FMOD_SOURCE_JOIN_BEGIN
target_link_libraries(fc_target_feedback_selection_native PUBLIC fc_native_fmod_shared_native)
if(BUILD_TESTING)
 add_executable(fc_selection_fmod_source_join_tests tests/selection_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_fld32_fixture.cpp tests/native_raw80_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_selection_fmod_source_join_tests PRIVATE fc_target_feedback_selection_native)
 if(MSVC)
  target_compile_options(fc_selection_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.selection_fmod_source_join COMMAND fc_selection_fmod_source_join_tests)
endif()
# FC_SELECTION_FMOD_SOURCE_JOIN_END

# FC_COLLECTOR_FMOD_SOURCE_JOIN_BEGIN
target_link_libraries(fc_target_feedback_collection_native PUBLIC fc_native_fmod_shared_native)
if(BUILD_TESTING)
 add_executable(fc_collector_fmod_source_join_tests tests/collector_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_ucomiss_memory_fixture.cpp)
 target_link_libraries(fc_collector_fmod_source_join_tests PRIVATE fc_target_feedback_collection_native fc_target_feedback_compact_native)
 if(MSVC)
  target_compile_options(fc_collector_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.collector_fmod_source_join COMMAND fc_collector_fmod_source_join_tests)
endif()
# FC_COLLECTOR_FMOD_SOURCE_JOIN_END

# FC_COMPACT_FMOD_SOURCE_JOIN_BEGIN
target_link_libraries(fc_target_feedback_compact_native PUBLIC fc_native_fmod_shared_native)
if(BUILD_TESTING)
 add_executable(fc_compact_fmod_source_join_tests tests/compact_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_ucomiss_memory_fixture.cpp)
 target_link_libraries(fc_compact_fmod_source_join_tests PRIVATE fc_target_feedback_compact_native)
 if(MSVC)
  target_compile_options(fc_compact_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.compact_fmod_source_join COMMAND fc_compact_fmod_source_join_tests)
endif()
# FC_COMPACT_FMOD_SOURCE_JOIN_END

# FC_UPDATE_FMOD_SOURCE_JOIN_BEGIN
target_link_libraries(fc_target_feedback_update_native PUBLIC fc_native_fmod_shared_native)
if(BUILD_TESTING)
 add_executable(fc_update_fmod_source_join_tests tests/update_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_cmpneqss_fixture.cpp tests/native_rsqrtss_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_fld32_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_update_fmod_source_join_tests PRIVATE fc_target_feedback_update_native)
 if(MSVC)
  target_compile_options(fc_update_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.update_fmod_source_join COMMAND fc_update_fmod_source_join_tests)
endif()
# FC_UPDATE_FMOD_SOURCE_JOIN_END

# FC_LOOKUP_FMOD_SOURCE_JOIN_BEGIN
if(BUILD_TESTING)
 add_executable(fc_lookup_fmod_source_join_tests tests/lookup_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_lookup_fmod_source_join_tests PRIVATE fc_candidate_entry_test_shared_native)
 if(MSVC)
  target_compile_options(fc_lookup_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.lookup_fmod_source_join COMMAND fc_lookup_fmod_source_join_tests)
endif()
# FC_LOOKUP_FMOD_SOURCE_JOIN_END

# FC_ENTRY_FMOD_SOURCE_JOIN_BEGIN
if(BUILD_TESTING)
 add_executable(fc_entry_fmod_source_join_tests tests/entry_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_entry_fmod_source_join_tests PRIVATE fc_candidate_entry_test_shared_native)
 if(MSVC)
  target_compile_options(fc_entry_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.entry_fmod_source_join COMMAND fc_entry_fmod_source_join_tests)
endif()
# FC_ENTRY_FMOD_SOURCE_JOIN_END

# FC_HISTORY_FMOD_SOURCE_JOIN_BEGIN
if(BUILD_TESTING)
 add_executable(fc_history_fmod_source_join_tests tests/history_fmod_source_join_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_history_fmod_source_join_tests PRIVATE fc_candidate_history_shared_native)
 if(MSVC)
  target_compile_options(fc_history_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.history_fmod_source_join COMMAND fc_history_fmod_source_join_tests)
endif()
# FC_HISTORY_FMOD_SOURCE_JOIN_END

# FC_RUNTIME_MATH_HELPERS_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_runtime_math_helpers_tests tests/runtime_math_helpers_tests.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp)
 target_link_libraries(fc_runtime_math_helpers_tests PRIVATE fc_runtime_math_native)
 if(MSVC)
  target_compile_options(fc_runtime_math_helpers_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_helpers COMMAND fc_runtime_math_helpers_tests)
endif()
# FC_RUNTIME_MATH_HELPERS_TEST_END

# FC_DOUBLE_SSE_PROTOCOL_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_double_sse_protocol_tests tests/native_double_sse_protocol_tests.cpp)
 target_link_libraries(fc_native_double_sse_protocol_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_double_sse_protocol_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_double_sse_protocol COMMAND fc_native_double_sse_protocol_tests)
endif()
# FC_DOUBLE_SSE_PROTOCOL_TEST_END

# FC_READER_FMOD_SOURCE_JOIN_BEGIN
target_link_libraries(fc_target_feedback_reader_native PUBLIC fc_native_fmod_shared_native)
if(BUILD_TESTING)
 add_executable(fc_reader_fmod_source_join_tests tests/reader_fmod_source_join_tests.cpp tests/target_feedback_reader_native_trace.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp tests/native_cmpeqps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp)
 target_link_libraries(fc_reader_fmod_source_join_tests PRIVATE fc_target_feedback_reader_native fc_target_feedback_reader fc_candidate_feedback_cache_native)
 if(MSVC)
  target_compile_options(fc_reader_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.reader_fmod_source_join COMMAND fc_reader_fmod_source_join_tests)
endif()
# FC_READER_FMOD_SOURCE_JOIN_END

# FC_CACHE_FMOD_SOURCE_JOIN_BEGIN
if(BUILD_TESTING)
 add_executable(fc_cache_fmod_source_join_tests tests/cache_fmod_source_join_tests.cpp tests/target_feedback_reader_native_trace.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_cache_fmod_source_join_tests PRIVATE fc_candidate_feedback_cache_native fc_target_feedback_reader)
 if(MSVC)
  target_compile_options(fc_cache_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.cache_fmod_source_join COMMAND fc_cache_fmod_source_join_tests)
endif()
# FC_CACHE_FMOD_SOURCE_JOIN_END

# FC_FEEDBACK_FMOD_SOURCE_JOIN_BEGIN
if(BUILD_TESTING)
 add_executable(fc_feedback_fmod_source_join_tests tests/feedback_fmod_source_join_tests.cpp tests/target_feedback_reader_native_trace.cpp tests/native_fmod_x87_fixture.cpp src/runtime_math_fixture_fp.cpp tests/scalar_five_fixture_fp.cpp tests/native_mulps_fixture.cpp tests/native_cmpeqps_fixture.cpp tests/native_packed_add_sub_fixture.cpp tests/native_scalar_min_max_fixture.cpp tests/native_rsqrtps_fixture.cpp tests/native_cmple_fixture.cpp tests/native_ucomiss_memory_fixture.cpp tests/ucomiss_fixture_fp.cpp)
 target_link_libraries(fc_feedback_fmod_source_join_tests PRIVATE fc_candidate_feedback_native fc_target_feedback_reader)
 if(MSVC)
  target_compile_options(fc_feedback_fmod_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.feedback_fmod_source_join COMMAND fc_feedback_fmod_source_join_tests)
endif()
# FC_FEEDBACK_FMOD_SOURCE_JOIN_END

# FC_NATIVE_DOUBLE_SSE_NUMERIC_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_double_sse_tests tests/native_double_sse_tests.cpp tests/native_double_sse_fixture.cpp)
 target_link_libraries(fc_native_double_sse_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_double_sse_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_double_sse COMMAND fc_native_double_sse_tests)
endif()
# FC_NATIVE_DOUBLE_SSE_NUMERIC_TEST_END

# FC_POW_X87_PROTOCOL_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_pow_x87_protocol_tests tests/native_pow_x87_protocol_tests.cpp)
 target_link_libraries(fc_native_pow_x87_protocol_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_pow_x87_protocol_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_pow_x87_protocol COMMAND fc_native_pow_x87_protocol_tests)
endif()
# FC_POW_X87_PROTOCOL_TEST_END

# FC_NATIVE_POW_X87_NUMERIC_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_pow_x87_tests tests/native_pow_x87_tests.cpp tests/native_pow_x87_fixture.cpp)
 target_link_libraries(fc_native_pow_x87_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_pow_x87_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_pow_x87 COMMAND fc_native_pow_x87_tests)
endif()
# FC_NATIVE_POW_X87_NUMERIC_TEST_END

# FC_RUNTIME_POWER_FP_HELPERS_BEGIN
add_library(fc_runtime_power_fp_helpers STATIC src/runtime_power_fp_helpers.cpp)
target_include_directories(fc_runtime_power_fp_helpers PUBLIC include)
target_link_libraries(fc_runtime_power_fp_helpers PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_power_fp_helpers PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_power_fp_helpers_tests tests/runtime_power_fp_helpers_tests.cpp tests/native_fmod_x87_fixture.cpp)
 target_link_libraries(fc_runtime_power_fp_helpers_tests PRIVATE fc_runtime_power_fp_helpers)
 if(MSVC)
  target_compile_options(fc_runtime_power_fp_helpers_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_power_fp_helpers COMMAND fc_runtime_power_fp_helpers_tests)
endif()
# FC_RUNTIME_POWER_FP_HELPERS_END

# FC_RUNTIME_POWER_VECTOR_SOURCE_BEGIN
add_library(fc_runtime_power_vector_source STATIC src/runtime_power_vector_detail.cpp)
target_include_directories(fc_runtime_power_vector_source PUBLIC include PRIVATE src)
target_link_libraries(fc_runtime_power_vector_source PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_power_vector_source PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_power_vector_tests tests/runtime_power_vector_tests.cpp)
 target_include_directories(fc_runtime_power_vector_tests PRIVATE src)
 target_link_libraries(fc_runtime_power_vector_tests PRIVATE fc_runtime_power_vector_source)
 if(MSVC)
  target_compile_options(fc_runtime_power_vector_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_power_vector COMMAND fc_runtime_power_vector_tests)
endif()
# FC_RUNTIME_POWER_VECTOR_SOURCE_END

# FC_RUNTIME_POWER_SPECIAL_HELPERS_BEGIN
add_library(fc_runtime_power_special_helpers STATIC src/runtime_power_special_helpers.cpp)
target_include_directories(fc_runtime_power_special_helpers PUBLIC include)
target_link_libraries(fc_runtime_power_special_helpers PUBLIC fc_runtime_math_native)
if(MSVC)
 target_compile_options(fc_runtime_power_special_helpers PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_power_special_helpers_tests tests/runtime_power_special_helpers_tests.cpp tests/native_fmod_x87_fixture.cpp tests/native_pow_x87_fixture.cpp)
 target_link_libraries(fc_runtime_power_special_helpers_tests PRIVATE fc_runtime_power_special_helpers)
 if(MSVC)
  target_compile_options(fc_runtime_power_special_helpers_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_power_special_helpers COMMAND fc_runtime_power_special_helpers_tests)
endif()
# FC_RUNTIME_POWER_SPECIAL_HELPERS_END

# FC_RUNTIME_POWER_REPORT_HELPERS_BEGIN
add_library(fc_runtime_power_report_helpers STATIC src/runtime_power_report_helpers.cpp)
target_include_directories(fc_runtime_power_report_helpers PUBLIC include)
target_link_libraries(fc_runtime_power_report_helpers PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_power_report_helpers PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_power_report_helpers_tests tests/runtime_power_report_helpers_tests.cpp tests/native_fmod_x87_fixture.cpp)
 target_link_libraries(fc_runtime_power_report_helpers_tests PRIVATE fc_runtime_power_report_helpers)
 if(MSVC)
  target_compile_options(fc_runtime_power_report_helpers_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_power_report_helpers COMMAND fc_runtime_power_report_helpers_tests)
endif()
# FC_RUNTIME_POWER_REPORT_HELPERS_END

# FC_NATIVE_POWER_SHARED_NATIVE_BEGIN
add_library(fc_native_power_shared_native STATIC src/native_power_shared_native.cpp)
target_include_directories(fc_native_power_shared_native PUBLIC include)
target_link_libraries(fc_native_power_shared_native PUBLIC fc_runtime_power_fp_helpers fc_runtime_power_vector_source fc_runtime_power_special_helpers fc_runtime_power_report_helpers)
if(MSVC)
 target_compile_options(fc_native_power_shared_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_native_power_shared_native_tests tests/native_power_shared_native_tests.cpp tests/native_double_sse_fixture.cpp tests/native_fmod_x87_fixture.cpp tests/native_pow_x87_fixture.cpp)
 target_link_libraries(fc_native_power_shared_native_tests PRIVATE fc_native_power_shared_native bcrypt)
 if(MSVC)
  target_compile_options(fc_native_power_shared_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_power_shared_native COMMAND fc_native_power_shared_native_tests --coverage "${CMAKE_CURRENT_BINARY_DIR}/native-power-authored-coverage.txt")
 set(NATIVE_POWER_TEST_DATA_IMAGE "" CACHE FILEPATH "Optional explicitly supplied matching data image for power source tests; never executed")
 if(NATIVE_POWER_TEST_DATA_IMAGE)
  add_test(NAME research.native_power_shared_native_bound_data COMMAND fc_native_power_shared_native_tests --data-image "${NATIVE_POWER_TEST_DATA_IMAGE}" --coverage "${CMAKE_CURRENT_BINARY_DIR}/native-power-bound-coverage.txt")
 endif()
endif()
# FC_NATIVE_POWER_SHARED_NATIVE_END

# FC_NATIVE_REPORT_X87_PROTOCOL_TEST_BEGIN
if(BUILD_TESTING)
 add_executable(fc_native_report_x87_protocol_tests tests/native_report_x87_protocol_tests.cpp)
 target_link_libraries(fc_native_report_x87_protocol_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_report_x87_protocol_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_report_x87_protocol COMMAND fc_native_report_x87_protocol_tests)
endif()
# FC_NATIVE_REPORT_X87_PROTOCOL_TEST_END

# FC_NATIVE_REPORT_X87_NUMERIC_TEST_BEGIN
if(BUILD_TESTING AND MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
 add_executable(fc_native_report_x87_tests tests/native_report_x87_fixture_tests.cpp tests/native_report_x87_fixture.cpp)
 target_link_libraries(fc_native_report_x87_tests PRIVATE fc_candidate_native_fp_state)
 target_compile_options(fc_native_report_x87_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 add_test(NAME research.native_report_x87 COMMAND fc_native_report_x87_tests)
endif()
# FC_NATIVE_REPORT_X87_NUMERIC_TEST_END

# FC_RUNTIME_MATH_ERROR_HELPERS_BEGIN
add_library(fc_runtime_math_error_helpers STATIC src/runtime_math_error_helpers.cpp)
target_include_directories(fc_runtime_math_error_helpers PUBLIC include)
target_link_libraries(fc_runtime_math_error_helpers PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_error_helpers PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_error_helpers_tests tests/runtime_math_error_helpers_tests.cpp
  tests/native_fmod_x87_fixture.cpp tests/native_pow_x87_fixture.cpp tests/native_report_x87_fixture.cpp)
 target_link_libraries(fc_runtime_math_error_helpers_tests PRIVATE fc_runtime_math_error_helpers)
 if(MSVC)
  target_compile_options(fc_runtime_math_error_helpers_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_error_helpers COMMAND fc_runtime_math_error_helpers_tests)
endif()
# FC_RUNTIME_MATH_ERROR_HELPERS_END

# FC_NATIVE_FP_ENVIRONMENT_BEGIN
target_sources(fc_candidate_native_fp_state PRIVATE src/candidate_native_fp_environment.cpp)
if(BUILD_TESTING)
 add_executable(fc_native_fp_environment_tests tests/native_fp_environment_tests.cpp)
 target_link_libraries(fc_native_fp_environment_tests PRIVATE fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(fc_native_fp_environment_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.native_fp_environment COMMAND fc_native_fp_environment_tests)
endif()
# FC_NATIVE_FP_ENVIRONMENT_END

# FC_RUNTIME_MATH_CONTROL_HELPERS_BEGIN
add_library(fc_runtime_math_control_helpers STATIC src/runtime_math_control_helpers.cpp)
target_include_directories(fc_runtime_math_control_helpers PUBLIC include)
target_link_libraries(fc_runtime_math_control_helpers PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_control_helpers PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_control_helpers_tests tests/runtime_math_control_helpers_tests.cpp)
 target_link_libraries(fc_runtime_math_control_helpers_tests PRIVATE fc_runtime_math_control_helpers)
 if(MSVC)
  target_compile_options(fc_runtime_math_control_helpers_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_control_helpers COMMAND fc_runtime_math_control_helpers_tests)
endif()
# FC_RUNTIME_MATH_CONTROL_HELPERS_END

# FC_RUNTIME_MATH_HANDLE_NATIVE_BEGIN
add_library(fc_runtime_math_handle_native STATIC src/runtime_math_handle_native.cpp)
target_include_directories(fc_runtime_math_handle_native PUBLIC include)
target_link_libraries(fc_runtime_math_handle_native PUBLIC fc_runtime_math_error_helpers fc_runtime_math_control_helpers)
if(MSVC)
 target_compile_options(fc_runtime_math_handle_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_handle_native_tests tests/runtime_math_handle_native_tests.cpp
  tests/native_fmod_x87_fixture.cpp tests/native_pow_x87_fixture.cpp tests/native_report_x87_fixture.cpp)
 target_link_libraries(fc_runtime_math_handle_native_tests PRIVATE fc_runtime_math_handle_native)
 if(MSVC)
  target_compile_options(fc_runtime_math_handle_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_handle_native COMMAND fc_runtime_math_handle_native_tests)
endif()
# FC_RUNTIME_MATH_HANDLE_NATIVE_END

# FC_RUNTIME_MATH_CONTROLWORD_ORDINARY_BEGIN
if(BUILD_TESTING)
 add_executable(fc_runtime_math_controlword_ordinary_tests tests/runtime_math_controlword_ordinary_tests.cpp)
 target_link_libraries(fc_runtime_math_controlword_ordinary_tests PRIVATE fc_runtime_math_native)
 if(MSVC)
  target_compile_options(fc_runtime_math_controlword_ordinary_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_controlword_ordinary COMMAND fc_runtime_math_controlword_ordinary_tests)
endif()
# FC_RUNTIME_MATH_CONTROLWORD_ORDINARY_END

# FC_RUNTIME_MATH_HANDLER_ENABLED_NATIVE_BEGIN
add_library(fc_runtime_math_handler_enabled_native STATIC src/runtime_math_handler_enabled_native.cpp)
target_include_directories(fc_runtime_math_handler_enabled_native PUBLIC include)
target_link_libraries(fc_runtime_math_handler_enabled_native PUBLIC fc_candidate_native_fp_state)
target_compile_features(fc_runtime_math_handler_enabled_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_runtime_math_handler_enabled_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_handler_enabled_native_tests tests/runtime_math_handler_enabled_native_tests.cpp)
 target_include_directories(fc_runtime_math_handler_enabled_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_handler_enabled_native_tests PRIVATE fc_runtime_math_handler_enabled_native)
 target_compile_features(fc_runtime_math_handler_enabled_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_handler_enabled_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_handler_enabled_native COMMAND fc_runtime_math_handler_enabled_native_tests)
endif()
# FC_RUNTIME_MATH_HANDLER_ENABLED_NATIVE_END

# FC_RUNTIME_MATH_HANDLER_DISPATCH_NATIVE_BEGIN
add_library(fc_runtime_math_handler_dispatch_native STATIC src/runtime_math_handler_dispatch_native.cpp)
target_include_directories(fc_runtime_math_handler_dispatch_native PUBLIC include)
target_link_libraries(fc_runtime_math_handler_dispatch_native PUBLIC fc_candidate_native_fp_state)
target_compile_features(fc_runtime_math_handler_dispatch_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_runtime_math_handler_dispatch_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_handler_dispatch_native_tests tests/runtime_math_handler_dispatch_native_tests.cpp)
 target_include_directories(fc_runtime_math_handler_dispatch_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_handler_dispatch_native_tests PRIVATE fc_runtime_math_handler_dispatch_native)
 target_compile_features(fc_runtime_math_handler_dispatch_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_handler_dispatch_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_handler_dispatch_native COMMAND fc_runtime_math_handler_dispatch_native_tests)
endif()
# FC_RUNTIME_MATH_HANDLER_DISPATCH_NATIVE_END

# FC_RUNTIME_MATH_ERROR_SLOT_NATIVE_BEGIN
add_library(fc_runtime_math_error_slot_native STATIC src/runtime_math_error_slot_native.cpp)
target_include_directories(fc_runtime_math_error_slot_native PUBLIC include)
target_compile_features(fc_runtime_math_error_slot_native PUBLIC cxx_std_20)
target_link_libraries(fc_runtime_math_error_slot_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_error_slot_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_error_slot_native_tests tests/runtime_math_error_slot_native_tests.cpp)
 target_link_libraries(fc_runtime_math_error_slot_native_tests PRIVATE fc_runtime_math_error_slot_native)
 if(MSVC)
  target_compile_options(fc_runtime_math_error_slot_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_error_slot_native COMMAND fc_runtime_math_error_slot_native_tests)
endif()
# FC_RUNTIME_MATH_ERROR_SLOT_NATIVE_END

# FC_RUNTIME_MATH_CONTEXT_GETTER_NATIVE_BEGIN
add_library(fc_runtime_math_context_getter_native STATIC src/runtime_math_context_getter_native.cpp)
target_include_directories(fc_runtime_math_context_getter_native PUBLIC include)
target_link_libraries(fc_runtime_math_context_getter_native PUBLIC fc_candidate_native_fp_state)
target_compile_features(fc_runtime_math_context_getter_native PUBLIC cxx_std_20)
if(MSVC)
 target_compile_options(fc_runtime_math_context_getter_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_context_getter_native_tests tests/runtime_math_context_getter_native_tests.cpp)
 target_include_directories(fc_runtime_math_context_getter_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_context_getter_native_tests PRIVATE fc_runtime_math_context_getter_native)
 target_compile_features(fc_runtime_math_context_getter_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_context_getter_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_context_getter_native COMMAND fc_runtime_math_context_getter_native_tests)
endif()
# FC_RUNTIME_MATH_CONTEXT_GETTER_NATIVE_END

# FC_RUNTIME_MATH_ERROR_SLOT_CONTEXT_SOURCE_JOIN_BEGIN
# Required production source linkage is unconditional, including tests-off builds.
target_link_libraries(fc_runtime_math_error_slot_native PUBLIC fc_runtime_math_context_getter_native)
if(BUILD_TESTING)
 add_executable(fc_runtime_math_error_slot_context_join_tests
  tests/runtime_math_error_slot_context_join_tests.cpp
  tests/runtime_math_error_slot_context_join_slot_observer.cpp
  tests/runtime_math_error_slot_context_join_getter_observer.cpp)
 target_include_directories(fc_runtime_math_error_slot_context_join_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_error_slot_context_join_tests PRIVATE fc_runtime_math_error_slot_native)
 target_compile_features(fc_runtime_math_error_slot_context_join_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_error_slot_context_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_error_slot_context_join COMMAND fc_runtime_math_error_slot_context_join_tests)
endif()
# FC_RUNTIME_MATH_ERROR_SLOT_CONTEXT_SOURCE_JOIN_END

# FC_RUNTIME_MATH_CONTEXT_FIELDS_NATIVE_BEGIN
add_library(fc_runtime_math_context_fields_native STATIC src/runtime_math_context_fields_native.cpp)
target_include_directories(fc_runtime_math_context_fields_native PUBLIC include)
target_compile_features(fc_runtime_math_context_fields_native PUBLIC cxx_std_20)
target_link_libraries(fc_runtime_math_context_fields_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_context_fields_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_context_fields_native_tests tests/runtime_math_context_fields_native_tests.cpp tests/runtime_math_context_fields_observer.cpp)
 target_include_directories(fc_runtime_math_context_fields_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_context_fields_native_tests PRIVATE fc_runtime_math_context_fields_native)
 target_compile_features(fc_runtime_math_context_fields_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_context_fields_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_context_fields_native COMMAND fc_runtime_math_context_fields_native_tests)
endif()
# FC_RUNTIME_MATH_CONTEXT_FIELDS_NATIVE_END

# FC_RUNTIME_MATH_GETTER_FIELDS_SOURCE_JOIN_BEGIN
# Required field-source linkage remains available when tests are disabled.
target_link_libraries(fc_runtime_math_context_getter_native PUBLIC fc_runtime_math_context_fields_native)
if(BUILD_TESTING)
 add_executable(fc_runtime_math_getter_fields_source_join_tests
  tests/runtime_math_getter_fields_adoption_tests.cpp
  tests/runtime_math_getter_fields_adoption_getter_observer.cpp
  tests/runtime_math_getter_fields_adoption_fields_observer.cpp
  tests/runtime_math_getter_fields_adoption_upper_observer.cpp)
 target_include_directories(fc_runtime_math_getter_fields_source_join_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_getter_fields_source_join_tests PRIVATE fc_runtime_math_error_slot_native)
 target_compile_features(fc_runtime_math_getter_fields_source_join_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_getter_fields_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_getter_fields_source_join COMMAND fc_runtime_math_getter_fields_source_join_tests)
endif()
# FC_RUNTIME_MATH_GETTER_FIELDS_SOURCE_JOIN_END

# FC_RUNTIME_MATH_CONTEXT_RECORD_NATIVE_BEGIN
add_library(fc_runtime_math_context_record_native STATIC src/runtime_math_context_record_native.cpp)
target_include_directories(fc_runtime_math_context_record_native PUBLIC include)
target_compile_features(fc_runtime_math_context_record_native PUBLIC cxx_std_20)
target_link_libraries(fc_runtime_math_context_record_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_context_record_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_context_record_native_tests tests/runtime_math_context_record_native_tests.cpp tests/runtime_math_context_record_observer.cpp)
 target_include_directories(fc_runtime_math_context_record_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_context_record_native_tests PRIVATE fc_runtime_math_context_record_native)
 target_compile_features(fc_runtime_math_context_record_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_context_record_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_context_record_native COMMAND fc_runtime_math_context_record_native_tests)
endif()
# FC_RUNTIME_MATH_CONTEXT_RECORD_NATIVE_END

# FC_RUNTIME_MATH_EXCEPTION_FRAME_NATIVE_BEGIN
add_library(fc_runtime_math_exception_frame_native STATIC src/runtime_math_exception_frame_native.cpp)
target_include_directories(fc_runtime_math_exception_frame_native PUBLIC include)
target_compile_features(fc_runtime_math_exception_frame_native PUBLIC cxx_std_20)
target_link_libraries(fc_runtime_math_exception_frame_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_exception_frame_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_exception_frame_native_tests tests/runtime_math_exception_frame_native_tests.cpp tests/runtime_math_exception_frame_observer.cpp)
 target_include_directories(fc_runtime_math_exception_frame_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_exception_frame_native_tests PRIVATE fc_runtime_math_exception_frame_native)
 target_compile_features(fc_runtime_math_exception_frame_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_exception_frame_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_exception_frame_native COMMAND fc_runtime_math_exception_frame_native_tests)
endif()
# FC_RUNTIME_MATH_EXCEPTION_FRAME_NATIVE_END

# FC_RUNTIME_MATH_RECORD_SLOT_NATIVE_BEGIN
add_library(fc_runtime_math_record_slot_native STATIC src/runtime_math_record_slot_native.cpp)
target_include_directories(fc_runtime_math_record_slot_native PUBLIC include)
target_compile_features(fc_runtime_math_record_slot_native PUBLIC cxx_std_20)
target_link_libraries(fc_runtime_math_record_slot_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_record_slot_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_record_slot_native_tests tests/runtime_math_record_slot_native_tests.cpp tests/runtime_math_record_slot_observer.cpp)
 target_include_directories(fc_runtime_math_record_slot_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_record_slot_native_tests PRIVATE fc_runtime_math_record_slot_native)
 target_compile_features(fc_runtime_math_record_slot_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_record_slot_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_record_slot_native COMMAND fc_runtime_math_record_slot_native_tests)
endif()
# FC_RUNTIME_MATH_RECORD_SLOT_NATIVE_END

# FC_RUNTIME_MATH_CONTEXT_LINK_NATIVE_BEGIN
add_library(fc_runtime_math_context_link_native STATIC src/runtime_math_context_link_native.cpp)
target_include_directories(fc_runtime_math_context_link_native PUBLIC include)
target_compile_features(fc_runtime_math_context_link_native PUBLIC cxx_std_20)
target_link_libraries(fc_runtime_math_context_link_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_context_link_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_context_link_native_tests tests/runtime_math_context_link_native_tests.cpp tests/runtime_math_context_link_observer.cpp)
 target_include_directories(fc_runtime_math_context_link_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_context_link_native_tests PRIVATE fc_runtime_math_context_link_native)
 target_compile_features(fc_runtime_math_context_link_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_context_link_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_context_link_native COMMAND fc_runtime_math_context_link_native_tests)
endif()
# FC_RUNTIME_MATH_CONTEXT_LINK_NATIVE_END

# FC_RUNTIME_MATH_RECORD_FRAME_SOURCE_JOIN_BEGIN
# Required frame source remains an explicit additive caller route.
target_link_libraries(fc_runtime_math_context_record_native PUBLIC fc_runtime_math_exception_frame_native)
if(BUILD_TESTING)
 add_executable(fc_runtime_math_record_frame_source_join_tests
  tests/runtime_math_record_frame_adoption_tests.cpp
  tests/runtime_math_record_frame_adoption_parent_observer.cpp
  tests/runtime_math_record_frame_adoption_frame_observer.cpp)
 target_link_libraries(fc_runtime_math_record_frame_source_join_tests PRIVATE fc_runtime_math_context_record_native)
 target_compile_features(fc_runtime_math_record_frame_source_join_tests PRIVATE cxx_std_20)
 target_compile_definitions(fc_runtime_math_record_frame_source_join_tests PRIVATE
  FC_RECORD_FRAME_PARENT_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/src/runtime_math_context_record_native.cpp"
  FC_RECORD_FRAME_CHILD_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/src/runtime_math_exception_frame_native.cpp")
 if(MSVC)
  target_compile_options(fc_runtime_math_record_frame_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_record_frame_source_join COMMAND fc_runtime_math_record_frame_source_join_tests)
endif()
# FC_RUNTIME_MATH_RECORD_FRAME_SOURCE_JOIN_END

# FC_RUNTIME_MATH_RECORD_VALUE_NATIVE_BEGIN
add_library(fc_runtime_math_record_value_native STATIC src/runtime_math_record_value_native.cpp)
target_include_directories(fc_runtime_math_record_value_native PUBLIC include)
target_compile_features(fc_runtime_math_record_value_native PUBLIC cxx_std_20)
target_link_libraries(fc_runtime_math_record_value_native PUBLIC fc_candidate_native_fp_state)
if(MSVC)
 target_compile_options(fc_runtime_math_record_value_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_record_value_native_tests tests/runtime_math_record_value_native_tests.cpp tests/runtime_math_record_value_observer.cpp)
 target_include_directories(fc_runtime_math_record_value_native_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_record_value_native_tests PRIVATE fc_runtime_math_record_value_native)
 target_compile_features(fc_runtime_math_record_value_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_record_value_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_record_value_native COMMAND fc_runtime_math_record_value_native_tests)
endif()
# FC_RUNTIME_MATH_RECORD_VALUE_NATIVE_END

# FC_RUNTIME_MATH_RECORD_SLOT_FOLLOWUP_BEGIN
if(BUILD_TESTING)
 # The unchanged legacy observer includes the paired source and renames only A185.
 # Isolate its otherwise unused A19C definition to this OBJECT target.
 get_target_property(_slot_legacy_sources fc_runtime_math_record_slot_native_tests SOURCES)
 list(REMOVE_ITEM _slot_legacy_sources tests/runtime_math_record_slot_observer.cpp "${CMAKE_CURRENT_SOURCE_DIR}/tests/runtime_math_record_slot_observer.cpp")
 set_property(TARGET fc_runtime_math_record_slot_native_tests PROPERTY SOURCES "${_slot_legacy_sources}")
 add_library(fc_legacy_record_slot_observer OBJECT tests/runtime_math_record_slot_observer.cpp)
 target_include_directories(fc_legacy_record_slot_observer PRIVATE src include)
 target_compile_definitions(fc_legacy_record_slot_observer PRIVATE apply_runtime_math_record_slot_4202a19c_ordinary=legacy_slot_observer_unexercised_followup)
 target_compile_features(fc_legacy_record_slot_observer PRIVATE cxx_std_20)
 target_sources(fc_runtime_math_record_slot_native_tests PRIVATE $<TARGET_OBJECTS:fc_legacy_record_slot_observer>)
 add_executable(fc_runtime_math_record_slot_followup_tests tests/runtime_math_record_slot_followup_tests.cpp tests/runtime_math_record_slot_followup_observer.cpp)
 target_include_directories(fc_runtime_math_record_slot_followup_tests PRIVATE src)
 target_link_libraries(fc_runtime_math_record_slot_followup_tests PRIVATE fc_runtime_math_record_slot_native)
 target_compile_features(fc_runtime_math_record_slot_followup_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_legacy_record_slot_observer PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  target_compile_options(fc_runtime_math_record_slot_followup_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_record_slot_followup COMMAND fc_runtime_math_record_slot_followup_tests)
endif()
# FC_RUNTIME_MATH_RECORD_SLOT_FOLLOWUP_END

# FC_RUNTIME_MATH_CONTEXT_RANGE_NATIVE_BEGIN
add_library(fc_runtime_math_context_range_native STATIC src/runtime_math_context_range_native.cpp)
target_include_directories(fc_runtime_math_context_range_native PUBLIC include)
target_link_libraries(fc_runtime_math_context_range_native PUBLIC fc_candidate_native_fp_state)
target_compile_features(fc_runtime_math_context_range_native PRIVATE cxx_std_20)
if(MSVC)
 target_compile_options(fc_runtime_math_context_range_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_context_range_native_tests tests/runtime_math_context_range_native_tests.cpp tests/runtime_math_context_range_observer.cpp)
 target_include_directories(fc_runtime_math_context_range_native_tests PRIVATE src)
 target_compile_definitions(fc_runtime_math_context_range_native_tests PRIVATE FC_CONTEXT_RANGE_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/src/runtime_math_context_range_native.cpp")
 target_link_libraries(fc_runtime_math_context_range_native_tests PRIVATE fc_runtime_math_context_range_native)
 target_compile_features(fc_runtime_math_context_range_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_context_range_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_context_range_native COMMAND fc_runtime_math_context_range_native_tests)
endif()
# FC_RUNTIME_MATH_CONTEXT_RANGE_NATIVE_END

# FC_RUNTIME_MATH_RECORD_VALUE_SLOT_SOURCE_JOIN_BEGIN
# The required value route enters ordinary A19C; only the nested CALL6 is opaque.
target_link_libraries(fc_runtime_math_record_value_native PUBLIC fc_runtime_math_record_slot_native)
if(BUILD_TESTING)
 # The published followup block normally owns this isolated legacy adapter.
 # Retain that OBJECT target when present; otherwise create it without editing fixtures.
 if(NOT TARGET fc_legacy_record_slot_observer)
  get_target_property(_value_slot_legacy_sources fc_runtime_math_record_slot_native_tests SOURCES)
  list(REMOVE_ITEM _value_slot_legacy_sources
   tests/runtime_math_record_slot_observer.cpp
   "${CMAKE_CURRENT_SOURCE_DIR}/tests/runtime_math_record_slot_observer.cpp")
  set_property(TARGET fc_runtime_math_record_slot_native_tests PROPERTY SOURCES "${_value_slot_legacy_sources}")
  add_library(fc_legacy_record_slot_observer OBJECT tests/runtime_math_record_slot_observer.cpp)
  target_include_directories(fc_legacy_record_slot_observer PRIVATE src include)
  target_compile_definitions(fc_legacy_record_slot_observer PRIVATE
   apply_runtime_math_record_slot_4202a19c_ordinary=legacy_slot_observer_unexercised_followup)
  target_compile_features(fc_legacy_record_slot_observer PRIVATE cxx_std_20)
  if(MSVC)
   target_compile_options(fc_legacy_record_slot_observer PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  endif()
  target_sources(fc_runtime_math_record_slot_native_tests PRIVATE $<TARGET_OBJECTS:fc_legacy_record_slot_observer>)
 endif()
 add_executable(fc_runtime_math_record_value_slot_source_join_tests
  tests/runtime_math_record_value_slot_source_join_tests.cpp
  tests/runtime_math_record_value_slot_parent_observer.cpp
  tests/runtime_math_record_value_slot_child_observer.cpp)
 target_include_directories(fc_runtime_math_record_value_slot_source_join_tests PRIVATE src)
 target_compile_definitions(fc_runtime_math_record_value_slot_source_join_tests PRIVATE
  FC_RECORD_VALUE_SLOT_PARENT_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/src/runtime_math_record_value_native.cpp"
  FC_RECORD_VALUE_SLOT_CHILD_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/src/runtime_math_record_slot_native.cpp")
 target_link_libraries(fc_runtime_math_record_value_slot_source_join_tests PRIVATE fc_runtime_math_record_value_native)
 target_compile_features(fc_runtime_math_record_value_slot_source_join_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_record_value_slot_source_join_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_record_value_slot_source_join COMMAND fc_runtime_math_record_value_slot_source_join_tests)
endif()
# FC_RUNTIME_MATH_RECORD_VALUE_SLOT_SOURCE_JOIN_END

# FC_RUNTIME_MATH_CONTEXT_CLEANUP_NATIVE_BEGIN
add_library(fc_runtime_math_context_cleanup_native STATIC src/runtime_math_context_cleanup_native.cpp)
target_include_directories(fc_runtime_math_context_cleanup_native PUBLIC include)
target_link_libraries(fc_runtime_math_context_cleanup_native PUBLIC fc_candidate_native_fp_state)
target_compile_features(fc_runtime_math_context_cleanup_native PRIVATE cxx_std_20)
if(MSVC)
 target_compile_options(fc_runtime_math_context_cleanup_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_context_cleanup_native_tests tests/runtime_math_context_cleanup_native_tests.cpp tests/runtime_math_context_cleanup_observer.cpp)
 target_include_directories(fc_runtime_math_context_cleanup_native_tests PRIVATE src)
 target_compile_definitions(fc_runtime_math_context_cleanup_native_tests PRIVATE FC_CONTEXT_CLEANUP_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/src/runtime_math_context_cleanup_native.cpp")
 target_link_libraries(fc_runtime_math_context_cleanup_native_tests PRIVATE fc_runtime_math_context_cleanup_native)
 target_compile_features(fc_runtime_math_context_cleanup_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_context_cleanup_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_context_cleanup_native COMMAND fc_runtime_math_context_cleanup_native_tests)
 set_tests_properties(research.runtime_math_context_cleanup_native PROPERTIES TIMEOUT 30)
endif()
# FC_RUNTIME_MATH_CONTEXT_CLEANUP_NATIVE_END

# FC_RUNTIME_MATH_CONTEXT_CLEANUP_D016_NATIVE_BEGIN
add_library(fc_runtime_math_context_cleanup_d016_native STATIC src/runtime_math_context_cleanup_d016_native.cpp)
target_include_directories(fc_runtime_math_context_cleanup_d016_native PUBLIC include)
target_link_libraries(fc_runtime_math_context_cleanup_d016_native PUBLIC fc_candidate_native_fp_state)
target_compile_features(fc_runtime_math_context_cleanup_d016_native PRIVATE cxx_std_20)
if(MSVC)
 target_compile_options(fc_runtime_math_context_cleanup_d016_native PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_context_cleanup_d016_native_tests tests/runtime_math_context_cleanup_d016_native_tests.cpp tests/runtime_math_context_cleanup_d016_observer.cpp)
 target_include_directories(fc_runtime_math_context_cleanup_d016_native_tests PRIVATE src)
 target_compile_definitions(fc_runtime_math_context_cleanup_d016_native_tests PRIVATE FC_CONTEXT_CLEANUP_D016_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/src/runtime_math_context_cleanup_d016_native.cpp")
 target_link_libraries(fc_runtime_math_context_cleanup_d016_native_tests PRIVATE fc_runtime_math_context_cleanup_d016_native)
 target_compile_features(fc_runtime_math_context_cleanup_d016_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_context_cleanup_d016_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_context_cleanup_d016_native COMMAND fc_runtime_math_context_cleanup_d016_native_tests)
 set_tests_properties(research.runtime_math_context_cleanup_d016_native PROPERTIES TIMEOUT 30)
endif()
# FC_RUNTIME_MATH_CONTEXT_CLEANUP_D016_NATIVE_END

# FC_RUNTIME_MATH_ERROR_CONTEXT_CYCLE_BEGIN
add_library(fc_runtime_math_error_code_map_native STATIC src/runtime_math_error_code_map_native.cpp)
add_library(fc_runtime_math_context_storage_release_native STATIC src/runtime_math_context_storage_release_native.cpp)
add_library(fc_runtime_math_context_range_cleanup_native STATIC src/runtime_math_context_range_cleanup_native.cpp)
foreach(item fc_runtime_math_error_code_map_native fc_runtime_math_context_storage_release_native fc_runtime_math_context_range_cleanup_native)
 target_include_directories(${item} PUBLIC include)
 target_compile_features(${item} PUBLIC cxx_std_20)
 target_link_libraries(${item} PUBLIC fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(${item} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
endforeach()

# These dependencies are required for ordinary source calls in tests-off builds.
target_link_libraries(fc_runtime_math_context_storage_release_native PUBLIC fc_runtime_math_error_code_map_native fc_runtime_math_error_slot_native)
target_link_libraries(fc_runtime_math_context_getter_native PUBLIC fc_runtime_math_context_storage_release_native)
target_link_libraries(fc_runtime_math_context_cleanup_d016_native PUBLIC fc_runtime_math_context_storage_release_native)
target_link_libraries(fc_runtime_math_context_cleanup_native PUBLIC fc_runtime_math_context_storage_release_native)
target_link_libraries(fc_runtime_math_context_range_native PUBLIC fc_runtime_math_context_storage_release_native)
target_link_libraries(fc_runtime_math_context_range_cleanup_native PUBLIC fc_runtime_math_context_cleanup_native fc_runtime_math_context_range_native)

if(BUILD_TESTING)
 add_executable(fc_runtime_math_error_context_cycle_native_tests
  tests/runtime_math_error_context_cycle/fixture.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_cleanup_d016_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_cleanup_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_fields_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_getter_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_range_cleanup_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_range_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_storage_release_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_error_code_map_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_error_slot_observer.cpp)
 target_link_libraries(fc_runtime_math_error_context_cycle_native_tests PRIVATE
  fc_runtime_math_context_cleanup_d016_native fc_runtime_math_context_cleanup_native
  fc_runtime_math_context_range_cleanup_native)
 target_include_directories(fc_runtime_math_error_context_cycle_native_tests SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../runtime/neverlose")
 target_compile_features(fc_runtime_math_error_context_cycle_native_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_error_context_cycle_native_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_error_context_cycle_native
  COMMAND fc_runtime_math_error_context_cycle_native_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/runtime_math_error_context_cycle/inputs.json")
 set_tests_properties(research.runtime_math_error_context_cycle_native PROPERTIES TIMEOUT 120)
endif()
# FC_RUNTIME_MATH_ERROR_CONTEXT_CYCLE_END

# FC_RUNTIME_MATH_CONTEXT_ALLOCATION_SOURCE_BEGIN
add_library(fc_runtime_math_context_allocation_mode_native STATIC src/runtime_math_context_allocation_mode_native.cpp)
add_library(fc_runtime_math_context_allocation_native STATIC src/runtime_math_context_allocation_native.cpp)
foreach(item fc_runtime_math_context_allocation_mode_native fc_runtime_math_context_allocation_native)
 target_include_directories(${item} PUBLIC include)
 target_compile_features(${item} PUBLIC cxx_std_20)
 target_link_libraries(${item} PUBLIC fc_candidate_native_fp_state)
 if(MSVC)
  target_compile_options(${item} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
endforeach()
# Required source edges remain linked with testing disabled.
target_link_libraries(fc_runtime_math_context_allocation_native PUBLIC fc_runtime_math_context_allocation_mode_native fc_runtime_math_error_slot_native)
target_link_libraries(fc_runtime_math_context_getter_native PUBLIC fc_runtime_math_context_allocation_native)
if(BUILD_TESTING)
 # Existing base-route checks compile all newly declared observer overloads.
 target_sources(fc_runtime_math_error_context_cycle_native_tests PRIVATE
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_allocation_observer.cpp
  tests/runtime_math_error_context_cycle/observers/runtime_math_context_allocation_mode_observer.cpp)
 add_executable(fc_runtime_math_context_allocation_source_tests
  tests/runtime_math_context_allocation/fixture.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_allocation_mode_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_allocation_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_cleanup_d016_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_cleanup_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_fields_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_getter_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_range_cleanup_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_range_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_context_storage_release_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_error_code_map_observer.cpp
  tests/runtime_math_context_allocation/observers/runtime_math_error_slot_observer.cpp
 )
 target_link_libraries(fc_runtime_math_context_allocation_source_tests PRIVATE
  fc_runtime_math_context_cleanup_d016_native fc_runtime_math_context_cleanup_native
  fc_runtime_math_context_range_cleanup_native fc_runtime_math_context_allocation_native)
 target_include_directories(fc_runtime_math_context_allocation_source_tests SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../runtime/neverlose")
 target_compile_features(fc_runtime_math_context_allocation_source_tests PRIVATE cxx_std_20)
 if(MSVC)
  target_compile_options(fc_runtime_math_context_allocation_source_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
 endif()
 add_test(NAME research.runtime_math_context_allocation_source
  COMMAND fc_runtime_math_context_allocation_source_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/runtime_math_context_allocation/inputs.json")
 set_tests_properties(research.runtime_math_context_allocation_source PROPERTIES TIMEOUT 120)
endif()
# FC_RUNTIME_MATH_CONTEXT_ALLOCATION_SOURCE_END

# FC_RUNTIME_MATH_CONTEXT_COMPOSED_SOURCE_BEGIN
add_library(fc_runtime_math_context_composed_source STATIC
 src/runtime_math_composed_context_link_native.cpp
 src/runtime_math_composed_context_record_native.cpp
 src/runtime_math_error_context_composed_calls.cpp
 src/runtime_math_composed_context_cleanup_d016_native.cpp
 src/runtime_math_composed_context_cleanup_native.cpp
 src/runtime_math_composed_context_range_native.cpp
 src/runtime_math_composed_context_range_cleanup_native.cpp
 src/runtime_math_composed_context_storage_release_native.cpp
 src/runtime_math_composed_context_getter_native.cpp
 src/runtime_math_composed_error_slot_native.cpp
 src/runtime_math_composed_context_fields_native.cpp
 src/runtime_math_composed_context_allocation_native.cpp
 src/runtime_math_composed_allocation_handler_native.cpp
 src/runtime_math_composed_handler_getter_native.cpp
 src/runtime_math_composed_handler_decoder_native.cpp
 src/runtime_math_composed_indexed_state_calls_native.cpp
 src/runtime_math_composed_context_record_cleanup_native.cpp
)
target_include_directories(fc_runtime_math_context_composed_source PUBLIC include)
target_compile_features(fc_runtime_math_context_composed_source PUBLIC cxx_std_20)
target_link_libraries(fc_runtime_math_context_composed_source PUBLIC
 fc_runtime_math_error_code_map_native fc_runtime_math_context_allocation_mode_native fc_runtime_math_exception_frame_native)
if(MSVC)
 target_compile_options(fc_runtime_math_context_composed_source PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
endif()
if(BUILD_TESTING)
 add_executable(fc_runtime_math_context_composed_source_tests
  tests/runtime_math_context_composed/fixture.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_allocation_handler_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_allocation_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_cleanup_d016_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_cleanup_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_fields_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_getter_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_link_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_range_cleanup_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_range_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_record_cleanup_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_record_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_context_storage_release_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_error_slot_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_handler_decoder_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_handler_getter_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_composed_indexed_state_calls_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_error_context_composed_calls.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_error_code_map_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_context_allocation_mode_native.cpp
  tests/runtime_math_context_composed/observers/context611_observer_runtime_math_exception_frame_native.cpp
 )
 target_include_directories(fc_runtime_math_context_composed_source_tests PRIVATE src tests/runtime_math_context_composed)
 target_include_directories(fc_runtime_math_context_composed_source_tests SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../runtime/neverlose")
 target_link_libraries(fc_runtime_math_context_composed_source_tests PRIVATE fc_runtime_math_context_composed_source)
 target_compile_features(fc_runtime_math_context_composed_source_tests PRIVATE cxx_std_20)
 add_executable(fc_native_abi_fs0_capture_tests tests/native_abi_fs0_capture_tests.cpp)
 target_link_libraries(fc_native_abi_fs0_capture_tests PRIVATE fc_candidate_native_abi)
 target_compile_features(fc_native_abi_fs0_capture_tests PRIVATE cxx_std_20)
 if(MSVC)
  foreach(item fc_runtime_math_context_composed_source_tests fc_native_abi_fs0_capture_tests)
   target_compile_options(${item} PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  endforeach()
 endif()
 add_test(NAME research.runtime_math_context_composed_source COMMAND fc_runtime_math_context_composed_source_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/runtime_math_context_composed/inputs.json")
 add_test(NAME research.native_abi_fs0_capture COMMAND fc_native_abi_fs0_capture_tests)
 set_tests_properties(research.runtime_math_context_composed_source PROPERTIES TIMEOUT 120)
endif()
# FC_RUNTIME_MATH_CONTEXT_COMPOSED_SOURCE_END
