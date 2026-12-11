# © 2026 AO Kaspersky Lab

set (PROGRAM_NAME  Server)
set (PACKAGE       ${PROGRAM_NAME}.kpa)

# Generate the *.idl.h file using the NK compiler for the Pingable interface.
nk_build_idl_files (${PROGRAM_NAME}_idl_files
                    NK_MODULE "echo"
                    IDL       "${NK_RESOURCES}/echo/Pingable.idl")

# Generate the *.cdl.h file using the NK compiler for the Responder component.
nk_build_cdl_files (${PROGRAM_NAME}_cdl_files
                    NK_MODULE  "echo"
                    IDL_TARGET ${PROGRAM_NAME}_idl_files
                    CDL        "${NK_RESOURCES}/echo/Responder.cdl")

# Generate the *.edl.h file using the NK compiler for the Server program.
nk_build_edl_files (${PROGRAM_NAME}_edl_files
                    NK_MODULE  "echo"
                    CDL_TARGET ${PROGRAM_NAME}_cdl_files
                    EDL        "${NK_RESOURCES}/echo/Server.edl")

add_executable (${PROGRAM_NAME} "src/server.c")
platform_target_force_static (${PROGRAM_NAME})
add_dependencies (${PROGRAM_NAME} ${PROGRAM_NAME}_edl_files)

# Generate the KPA package for the Server program.
add_kpa_package (${PACKAGE} ID ${PROGRAM_NAME} MANIFEST_V "2")
add_kpa_component (${PACKAGE} RESOURCE ${PROGRAM_NAME} TYPE "bin")
add_kpa_component (${PACKAGE}
                   RUN_CONFIGURATION "default"
                   TYPE              "application"
                   NAME              "${PROGRAM_NAME}"
                   EIID              "echo.${PROGRAM_NAME}"
                   PATH              "bin/${PROGRAM_NAME}"
                   NO_AUTO_VFS_CONNECTION)
