cmake_minimum_required(VERSION 3.25)

project(corintia LANGUAGES C)

# Corintia es una interfaz propia sobre el motor EchoPod que trae NeoDial (NeoDial/engine).
set(ECHO_ENGINE_ONLY ON CACHE BOOL "Corintia aporta su propia interfaz" FORCE)
set(ECHO_INTERFACE corintia_app CACHE STRING "La interfaz que enlazan el simulador y el firmware" FORCE)
if(CMAKE_CROSSCOMPILING)
  set(ECHO_FACES_LIBRARY corintia_faces CACHE STRING "Lo que Corintia carga en la ventana de las caras" FORCE)
endif()
set(ECHO_PRODUCT_NAME "Corintia" CACHE STRING "Nombre del reproductor por USB" FORCE)
# FORCE: sin el, una carpeta de compilacion ya configurada se queda con el numero anterior.
set(ECHO_FIRMWARE_VERSION "0.11.1" CACHE STRING "Version de Corintia" FORCE)
set(ECHO_NEO_IMAGE_NUMBER "403" CACHE STRING "DP3_V<numero>.IMG, uno mas por cada version")

# Solo para probar en el aparato: apaga el amplificador de auriculares mientras el sonido
# va por Bluetooth. El motor lo deja encendido porque nadie ha comprobado que la senal de
# Bluetooth no pase por el; hasta probarlo con unos auriculares, no va en la imagen normal.
option(CORINTIA_AMP_OFF "Apagar el amplificador con Bluetooth (imagen de prueba)" OFF)
if(CORINTIA_AMP_OFF)
  add_compile_definitions(CORINTIA_AMP_OFF)
endif()

# Miniaturas de caratula que el motor guarda en memoria. NeoDial reserva 7 para su carrusel;
# la lista de albumes de Corintia ensena 5 filas, asi que con 6 sobra una.
add_compile_definitions(ECHO_COVER_CACHE_SLOTS=6)

# Los paquetes de idioma de la imagen son los de Corintia (assets/lang, de
# tools/build_strings.py), en el orden de idiomas del motor. La variable normal tapa la de
# cache que el motor define con los suyos.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/NeoDial/engine/assets/lang/languages.json CORINTIA_LANGUAGES)
string(JSON CORINTIA_LANGUAGE_TOTAL LENGTH "${CORINTIA_LANGUAGES}" languages)
math(EXPR CORINTIA_LANGUAGE_LAST "${CORINTIA_LANGUAGE_TOTAL} - 1")
set(ECHO_LANGUAGE_PACK_FILES "")
foreach(language RANGE 0 ${CORINTIA_LANGUAGE_LAST})
    string(JSON language_code GET "${CORINTIA_LANGUAGES}" languages ${language} code)
    list(APPEND ECHO_LANGUAGE_PACK_FILES ${CMAKE_CURRENT_SOURCE_DIR}/assets/lang/${language_code}.bin)
endforeach()
add_subdirectory(NeoDial/engine engine)
add_subdirectory(src/corintia)
