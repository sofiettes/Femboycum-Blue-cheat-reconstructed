# Experimental source-built LuaJIT lane. Include after the native component targets.
# This deliberately does not change the default DLL or claim historical ABI parity.
option(FC_ENABLE_LUAJIT_CANDIDATE "Build optional source-owned LuaJIT research components and host" OFF)

if(NOT FC_ENABLE_LUAJIT_CANDIDATE)
  return()
endif()

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "FC_ENABLE_LUAJIT_CANDIDATE requires an MSVC Win32 build")
endif()
if(NOT TARGET fc_core)
  message(FATAL_ERROR "Include LuaJitCandidate.cmake after defining fc_core")
endif()

get_filename_component(_fc_lj_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(_fc_lj_vendor "${_fc_lj_root}/third_party/luajit-candidate")
set(_fc_lj_manifest "${_fc_lj_vendor}/SOURCE_MANIFEST.json")
set(FC_LUAJIT_VENDOR_DIR "${_fc_lj_vendor}")
include("${CMAKE_CURRENT_LIST_DIR}/VerifyLuaJitCandidate.cmake")
set(_fc_lj_verify "${CMAKE_CURRENT_LIST_DIR}/VerifyLuaJitCandidate.cmake")
file(READ "${_fc_lj_manifest}" _fc_lj_json)
string(JSON _fc_lj_commit GET "${_fc_lj_json}" commit)
if(NOT _fc_lj_commit STREQUAL "1c279127050e86e99970100e9c42e0f09cd54ab7")
  message(FATAL_ERROR "Unexpected LuaJIT candidate source commit in manifest")
endif()
string(JSON _fc_lj_count LENGTH "${_fc_lj_json}" files)
math(EXPR _fc_lj_last "${_fc_lj_count} - 1")
set(_fc_lj_inputs "${_fc_lj_manifest}")
foreach(_fc_lj_i RANGE 0 ${_fc_lj_last})
  string(JSON _fc_lj_path GET "${_fc_lj_json}" files ${_fc_lj_i} path)
  string(JSON _fc_lj_hash GET "${_fc_lj_json}" files ${_fc_lj_i} sha256)
  if(_fc_lj_path MATCHES "(^/|^\\.\\.|/\\.\\./|\\\\)")
    message(FATAL_ERROR "Invalid vendored LuaJIT path: ${_fc_lj_path}")
  endif()
  set(_fc_lj_file "${_fc_lj_vendor}/${_fc_lj_path}")
  if(NOT EXISTS "${_fc_lj_file}")
    message(FATAL_ERROR "Missing vendored LuaJIT file: ${_fc_lj_path}")
  endif()
  file(SHA256 "${_fc_lj_file}" _fc_lj_actual)
  if(NOT _fc_lj_actual STREQUAL _fc_lj_hash)
    message(FATAL_ERROR "Vendored LuaJIT hash mismatch: ${_fc_lj_path}")
  endif()
  list(APPEND _fc_lj_inputs "${_fc_lj_file}")
endforeach()

# Visual Studio builds can initialize their environment on demand. Ninja and
# NMake builds reuse the x86 MSVC environment that configured this project.
# Capture it for the child build process only; no machine settings are changed.
set(_fc_lj_environment_setup "")
if(CMAKE_GENERATOR_INSTANCE)
  set(_fc_lj_vcvars "${CMAKE_GENERATOR_INSTANCE}/VC/Auxiliary/Build/vcvarsall.bat")
  if(NOT EXISTS "${_fc_lj_vcvars}")
    message(FATAL_ERROR "Cannot find MSVC x86 environment: ${_fc_lj_vcvars}")
  endif()
  set(_fc_lj_environment_setup "call \"${_fc_lj_vcvars}\" x86\r\nif errorlevel 1 exit /b 1\r\n")
else()
  if("$ENV{INCLUDE}" STREQUAL "" OR "$ENV{LIB}" STREQUAL "")
    message(FATAL_ERROR "LuaJIT candidate requires an initialized MSVC x86 process environment (INCLUDE and LIB) for ${CMAKE_GENERATOR}")
  endif()
  get_filename_component(_fc_lj_compiler_name "${CMAKE_CXX_COMPILER}" NAME)
  string(TOLOWER "${_fc_lj_compiler_name}" _fc_lj_compiler_name)
  if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR
     NOT _fc_lj_compiler_name MATCHES "^cl(\\.exe)?$")
    message(FATAL_ERROR "LuaJIT msvcbuild.bat requires the configured Microsoft cl.exe compiler")
  endif()
  find_program(_fc_lj_env_link NAMES link.exe REQUIRED)
  find_program(_fc_lj_env_lib NAMES lib.exe REQUIRED)
  find_program(_fc_lj_env_mt NAMES mt.exe REQUIRED)
  message(STATUS "LuaJIT candidate will reuse the configured MSVC x86 process environment")
