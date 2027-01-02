cmake_minimum_required(VERSION 3.20)
project(gribouille LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE MinSizeRel)
endif()

add_library(core STATIC src/core/chores.cpp src/core/days.cpp src/core/files.cpp src/core/gift.cpp src/core/manifest.cpp src/core/outfit.cpp src/core/payload.cpp src/core/senses.cpp src/core/tiles.cpp src/core/weather.cpp)
target_compile_options(core PRIVATE -Wall -Wextra)

# Le dessin et le cerveau, partagés avec le site (voir engine/build_wasm.sh).
set(ENGINE ${CMAKE_CURRENT_SOURCE_DIR}/../engine)
add_library(engine STATIC ${ENGINE}/raster.cpp ${ENGINE}/pen.cpp ${ENGINE}/look.cpp ${ENGINE}/pose.cpp ${ENGINE}/figure.cpp
  ${ENGINE}/head.cpp ${ENGINE}/clothes.cpp ${ENGINE}/props.cpp ${ENGINE}/habits.cpp ${ENGINE}/duo.cpp ${ENGINE}/words.cpp ${ENGINE}/music.cpp ${ENGINE}/beat.cpp ${ENGINE}/critter.cpp ${ENGINE}/critter_draw.cpp ${ENGINE}/critter_wear.cpp ${ENGINE}/missions.cpp ${ENGINE}/together.cpp ${ENGINE}/parcel.cpp ${ENGINE}/brain.cpp)
target_compile_options(engine PRIVATE -Wall -Wextra)
# Il redessine le compagnon des dizaines de fois par seconde : la vitesse compte plus que la taille.
set_source_files_properties(${ENGINE}/raster.cpp TARGET_DIRECTORY engine PROPERTIES COMPILE_OPTIONS -O3)

if(WIN32)
  enable_language(RC)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(ICON ${CMAKE_CURRENT_BINARY_DIR}/gribouille.ico)
  add_custom_command(OUTPUT ${ICON}
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/res/make_icon.py ${ICON}
    DEPENDS res/make_icon.py)
  set_source_files_properties(res/gribouille.rc PROPERTIES OBJECT_DEPENDS "${ICON};${CMAKE_CURRENT_SOURCE_DIR}/res/gribouille.manifest;${CMAKE_CURRENT_SOURCE_DIR}/res/fonts/shantell-regular.ttf;${CMAKE_CURRENT_SOURCE_DIR}/res/fonts/shantell-bold.ttf")

  # WebView2 montre l'atelier : on ne prend que son en-tête, et son chargeur, livré à côté du programme dans le paquet du Store.
  include(FetchContent)
  FetchContent_Declare(webview2 URL https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.4443.33/microsoft.web.webview2.1.0.4443.33.nupkg
    URL_HASH SHA256=a570cb0767db31c525040c4f889aa32cedbd71ff92d5fc2e0e98b85f9530d44b DOWNLOAD_NAME webview2.zip)
  FetchContent_MakeAvailable(webview2)
  configure_file(${webview2_SOURCE_DIR}/runtimes/win-x64/native/WebView2Loader.dll ${CMAKE_CURRENT_BINARY_DIR}/WebView2Loader.dll COPYONLY)
  configure_file(${webview2_SOURCE_DIR}/LICENSE.txt ${CMAKE_CURRENT_BINARY_DIR}/WebView2-LICENSE.txt COPYONLY)
  # Il demande « EventToken.h » : sous Linux, la majuscule compte.
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/shim/EventToken.h "#include <eventtoken.h>\n")

  add_executable(gribouille WIN32
    src/win/main.cpp src/win/atelier.cpp src/win/pet.cpp src/win/pages.cpp src/win/pages_files.cpp src/win/pages_tools.cpp src/win/parcel.cpp src/win/bubble.cpp src/win/menu.cpp src/win/paper.cpp src/win/photo.cpp src/win/picture.cpp src/win/pocket.cpp src/win/desktop.cpp src/win/disk.cpp src/win/helper.cpp
    src/win/settings.cpp src/win/senses.cpp src/win/chores.cpp src/win/ears.cpp src/win/shelf.cpp src/win/speaker.cpp src/win/startup.cpp src/win/tidy.cpp src/win/tools.cpp src/win/weather.cpp
    res/gribouille.rc ${ICON})
  target_include_directories(gribouille PRIVATE ${CMAKE_CURRENT_BINARY_DIR} res)
  target_include_directories(gribouille SYSTEM PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/shim ${webview2_SOURCE_DIR}/build/native/include)
  target_compile_definitions(gribouille PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
  target_compile_options(gribouille PRIVATE -Wall -Wextra)
  target_link_libraries(gribouille PRIVATE core engine gdi32 ole32 windowscodecs shcore uuid runtimeobject winhttp dwmapi winmm crypt32 powrprof version bcrypt setupapi)
  # Un seul fichier, sans DLL à installer, et identique d'une compilation à l'autre.
  target_link_options(gribouille PRIVATE -static -municode -s -Wl,--no-insert-timestamp)

  # Pour les essais seulement : une fenêtre d'où sort un fichier, et qui note ceux qu'on lui donne.
  add_executable(panier EXCLUDE_FROM_ALL WIN32 tests/panier.cpp src/win/pocket.cpp src/win/disk.cpp)
  target_compile_definitions(panier PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
  target_compile_options(panier PRIVATE -Wall -Wextra)
  target_link_libraries(panier PRIVATE core ole32 uuid bcrypt)
  target_link_options(panier PRIVATE -static -municode -s)
else()
  enable_testing()
  add_executable(core_tests tests/core_tests.cpp)
  target_link_libraries(core_tests PRIVATE core)
  target_compile_options(core_tests PRIVATE -Wall -Wextra)
  add_test(NAME core COMMAND core_tests)
  add_executable(engine_tests ${ENGINE}/tests/engine_tests.cpp)
  target_link_libraries(engine_tests PRIVATE engine)
  add_test(NAME engine COMMAND engine_tests)
  # Utilisé par les tests du site pour vérifier que les deux côtés parlent le même format.
  add_executable(read_payload tests/read_payload.cpp)
  target_link_libraries(read_payload PRIVATE core)
endif()
