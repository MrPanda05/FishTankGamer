cmake_minimum_required(VERSION 3.16)
project(fishtank C)

add_executable(fishtank_app app/main.c)
target_compile_options(fishtank_app PRIVATE -Wall -Wextra)

if(NOT DEFINED KDIR)
  execute_process(COMMAND uname -r
                  OUTPUT_VARIABLE KERNEL_RELEASE
                  OUTPUT_STRIP_TRAILING_WHITESPACE)
  set(KDIR /lib/modules/${KERNEL_RELEASE}/build)
endif()

if(NOT EXISTS ${KDIR}/Makefile)
  message(FATAL_ERROR "Kernel headers not found in ${KDIR}. "
                      "Run: sudo apt install linux-headers-$(uname -r)")
endif()

set(MOD_DIR ${CMAKE_CURRENT_BINARY_DIR}/driver)
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/driver)

add_custom_command(
  OUTPUT ${MOD_DIR}/fishtank.ko
  COMMAND ${CMAKE_COMMAND} -E make_directory ${MOD_DIR}
  COMMAND ${CMAKE_COMMAND} -E copy ${SRC_DIR}/fishtank.c ${SRC_DIR}/fishtank.h ${SRC_DIR}/Kbuild ${MOD_DIR}
  COMMAND make -C ${KDIR} M=${MOD_DIR} modules
  DEPENDS ${SRC_DIR}/fishtank.c ${SRC_DIR}/fishtank.h ${SRC_DIR}/Kbuild
  VERBATIM)

add_custom_target(driver ALL DEPENDS ${MOD_DIR}/fishtank.ko)

# make "clean" also remove the files the kernel build creates
set_property(DIRECTORY APPEND PROPERTY ADDITIONAL_CLEAN_FILES ${MOD_DIR})
