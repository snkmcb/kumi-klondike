find_program(CLANG_FORMAT NAMES clang-format)
if(CLANG_FORMAT)
  file(GLOB_RECURSE format_sources CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp" "${PROJECT_SOURCE_DIR}/src/*.hpp"
    "${PROJECT_SOURCE_DIR}/tests/*.cpp" "${PROJECT_SOURCE_DIR}/tests/*.hpp"
  )
  add_custom_target(format
    COMMAND "${CLANG_FORMAT}" -i ${format_sources}
    VERBATIM)
  add_custom_target(format-check
    COMMAND "${CLANG_FORMAT}" --dry-run --Werror ${format_sources}
    VERBATIM)
endif()
