cmake_minimum_required(VERSION 3.16)
project(MonoSLAMSceneLib VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc imgcodecs videoio highgui calib3d)
include(CTest)

# Compile the historical numerical/image libraries, without GLOW or FireWire.
function(automake_sources result root)
  set(sources)
  foreach(manifest IN LISTS ARGN)
    file(READ "${root}/${manifest}" content)
    string(REGEX REPLACE "#[^\n]*" "" content "${content}")
    string(REGEX MATCHALL "[A-Za-z0-9_/.-]+\\.(cpp|c)" files "${content}")
    foreach(source IN LISTS files)
      if(NOT EXISTS "${root}/${source}")
        message(FATAL_ERROR "Missing historical source: ${root}/${source}")
      endif()
      list(APPEND sources "${root}/${source}")
    endforeach()
  endforeach()
  list(REMOVE_DUPLICATES sources)
  set(${result} ${sources} PARENT_SCOPE)
endfunction()

set(VW "${CMAKE_CURRENT_SOURCE_DIR}/VW34")
automake_sources(vnl_sources "${VW}/VNL" Makefile.am Templates/Makefile.am
  NetLib/Makefile.am Algo/Makefile.am Algo/Templates/Makefile.am)
add_library(original_vnl STATIC ${vnl_sources})
target_include_directories(original_vnl PUBLIC "${VW}")

automake_sources(vw_sources "${VW}/VW" IOBasics/Makefile.am MathBits/Makefile.am
  GeomObjects/Makefile.am Image/Makefile.am Utils/Makefile.am)
add_library(original_vw STATIC ${vw_sources})
target_link_libraries(original_vw PUBLIC original_vnl)

automake_sources(scene_sources "${CMAKE_CURRENT_SOURCE_DIR}/SceneLib/Scene" Makefile.am)
automake_sources(improc_sources "${CMAKE_CURRENT_SOURCE_DIR}/SceneLib/SceneImproc" Makefile.am)
automake_sources(mono_sources "${CMAKE_CURRENT_SOURCE_DIR}/SceneLib/MonoSLAM" Makefile.am)
list(FILTER mono_sources EXCLUDE REGEX "/threeddraw\\.cpp$")
add_library(original_scenelib STATIC ${scene_sources} ${improc_sources} ${mono_sources})
target_include_directories(original_scenelib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/SceneLib")
target_link_libraries(original_scenelib PUBLIC original_vw)

add_executable(monoslam-original runner/main.cpp)
target_link_libraries(monoslam-original PRIVATE original_scenelib ${OpenCV_LIBS})
target_include_directories(monoslam-original PRIVATE ${OpenCV_INCLUDE_DIRS})
set_target_properties(monoslam-original PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

if(BUILD_TESTING)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_executable(original_motion_test tests/motion_test.cpp)
  target_link_libraries(original_motion_test PRIVATE original_scenelib)
  add_test(NAME original_zero_rotation COMMAND original_motion_test)
  add_executable(original_test_data tests/generate_data.cpp)
  target_link_libraries(original_test_data PRIVATE ${OpenCV_LIBS})
  target_include_directories(original_test_data PRIVATE ${OpenCV_INCLUDE_DIRS})
  set_target_properties(original_test_data PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
  add_test(NAME original_runner COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_runner.py"
    $<TARGET_FILE:monoslam-original> $<TARGET_FILE:original_test_data>)
  set(SCENELIB_TEST_SEQUENCE "" CACHE PATH "Optional official TestSeqMonoSLAM directory")
  if(SCENELIB_TEST_SEQUENCE)
    add_test(NAME original_map_growth COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_runner.py"
      $<TARGET_FILE:monoslam-original> $<TARGET_FILE:original_test_data>
      "${CMAKE_CURRENT_SOURCE_DIR}/MonoSLAMGlow/monoslam_state.ini"
      "${SCENELIB_TEST_SEQUENCE}")
  endif()
endif()
