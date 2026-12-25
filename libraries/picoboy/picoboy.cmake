add_library(picoboy INTERFACE)

target_sources(picoboy INTERFACE
  ${CMAKE_CURRENT_LIST_DIR}/picoboy.cpp
)

target_include_directories(picoboy INTERFACE ${CMAKE_CURRENT_LIST_DIR})

# Pull in pico libraries that we need
target_link_libraries(picoboy INTERFACE pico_stdlib pico_graphics glm::glm)