endif()
get_filename_component(_fc_lj_compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
file(TO_NATIVE_PATH "${_fc_lj_compiler_dir}" _fc_lj_compiler_dir_native)
set(_fc_lj_build_path "${_fc_lj_compiler_dir_native};$ENV{PATH}")
set(_fc_lj_build_include "$ENV{INCLUDE}")
set(_fc_lj_build_lib "$ENV{LIB}")
set(_fc_lj_build_libpath "$ENV{LIBPATH}")

set(_fc_lj_copy "${CMAKE_CURRENT_BINARY_DIR}/luajit-candidate-copy")
set(_fc_lj_prepare "${CMAKE_CURRENT_LIST_DIR}/PrepareLuaJitCandidateCopy.cmake")
set(_fc_lj_dll "${_fc_lj_copy}/src/lua51.dll")
set(_fc_lj_lib "${_fc_lj_copy}/src/lua51.lib")
set(_fc_lj_exe "${_fc_lj_copy}/src/luajit.exe")
set(_fc_lj_build_script "${CMAKE_CURRENT_BINARY_DIR}/build-luajit-candidate.cmd")
file(GENERATE OUTPUT "${_fc_lj_build_script}" CONTENT
"@echo off\r\n${_fc_lj_environment_setup}cd /d \"${_fc_lj_copy}/src\"\r\nif errorlevel 1 exit /b 1\r\ncall msvcbuild.bat\r\nif not exist lua51.dll exit /b 1\r\nif not exist lua51.lib exit /b 1\r\nif not exist luajit.exe exit /b 1\r\n")

add_custom_command(
  OUTPUT "${_fc_lj_dll}" "${_fc_lj_lib}"
  BYPRODUCTS "${_fc_lj_exe}"
  COMMAND "${CMAKE_COMMAND}" "-DFC_LUAJIT_VENDOR_DIR=${_fc_lj_vendor}" -P "${_fc_lj_verify}"
  COMMAND "${CMAKE_COMMAND}" "-DFC_LUAJIT_VENDOR_DIR=${_fc_lj_vendor}"
          "-DFC_LUAJIT_BUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}"
          "-DFC_LUAJIT_COPY_DIR=${_fc_lj_copy}" -P "${_fc_lj_prepare}"
  COMMAND "${CMAKE_COMMAND}" -E env
          "PATH=${_fc_lj_build_path}" "INCLUDE=${_fc_lj_build_include}"
          "LIB=${_fc_lj_build_lib}" "LIBPATH=${_fc_lj_build_libpath}"
          cmd.exe /d /c "${_fc_lj_build_script}"
  DEPENDS ${_fc_lj_inputs} "${_fc_lj_build_script}" "${_fc_lj_verify}" "${_fc_lj_prepare}"
  VERBATIM
  COMMENT "Building pinned LuaJIT candidate from copied source (Win32/x86)"
)
add_custom_target(fc_luajit_candidate_build DEPENDS "${_fc_lj_dll}" "${_fc_lj_lib}")
add_library(fc_luajit_candidate_runtime SHARED IMPORTED GLOBAL)
set_target_properties(fc_luajit_candidate_runtime PROPERTIES
  IMPORTED_LOCATION "${_fc_lj_dll}"
  IMPORTED_IMPLIB "${_fc_lj_lib}"
  INTERFACE_INCLUDE_DIRECTORIES "${_fc_lj_vendor}/src"
)
add_dependencies(fc_luajit_candidate_runtime fc_luajit_candidate_build)

# These bindings and their source-built runtime can be tested without Core.
# The complete host/DLL retains its existing Core dependency and remains blocked
# when the deliberately withheld exponent table is absent.
add_library(fc_lua_components STATIC "${_fc_lj_root}/src/lua_events.cpp"
  "${_fc_lj_root}/src/lua_bit_writer_candidate.cpp")
target_include_directories(fc_lua_components PUBLIC "${_fc_lj_root}/include")
target_link_libraries(fc_lua_components PUBLIC fc_bit_writer fc_voice_message
  fc_voice_call fc_luajit_candidate_runtime)
add_dependencies(fc_lua_components fc_luajit_candidate_build)
target_compile_options(fc_lua_components PRIVATE /W4 /permissive- /EHsc /Zi /fp:strict /arch:SSE2)

# Explicit application opt-in: the factory adds no discovery or native bindings.
if(WIN32 AND MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND TARGET fc_voice_transport_x86)
  add_library(fc_lua_native_voice_x86 INTERFACE)
  target_include_directories(fc_lua_native_voice_x86 INTERFACE "${_fc_lj_root}/include")
  target_compile_features(fc_lua_native_voice_x86 INTERFACE cxx_std_20)
  target_link_libraries(fc_lua_native_voice_x86 INTERFACE fc_lua_components fc_voice_transport_x86)
endif()

add_library(fc_lua_host STATIC "${_fc_lj_root}/src/lua_host.cpp")
target_include_directories(fc_lua_host PUBLIC "${_fc_lj_root}/include")
target_link_libraries(fc_lua_host PUBLIC fc_core fc_lua_components)
add_dependencies(fc_lua_host fc_luajit_candidate_build)
target_compile_options(fc_lua_host PRIVATE /W4 /permissive- /EHsc /Zi /fp:strict /arch:SSE2)

# The new factory is opt-in. The default DLL has no LuaJIT import dependency.
target_link_libraries(fc_experimental PRIVATE fc_lua_host)
target_compile_definitions(fc_experimental PRIVATE FC_ENABLE_LUAJIT_CANDIDATE=1)
add_dependencies(fc_experimental fc_luajit_candidate_build)
add_custom_command(TARGET fc_experimental POST_BUILD
  COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_fc_lj_dll}" "$<TARGET_FILE_DIR:fc_experimental>"
  VERBATIM)

