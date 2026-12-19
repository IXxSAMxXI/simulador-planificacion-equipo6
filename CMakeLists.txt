# =============================================================================
#  CMakeLists.txt - Simulador de Algoritmos de Planificación de CPU (Equipo 6)
#
#  VS Code + CMake Tools (Windows y macOS): abrir esta carpeta, elegir el kit
#  (MSVC Build Tools x64 en Windows, Apple Clang en macOS) y compilar con F7.
#
#  Cada integrante agrega sus .cpp a la biblioteca planificador_core
#  (por ejemplo Core/algorithms/round_robin.cpp o Core/metrics.cpp).
# =============================================================================
cmake_minimum_required(VERSION 3.20)
project(SimuladorPlanificacion LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # /utf-8: los archivos están en UTF-8 (tildes en mensajes y comentarios).
    # /permissive-: cumplimiento estricto del estándar.
    add_compile_options(/W4 /permissive- /utf-8 /EHsc)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# --- Motor y algoritmos ---------------------------------------------------
add_library(planificador_core STATIC
    Core/process.cpp
    Core/scheduler.cpp
    Core/algorithms/fcfs.cpp
    Core/algorithms/sjf.cpp
    Core/algorithms/round_robin.cpp     # Estratega de Turnos
    Core/algorithms/priority.cpp        # Estratega de Turnos
    Core/algorithms/srtf.cpp            # Estratega de Turnos (opcional)
    Core/metrics.cpp                    # Analista de Rendimiento
    Utils/file_handler.cpp              # Guardián de Pruebas y Archivos
    Utils/process_generator.cpp         # Guardián de Pruebas y Archivos
    Utils/result_exporter.cpp           # Guardián de Pruebas y Archivos
)
target_include_directories(planificador_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# --- Pruebas automáticas del motor ---------------------------------------
add_executable(test_core tests/test_core.cpp)
target_link_libraries(test_core PRIVATE planificador_core)

enable_testing()
add_test(NAME pruebas_motor COMMAND test_core)

# --- Pruebas y demo de Round Robin, Prioridades y SRTF (Estratega) ---------
add_executable(test_turnos tests/test_turnos.cpp)
target_link_libraries(test_turnos PRIVATE planificador_core)
add_test(NAME pruebas_turnos COMMAND test_turnos)

add_executable(demo_turnos demo/demo_turnos.cpp)
target_link_libraries(demo_turnos PRIVATE planificador_core)

# --- Pruebas de archivos y generación de procesos (Guardián) ---------------
add_executable(test_utils tests/test_utils.cpp)
target_link_libraries(test_utils PRIVATE planificador_core)
target_compile_definitions(test_utils PRIVATE DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_test(NAME pruebas_utils COMMAND test_utils)

# --- Pruebas de métricas (Analista) ---------------------------------------
add_executable(test_metrics tests/test_metrics.cpp)
target_link_libraries(test_metrics PRIVATE planificador_core)
target_compile_definitions(test_metrics PRIVATE PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME pruebas_metricas COMMAND test_metrics)

# --- Demostración del hito H1 --------------------------------------------
add_executable(demo_motor demo/demo_motor.cpp)
target_link_libraries(demo_motor PRIVATE planificador_core)

# --- Simulador completo (ejecutable de entrega) ----------------------------
#  Se crea solo cuando existe main.cpp en la raíz (Diseñador de la Consola).
#  Toma automáticamente todos los .cpp de UI/, así que agregar un archivo de
#  interfaz no requiere tocar este bloque. Hasta entonces, la compilación sigue
#  funcionando igual que antes.
#  CONFIGURE_DEPENDS hace que CMake vuelva a revisar estas carpetas en cada
#  compilación (F7), sin tener que reconfigurar a mano.
file(GLOB SIMULADOR_MAIN CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
file(GLOB UI_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/UI/*.cpp")
if(SIMULADOR_MAIN)
    add_executable(simulador ${SIMULADOR_MAIN} ${UI_SOURCES})
    target_link_libraries(simulador PRIVATE planificador_core)
endif()
