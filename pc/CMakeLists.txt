cmake_minimum_required(VERSION 3.16)
project(emb_2d_pc LANGUAGES C)

file(GLOB_RECURSE EMB_2D_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.c")
list(FILTER EMB_2D_SOURCES EXCLUDE REGEX "/platform/emb_2d_monitor\\.c$")

add_executable(emb_2d_pc main.c emb_2d_monitor.c ${EMB_2D_SOURCES})
target_include_directories(emb_2d_pc PRIVATE . ../src ../examples/live-preview)
set_target_properties(emb_2d_pc PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)

# The sources test their EMB_2D_* switches at the very top of the file, before
# including anything, so the configuration header has to be in force from the
# first line of every translation unit. Passing it as a definition instead
# would only cover the switches listed here and miss the rest.
set(EMB_2D_CONF_HEADER "${CMAKE_CURRENT_SOURCE_DIR}/emb_2d_conf.h")
if(MSVC)
    target_compile_options(emb_2d_pc PRIVATE "/FI${EMB_2D_CONF_HEADER}")
else()
    target_compile_options(emb_2d_pc PRIVATE "-include" "${EMB_2D_CONF_HEADER}")
endif()
