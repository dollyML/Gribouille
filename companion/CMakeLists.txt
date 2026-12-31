cmake_minimum_required(VERSION 3.20)
project(gribouille LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE MinSizeRel)
endif()

add_library(core STATIC src/core/behavior.cpp src/core/manifest.cpp src/core/payload.cpp)
target_compile_options(core PRIVATE -Wall -Wextra)

if(WIN32)
  enable_language(RC)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(ICON ${CMAKE_CURRENT_BINARY_DIR}/gribouille.ico)
  add_custom_command(OUTPUT ${ICON}
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/res/make_icon.py ${ICON}
    DEPENDS res/make_icon.py)
  set_source_files_properties(res/gribouille.rc PROPERTIES OBJECT_DEPENDS "${ICON};${CMAKE_CURRENT_SOURCE_DIR}/res/gribouille.manifest")

  add_executable(gribouille WIN32
    src/win/main.cpp src/win/pet.cpp src/win/bubble.cpp src/win/sprites.cpp src/win/desktop.cpp src/win/settings.cpp
    src/win/shelf.cpp src/win/startup.cpp
    res/gribouille.rc ${ICON})
  target_include_directories(gribouille PRIVATE ${CMAKE_CURRENT_BINARY_DIR} res)
  target_compile_definitions(gribouille PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
  target_compile_options(gribouille PRIVATE -Wall -Wextra)
  target_link_libraries(gribouille PRIVATE core gdi32 ole32 windowscodecs shcore uuid runtimeobject)
  # Un seul fichier, sans DLL à installer, et identique d'une compilation à l'autre.
  target_link_options(gribouille PRIVATE -static -municode -s -Wl,--no-insert-timestamp)
else()
  enable_testing()
  add_executable(core_tests tests/core_tests.cpp)
  target_link_libraries(core_tests PRIVATE core)
  target_compile_options(core_tests PRIVATE -Wall -Wextra)
  add_test(NAME core COMMAND core_tests)
  # Utilisé par les tests du site pour vérifier que les deux côtés parlent le même format.
  add_executable(read_payload tests/read_payload.cpp)
  target_link_libraries(read_payload PRIVATE core)
endif()
