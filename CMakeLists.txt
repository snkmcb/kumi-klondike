cmake_minimum_required(VERSION 3.25)
project(kumi_klondike LANGUAGES CXX)

include(CTest)
include(cmake/Formatting.cmake)
option(KLONDIKE_APP "Build the Win32 Vulkan game" ${WIN32})

add_library(klondike_rules INTERFACE)
target_compile_features(klondike_rules INTERFACE cxx_std_20)
target_include_directories(klondike_rules INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")

if(KLONDIKE_APP)
  include(cmake/Kumihimo.cmake)

  add_library(klondike_table STATIC
    src/presentation/board.cpp
    src/presentation/table.cpp
    src/ui/hud.cpp
  )
  target_link_libraries(klondike_table PUBLIC klondike_rules kumihimo::core)
  foreach(view IN ITEMS hud.kumihimo hud.style.kumihimo)
    configure_file("ui/${view}" "ui/${view}" COPYONLY)
  endforeach()
  target_compile_definitions(klondike_table PRIVATE KLONDIKE_UI_DIR="${CMAKE_CURRENT_BINARY_DIR}/ui")

  add_executable(klondike
    src/platform/windows/main.cpp
    src/platform/windows/card_atlas.cpp
    src/platform/windows/screenshots.cpp
  )
  target_link_libraries(klondike PRIVATE klondike_table kumihimo::vulkan user32 gdi32 imm32 gdiplus xinput)
  target_include_directories(klondike PRIVATE "${kumihimo_SOURCE_DIR}/examples/vulkan-menu")
  target_include_directories(klondike PRIVATE "${kumihimo_SOURCE_DIR}/examples/settings-starter")
  target_compile_definitions(klondike PRIVATE SHADER_DIR="${kumihimo_BINARY_DIR}/backends/vulkan/shaders")

  set(game_shaders "${CMAKE_CURRENT_BINARY_DIR}/shaders")
  target_compile_definitions(klondike PRIVATE GAME_SHADER_DIR="${game_shaders}")
  foreach(stage IN ITEMS vertex fragment)
    set(output "${game_shaders}/felt.${stage}.spv")
    add_custom_command(OUTPUT "${output}"
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${game_shaders}"
      COMMAND "${KUMIHIMO_SLANGC}" "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/windows/felt.slang"
        -target spirv -profile spirv_1_3 -entry ${stage}Main -stage ${stage}
        -fvk-use-entrypoint-name -o "${output}"
      DEPENDS src/platform/windows/felt.slang VERBATIM)
    target_sources(klondike PRIVATE "${output}")
  endforeach()

  set(comparison "${CMAKE_CURRENT_BINARY_DIR}/composition")
  add_custom_target(compare-renderers
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${comparison}/shared" "${comparison}/independent"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${comparison}/shared" "$<TARGET_FILE:klondike>" --smoke
    COMMAND "${CMAKE_COMMAND}" -E chdir "${comparison}/independent" "$<TARGET_FILE:klondike>" --smoke-independent
    COMMAND "${CMAKE_COMMAND}" -E compare_files
      "${comparison}/shared/klondike-1.ppm" "${comparison}/independent/klondike-1.ppm"
    COMMAND "${CMAKE_COMMAND}" -E compare_files
      "${comparison}/shared/klondike-2.ppm" "${comparison}/independent/klondike-2.ppm"
    DEPENDS klondike VERBATIM)

  # Publish only after both captures and Vulkan validation succeed.
  set(capture_dir "${CMAKE_CURRENT_BINARY_DIR}/screenshots")
  set(docs_dir "${CMAKE_CURRENT_SOURCE_DIR}/docs/screenshots")
  add_custom_target(screenshots
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${capture_dir}"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${capture_dir}" "$<TARGET_FILE:klondike>" --screenshots
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${docs_dir}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
      "${capture_dir}/gameplay.png" "${capture_dir}/paused.png" "${docs_dir}"
    DEPENDS klondike
    VERBATIM)
endif()

if(BUILD_TESTING)
  add_executable(rules_tests tests/rules.cpp)
  target_link_libraries(rules_tests PRIVATE klondike_rules)
  add_test(NAME rules COMMAND rules_tests)

  if(KLONDIKE_APP)
    add_executable(interaction_tests tests/interaction.cpp)
    target_link_libraries(interaction_tests PRIVATE klondike_table)
    target_include_directories(interaction_tests PRIVATE "${kumihimo_SOURCE_DIR}/examples/vulkan-menu")
    add_test(NAME interaction COMMAND interaction_tests)

    if(TARGET kumihimo::fonts)
      add_executable(typography_tests tests/typography.cpp)
      target_link_libraries(typography_tests PRIVATE klondike_table kumihimo::fonts)
      add_test(NAME typography COMMAND typography_tests
        "${kumihimo_SOURCE_DIR}/tests/fixtures/fonts")
    endif()
  endif()
endif()
