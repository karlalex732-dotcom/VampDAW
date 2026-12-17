cmake_minimum_required(VERSION 3.24)
set(CMAKE_OSX_DEPLOYMENT_TARGET 12.0 CACHE STRING "Minimum macOS version")
project(Pluto VERSION 0.6.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(PLUTO_BUILD_TESTS "Build regression tests" ON)
if(NOT APPLE)
    message(FATAL_ERROR "This CMake target builds native macOS. Use build.ps1 on Windows.")
endif()
enable_language(OBJCXX)
set(CMAKE_OBJCXX_STANDARD 17)
set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "Native Apple Silicon architecture")
set(WDL_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/wdl/WDL")
if(NOT EXISTS "${WDL_ROOT}/swell/swell.h")
    message(FATAL_ERROR "SWELL sources missing; run packaging/macos/fetch-dependencies.sh")
endif()
add_library(pluto_swell STATIC
    ${WDL_ROOT}/swell/swell.cpp ${WDL_ROOT}/swell/swell-ini.cpp
    ${WDL_ROOT}/swell/swell-dlg.mm ${WDL_ROOT}/swell/swell-gdi.mm
    ${WDL_ROOT}/swell/swell-kb.mm ${WDL_ROOT}/swell/swell-menu.mm
    ${WDL_ROOT}/swell/swell-misc.mm ${WDL_ROOT}/swell/swell-miscdlg.mm
    ${WDL_ROOT}/swell/swell-wnd.mm)
target_include_directories(pluto_swell PUBLIC ${WDL_ROOT})
target_compile_options(pluto_swell PRIVATE -Wno-deprecated-declarations)
target_link_libraries(pluto_swell PUBLIC "-framework Cocoa" "-framework Carbon" "-framework QuartzCore" "-framework OpenGL")
add_library(pluto_core STATIC
    src/assistant.cpp src/oracle_chain.cpp src/ara_host.cpp
    src/native_fx.cpp src/native_fx_specs.cpp src/native_fx_editor.cpp
    src/model.cpp src/warp.cpp src/editing.cpp src/export.cpp src/note_tools.cpp
    src/sample_edit.cpp src/midi_file.cpp src/engine.cpp src/link_sync.cpp src/capture.cpp src/aggregate.cpp
    src/plugin.cpp src/vst2_host.cpp
    src/macos/core_audio.mm src/macos/core_midi.mm src/macos/audio_file.mm
    src/macos/audio_unit.mm src/macos/plugin_module.mm src/macos/platform_mac.mm src/macos/graphics_mac.mm
    third_party/pluginterfaces/base/funknown.cpp third_party/pluginterfaces/base/ustring.cpp)
target_include_directories(pluto_core PRIVATE third_party/link/include third_party/link/asio)
target_include_directories(pluto_core PUBLIC src/macos/compat src third_party)
target_compile_definitions(pluto_core PUBLIC PLUTO_ENABLE_ARA=1 NOMINMAX)
target_compile_options(pluto_core PRIVATE -Wno-deprecated-declarations)
target_link_libraries(pluto_core PUBLIC pluto_swell "-framework CoreAudio" "-framework AudioToolbox" "-framework AudioUnit" "-framework CoreAudioKit" "-framework CoreMIDI" "-framework AVFoundation" "-framework CoreText" "-framework ImageIO" "-framework Security")
add_executable(Pluto MACOSX_BUNDLE src/main.cpp)
set_source_files_properties(src/main.cpp PROPERTIES LANGUAGE OBJCXX)
set_target_properties(Pluto PROPERTIES MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist.in" MACOSX_BUNDLE_BUNDLE_NAME Pluto MACOSX_BUNDLE_GUI_IDENTIFIER com.karsei.pluto)
add_custom_command(TARGET Pluto POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_DIR:Pluto>/Contents/Resources"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/pluto-realistic.png" "$<TARGET_BUNDLE_DIR:Pluto>/Contents/Resources/pluto-realistic.png"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/pluto-realistic.icns" "$<TARGET_BUNDLE_DIR:Pluto>/Contents/Resources/pluto-realistic.icns"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/pluto-milky-way.png" "$<TARGET_BUNDLE_DIR:Pluto>/Contents/Resources/pluto-milky-way.png"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/pluto-horizon.jpg" "$<TARGET_BUNDLE_DIR:Pluto>/Contents/Resources/pluto-horizon.jpg"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts" "$<TARGET_BUNDLE_DIR:Pluto>/Contents/Resources/fonts")
target_link_libraries(Pluto PRIVATE pluto_core)
target_compile_options(Pluto PRIVATE -O1 -ferror-limit=0 -Wno-deprecated-declarations)
if(PLUTO_BUILD_TESTS)
    enable_testing()
    add_executable(pluto_macos_tests tests/macos/portable_tests.cpp)
    target_link_libraries(pluto_macos_tests PRIVATE pluto_core)
    add_library(pluto_multitrack_fixture MODULE tests/macos/multitrack_fixture.cpp third_party/pluginterfaces/base/funknown.cpp)
    target_include_directories(pluto_multitrack_fixture PRIVATE src/macos/compat src tests third_party ${WDL_ROOT})
    target_link_libraries(pluto_multitrack_fixture PRIVATE pluto_swell)
    set_target_properties(pluto_multitrack_fixture PROPERTIES BUNDLE TRUE BUNDLE_EXTENSION vst3 PREFIX "" SUFFIX "" OUTPUT_NAME "PlutoMultitrackFixture")
    add_test(NAME macos_core COMMAND pluto_macos_tests "$<TARGET_BUNDLE_DIR:pluto_multitrack_fixture>")
endif()
install(TARGETS Pluto BUNDLE DESTINATION .)
