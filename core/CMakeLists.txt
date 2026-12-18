add_library(eleutheria_core STATIC
  src/token_io.cpp
  src/catalog.cpp
  src/area_io.cpp
  src/area_tools.cpp
  src/source_blocks.cpp
  src/wld_format.cpp
  src/world.cpp
  src/workspace.cpp
  src/workspace_index.cpp
  src/mob_damage_estimate.cpp
  src/mud_colors.cpp
  src/mud_text.cpp
  src/text_lines.cpp
  src/english_lexicon.cpp
  src/special_proc_catalog.cpp
)

target_include_directories(eleutheria_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(eleutheria_core PUBLIC cxx_std_17)

if(MSVC)
  target_compile_options(eleutheria_core PRIVATE /W4)
else()
  target_compile_options(eleutheria_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
