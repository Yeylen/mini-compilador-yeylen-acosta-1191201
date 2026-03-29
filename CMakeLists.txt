cmake_minimum_required(VERSION 3.20)
project(yeylenproyecto C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if (MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED gtk+-3.0)

find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)

set(GENERADOS_DIR ${CMAKE_CURRENT_BINARY_DIR}/generados)
file(MAKE_DIRECTORY ${GENERADOS_DIR})

# ===== LÉXICO (Flex con prefijo alx) =====
FLEX_TARGET(LexerLexico
    ${CMAKE_CURRENT_SOURCE_DIR}/core/lexer.l
    ${GENERADOS_DIR}/lexer_flex.c
    COMPILE_FLAGS "--header-file=${GENERADOS_DIR}/lexer_flex.h"
)

# ===== SINTÁCTICO / SEMÁNTICO =====
BISON_TARGET(ParserSem
    ${CMAKE_CURRENT_SOURCE_DIR}/parser/parser.y
    ${GENERADOS_DIR}/parser.tab.c
    DEFINES_FILE ${GENERADOS_DIR}/parser.tab.h
)

FLEX_TARGET(LexerSem
    ${CMAKE_CURRENT_SOURCE_DIR}/parser/lexer.l
    ${GENERADOS_DIR}/lexer.yy.c
    COMPILE_FLAGS "--header-file=${GENERADOS_DIR}/lexer.yy.h"
)

ADD_FLEX_BISON_DEPENDENCY(LexerSem ParserSem)

add_library(core_lexico STATIC
    core/lexer_adapter.c
    core/tokens.c
    core/errores_lexicos.c
    core/resultado_lexico.c
    utilidades/cadenas.c
    ${FLEX_LexerLexico_OUTPUTS}
)

target_include_directories(core_lexico PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${GENERADOS_DIR}
)

add_library(core_semantico STATIC
    sintactico/ast.c
    sintactico/errores_sintacticos.c
    sintactico/contexto_parseo.c
    sintactico/impresor_ast.c
    sintactico/analizador_sintactico.c

    semantico/errores_semanticos.c
    semantico/tipos_dato.c
    semantico/tabla_simbolos.c
    semantico/contexto_semantico.c
    semantico/analizador_semantico.c

    analisis/analizador_integrado.c
    analisis/reporte_tabla_simbolos.c
    intermedio/generador_codigo_intermedio.c

    ${BISON_ParserSem_OUTPUTS}
    ${FLEX_LexerSem_OUTPUTS}
)

target_include_directories(core_semantico PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${GENERADOS_DIR}
)

add_executable(yeylenproyecto
    main.c
    ui/ui_app.c
    ui/ui_archivos.c
    ui/ui_busqueda.c
    ui/ui_exportar_csv.c
    ui/ui_editor_codigo.c
    ui/ui_tabla_tokens.c
    ui/ui_tabla_errores.c
    ui/ui_tabla_errores_generica.c
    ui/ui_tema.c
    ui/ui_traductor.c
    ui/ui_ventana_principal.c
)

target_include_directories(yeylenproyecto PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${GENERADOS_DIR}
    ${GTK3_INCLUDE_DIRS}
)

target_compile_options(yeylenproyecto PRIVATE
    ${GTK3_CFLAGS_OTHER}
)

target_link_directories(yeylenproyecto PRIVATE
    ${GTK3_LIBRARY_DIRS}
)

target_link_libraries(yeylenproyecto PRIVATE
    core_lexico
    core_semantico
    ${GTK3_LIBRARIES}
)
