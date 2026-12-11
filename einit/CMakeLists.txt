# © 2026 AO Kaspersky Lab

# Tools for working with KasperskyOS images.
include (${KL_SDK_ROOT_PATH}/share/vendor_rom/build_vendor_rom.cmake)

build_vendor_romfs (vendor_romfs
                    SECURITY_PSL_FILE src/security.psl
                    EDL_TARGETS       Client_edl_files
                                      Server_edl_files)

find_program (TAR_COMMAND tar REQUIRED)
set (ROOTFS_DIR ${CMAKE_CURRENT_BINARY_DIR}/rootfs_img)
add_custom_target (rootfs_part_src
                   COMMAND ${CMAKE_COMMAND} -E make_directory ${ROOTFS_DIR}
                   COMMAND ${TAR_COMMAND}   --extract --keep-directory-symlink
                                            --file      ${MINIMAL_KOS_ROOTFS_ARCHIVE}
                                            --directory ${ROOTFS_DIR}
                   COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/src/initial_install.json
                                                    ${ROOTFS_DIR}${MINIMAL_KOS_INITIAL_SETTINGS_DIR}/
                   COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/src/system_services.json
                                                    ${ROOTFS_DIR}${MINIMAL_KOS_INITIAL_SETTINGS_DIR}/
                   COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_PROPERTY:Client.kpa,KPA_OUTPUT_DIR>/Client.kpa
                                                    ${ROOTFS_DIR}${MINIMAL_KOS_INITIAL_PACKAGES_DIR}
                   COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_PROPERTY:Server.kpa,KPA_OUTPUT_DIR>/Server.kpa
                                                    ${ROOTFS_DIR}${MINIMAL_KOS_INITIAL_PACKAGES_DIR}
                   DEPENDS Client.kpa Server.kpa)

if (NOT CMAKE_SYSTEM_BOARD STREQUAL "QEMU_ALT")
    set (BOOT_DIR     ${CMAKE_CURRENT_BINARY_DIR}/boot_img)
    set (KOS_IMAGE    ${CMAKE_CURRENT_BINARY_DIR}/kos-image)
    set (VENDOR_IMAGE vendor.romfs)

    add_custom_target (boot_part_src
                       COMMAND ${CMAKE_COMMAND} -E make_directory ${BOOT_DIR}
                       COMMAND ${CMAKE_COMMAND} -E copy ${MINIMAL_KOS_HW_IMAGE}
                                                        ${KOS_IMAGE} # will be installed by build_sd_image
                       COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_PROPERTY:vendor_romfs,ROMFS_LOCATION>
                                                        ${BOOT_DIR}/${VENDOR_IMAGE}
                       DEPENDS vendor_romfs)

    include (${KL_SDK_ROOT_PATH}/common/build-sd-image.cmake)
    # SD card image with KasperskyOS for the target hardware platform.
    build_sd_image (sd-image
                    KOS_IMAGE_TARGET      ${KOS_IMAGE}
                    PATH_PARTITION1_IMAGE ${BOOT_DIR}
                    KOS_VENDOR_IMAGE      ${VENDOR_IMAGE}
                    PARTITION_CMD         -p1 ${BOOT_DIR}   -%1 50 -f1 fat32
                                          -p2 ${ROOTFS_DIR} -%2 50 -f2 ext4)
    add_dependencies (sd-image boot_part_src rootfs_part_src)
else ()
    # KasperskyOS image for QEMU with simulation targets (sim, gdbsim, gdb).
    build_rootfs (rootfs DIR ${ROOTFS_DIR} DEPENDS rootfs_part_src)
    generate_qemu_target (qemu
                          KERNEL_IMAGE ${MINIMAL_KOS_IMAGE}
                          VENDOR_IMAGE vendor_romfs
                          ROOTFS_IMAGE rootfs)
endif ()

