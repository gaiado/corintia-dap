cmake_minimum_required(VERSION 3.25)

project(corintia LANGUAGES C)

# Corintia es una interfaz propia sobre el motor EchoPod que trae NeoDial (NeoDial/engine).
set(ECHO_ENGINE_ONLY ON CACHE BOOL "Corintia aporta su propia interfaz" FORCE)
set(ECHO_INTERFACE corintia_app CACHE STRING "La interfaz que enlazan el simulador y el firmware" FORCE)
set(ECHO_PRODUCT_NAME "Corintia" CACHE STRING "Nombre del reproductor por USB" FORCE)
set(ECHO_FIRMWARE_VERSION "0.1.0" CACHE STRING "Version de Corintia")
set(ECHO_NEO_IMAGE_NUMBER "400" CACHE STRING "DP3_V<numero>.IMG, uno mas por cada version")

add_subdirectory(NeoDial/engine engine)
add_subdirectory(src/corintia)
