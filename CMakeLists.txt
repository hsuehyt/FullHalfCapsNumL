cmake_minimum_required(VERSION 3.16)
project(FullHalfCapsNumL LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(FullHalfCapsNumL WIN32 src/main.cpp res/app.rc)
target_compile_definitions(FullHalfCapsNumL PRIVATE UNICODE _UNICODE)
target_link_libraries(FullHalfCapsNumL PRIVATE user32 gdi32 shell32 advapi32 imm32)

if(MSVC)
  target_compile_options(FullHalfCapsNumL PRIVATE /utf-8 /W4)
  # Static CRT: no Visual C++ Redistributable needed.
  set_property(TARGET FullHalfCapsNumL PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  # The manifest comes from app.rc.
  target_link_options(FullHalfCapsNumL PRIVATE /MANIFEST:NO)
else()
  target_compile_options(FullHalfCapsNumL PRIVATE -Wall -Wextra)
  target_link_options(FullHalfCapsNumL PRIVATE -municode -static -s)
endif()
