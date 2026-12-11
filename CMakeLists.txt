# © 2026 AO Kaspersky Lab

cmake_minimum_required (VERSION 3.29)

project (echo)

# Initialize the CMake library for the KasperskyOS SDK.
include (platform)
initialize_platform ()

# Set the linker and compiler flags.
project_header_default ("STANDARD_GNU_17:YES" "EXTRA_STRICT_WARNINGS:YES")

# Include the CMake library named nk for working with the NK compiler (nk-gen-c).
include (platform/nk)

# Platform definitions.
include (platform/options)

# Add a package for working with KPA packages.
include (platform/kpa)

# Add a package with base KasperskyOS system programs.
find_package (minimal_kos REQUIRED)

# Add a package for working with the virtual file system.
find_package (vfs REQUIRED)

# Add a package with the VFS program implementations.
find_package (precompiled_vfs REQUIRED)

set (RESOURCES ${CMAKE_SOURCE_DIR}/resources)
set (NK_RESOURCES ${RESOURCES}/xdl)
nk_include_directories (${NK_RESOURCES})

# Add the server and the client directories containing the program source code to the project build.
add_subdirectory (server)
add_subdirectory (client)

# Add the einit directory containing the KasperskyOS image to the project build.
add_subdirectory (einit)
