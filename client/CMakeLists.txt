# © 2026 AO Kaspersky Lab

set (PROGRAM_NAME  Client)
set (PACKAGE       ${PROGRAM_NAME}.kpa)

# Generate the *.edl.h file using the NK compiler for the Client program.
nk_build_edl_files (${PROGRAM_NAME}_edl_files
                    NK_MODULE "echo"
                    EDL       "${NK_RESOURCES}/echo/Client.edl")

add_executable (${PROGRAM_NAME} "src/client.c")
platform_target_force_static (${PROGRAM_NAME})
add_dependencies (${PROGRAM_NAME} ${PROGRAM_NAME}_edl_files Server_edl_files)

# Generate the KPA package for the Client program.
add_kpa_package (${PACKAGE} ID ${PROGRAM_NAME} MANIFEST_V "2")
add_kpa_component (${PACKAGE} RESOURCE ${PROGRAM_NAME} TYPE "bin")
add_kpa_component (${PACKAGE}
                   RUN_CONFIGURATION "default"
                   TYPE              "application"
                   NAME              "${PROGRAM_NAME}"
                   EIID              "echo.${PROGRAM_NAME}"
                   PATH              "bin/${PROGRAM_NAME}"
                   NO_AUTO_VFS_CONNECTION)

