cmake_minimum_required(VERSION 3.24)
project(mxb-sdk VERSION 1.0.0 LANGUAGES C CXX ASM_MASM)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "MX Bikes is a 64-bit Windows game: build for x64 Windows.")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # no redistributable needed
add_link_options($<$<CXX_COMPILER_ID:MSVC>:/PDBALTPATH:%_PDB%>) # or every DLL says in which folder, and so under which name, it was built
add_compile_options($<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/utf-8> $<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/EHsc>)

include(FetchContent)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG 1ddd7ee13d12cf2663ca175141e38398fab39711) # v1.93.1
FetchContent_MakeAvailable(imgui)
# MinHook (BSD licence) puts jumps into the game's functions and takes them out again.
FetchContent_Declare(minhook GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git GIT_TAG v1.3.4)
FetchContent_MakeAvailable(minhook)
target_sources(minhook PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/loader/src/threads.cpp) # it stops the threads this lists while it changes code
set_source_files_properties(${minhook_SOURCE_DIR}/src/hook.c TARGET_DIRECTORY minhook PROPERTIES
  COMPILE_DEFINITIONS "CreateToolhelp32Snapshot=mxb_threads_open;Thread32First=mxb_threads_first;Thread32Next=mxb_threads_next")
add_library(imgui STATIC ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl2.cpp)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)

# What mods link against: headers only.
add_library(mxb-headers INTERFACE)
target_include_directories(mxb-headers INTERFACE include)

# The loader: one file in MX Bikes\plugins.
add_library(mxbsdk SHARED loader/src/code.cpp loader/src/code_entry.asm loader/src/cost.cpp loader/src/engine.cpp loader/src/exports.cpp loader/src/files.cpp loader/src/game.cpp loader/src/gl.cpp
  loader/src/log.cpp loader/src/looks.cpp loader/src/memory.cpp loader/src/menus.cpp loader/src/mods.cpp loader/src/paths.cpp loader/src/render.cpp loader/src/session.cpp loader/src/state.cpp loader/src/ui.cpp loader/src/writes.cpp)
target_include_directories(mxbsdk PRIVATE map ${minhook_SOURCE_DIR}/src) # the lists of functions and messages; MinHook's reader of instructions
target_compile_definitions(mxbsdk PRIVATE MXBSDK_VERSION="${PROJECT_VERSION}" NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
target_compile_options(mxbsdk PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
target_link_libraries(mxbsdk PRIVATE mxb-headers imgui minhook opengl32 gdi32 user32)
set_target_properties(mxbsdk PROPERTIES SUFFIX .dlo RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins)

function(mxb_add_mod name)
  add_library(${name} SHARED ${ARGN})
  target_link_libraries(${name} PRIVATE mxb-headers)
  target_compile_definitions(${name} PRIVATE NOMINMAX)
  target_compile_options(${name} PRIVATE /W4)
  set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins/examples)
endfunction()
foreach(example speedometer chams bike_tuner)
  mxb_add_mod(${example} examples/${example}.cpp)
  target_include_directories(${example} PRIVATE examples/shared)
  target_link_libraries(${example} PRIVATE imgui)
endforeach()

# Folders of your own, if they are there.
enable_testing()
foreach(own mods tests)
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${own}/CMakeLists.txt)
    add_subdirectory(${own})
  endif()
endforeach()
