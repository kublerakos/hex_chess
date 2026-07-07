# Built with version 3.22, possibly works with lower versions but I can not guarantee it
cmake_minimum_required(VERSION 3.22)

set(CMAKE_C_COMPILER /usr/bin/gcc)
set(CMAKE_CXX_COMPILER /usr/bin/g++)

enable_testing()
project(Hex_Chess LANGUAGES CXX)

set(CMAKE_INSTALL_PREFIX ${CMAKE_SOURCE_DIR}/Release)

# set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

set(MY_COMPILE_OPTIONS -Wall -Wextra -Wpedantic -Wno-unknown-pragmas -Werror --static)

add_subdirectory(sfml-src)
add_subdirectory(bin)
add_subdirectory(include)
add_subdirectory(tests)
add_subdirectory(src)

target_compile_features(Hex_Chess PRIVATE cxx_std_17)

# Create directory for save files
make_directory(${CMAKE_BINARY_DIR}/saves)

# Copy files from ./assets folder to the built bin's folder
make_directory(${CMAKE_BINARY_DIR}/assets)
file(GLOB_RECURSE ASSETS "${CMAKE_SOURCE_DIR}/assets/*")
foreach(ASSET ${ASSETS})
    file(COPY ${ASSET} DESTINATION ${CMAKE_BINARY_DIR}/assets)
endforeach()

install(TARGETS Hex_Chess CONFIGURATIONS Release)
install(FILES ${ASSETS} DESTINATION assets)
install(FILES license.md DESTINATION share/doc/)
install(DIRECTORY DESTINATION saves)

include(InstallRequiredSystemLibraries)
set(CPACK_PACKAGE_VERSION_MAJOR "${Tutorial_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${Tutorial_VERSION_MINOR}")
set(CPACK_SOURCE_GENERATOR "TGZ")
include(CPack)