if(BUILD_TESTING)
  if(TARGET fc_lua_native_voice_x86)
    add_executable(fc_lua_native_voice_x86_tests "${_fc_lj_root}/tests/lua_native_voice_x86_tests.cpp")
    target_link_libraries(fc_lua_native_voice_x86_tests PRIVATE fc_lua_native_voice_x86)
    target_compile_options(fc_lua_native_voice_x86_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
    add_dependencies(fc_lua_native_voice_x86_tests fc_luajit_candidate_build)
    add_custom_command(TARGET fc_lua_native_voice_x86_tests POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_fc_lj_dll}" "$<TARGET_FILE_DIR:fc_lua_native_voice_x86_tests>"
      VERBATIM)
    add_test(NAME experimental.lua_native_voice_x86 COMMAND fc_lua_native_voice_x86_tests)
  endif()

  # This authored Lua integration fixture exercises the components without Core.
  add_executable(fc_lua_voice_call_tests "${_fc_lj_root}/tests/lua_voice_call_tests.cpp")
  target_link_libraries(fc_lua_voice_call_tests PRIVATE fc_lua_components)
  target_compile_options(fc_lua_voice_call_tests PRIVATE /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2)
  add_dependencies(fc_lua_voice_call_tests fc_luajit_candidate_build)
  add_custom_command(TARGET fc_lua_voice_call_tests POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_fc_lj_dll}" "$<TARGET_FILE_DIR:fc_lua_voice_call_tests>"
    VERBATIM)
  add_test(NAME experimental.lua_voice_call COMMAND fc_lua_voice_call_tests)

  add_executable(fc_lua_host_tests "${_fc_lj_root}/tests/lua_host_tests.cpp")
  target_link_libraries(fc_lua_host_tests PRIVATE fc_lua_host)
  add_dependencies(fc_lua_host_tests fc_luajit_candidate_build)
  add_custom_command(TARGET fc_lua_host_tests POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_fc_lj_dll}" "$<TARGET_FILE_DIR:fc_lua_host_tests>"
    VERBATIM)
  add_test(NAME experimental.lua_host COMMAND fc_lua_host_tests)
  add_executable(fc_lua_events_tests "${_fc_lj_root}/tests/lua_events_tests.cpp")
  target_link_libraries(fc_lua_events_tests PRIVATE fc_lua_host)
  add_dependencies(fc_lua_events_tests fc_luajit_candidate_build)
  add_custom_command(TARGET fc_lua_events_tests POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_fc_lj_dll}" "$<TARGET_FILE_DIR:fc_lua_events_tests>"
  )
  add_test(NAME experimental.lua_events COMMAND fc_lua_events_tests)
  add_executable(fc_lua_bit_writer_candidate_tests "${_fc_lj_root}/tests/lua_bit_writer_candidate_tests.cpp")
  target_link_libraries(fc_lua_bit_writer_candidate_tests PRIVATE fc_lua_host)
  add_dependencies(fc_lua_bit_writer_candidate_tests fc_luajit_candidate_build)
  add_custom_command(TARGET fc_lua_bit_writer_candidate_tests POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_fc_lj_dll}" "$<TARGET_FILE_DIR:fc_lua_bit_writer_candidate_tests>"
    VERBATIM)
  add_test(NAME experimental.lua_bit_writer COMMAND fc_lua_bit_writer_candidate_tests)
endif()
