# Tarea 7: BabyDuck completo con maquina virtual
find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

# Generar el parser con Bison (parser.cpp + parser.hpp con los tokens)
bison_target(
    bd_parser
    babyduck.y
    ${CMAKE_CURRENT_BINARY_DIR}/parser.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/parser.hpp
)

# Generar el scanner con Flex
flex_target(
    bd_lexer
    babyduck.l
    ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
)

# El scanner necesita parser.hpp, asi que Bison va primero
add_flex_bison_dependency(bd_lexer bd_parser)

add_executable(babyduck7
    ${BISON_bd_parser_OUTPUTS}
    ${FLEX_bd_lexer_OUTPUTS}
)

target_include_directories(babyduck7 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)

# Para usar Stack.hpp y Queue.hpp de la Tarea 1 (include/structures)
target_link_libraries(babyduck7 PRIVATE structures)

if(MSVC)
    target_compile_options(babyduck7 PRIVATE /W4)
else()
    target_compile_options(babyduck7 PRIVATE -Wall -Wextra -pedantic)
endif()

# ---------------- Pruebas con CTest ----------------
# Cada .txt de tests/validos debe ser ACEPTADO (el programa regresa 0).
file(GLOB CASOS_VALIDOS ${CMAKE_CURRENT_SOURCE_DIR}/tests/validos/*.txt)
foreach(caso ${CASOS_VALIDOS})
    get_filename_component(nombre ${caso} NAME_WE)
    add_test(NAME babyduck7_${nombre} COMMAND babyduck7 ${caso} -c)
endforeach()

# Cada .txt de tests/errores debe ser RECHAZADO (el programa regresa 1).
file(GLOB CASOS_ERRORES ${CMAKE_CURRENT_SOURCE_DIR}/tests/errores/*.txt)
foreach(caso ${CASOS_ERRORES})
    get_filename_component(nombre ${caso} NAME_WE)
    add_test(NAME babyduck7_${nombre} COMMAND babyduck7 ${caso} -c)
    set_tests_properties(babyduck7_${nombre} PROPERTIES WILL_FAIL TRUE)
endforeach()

# Tarea 7: cada .txt de tests/ejecucion se COMPILA Y EJECUTA; su salida debe
# contener lo que dice el .salida del mismo nombre.
# Si no hay .salida, el programa debe fallar al ejecutar (ej. division entre cero).
file(GLOB CASOS_EJECUCION ${CMAKE_CURRENT_SOURCE_DIR}/tests/ejecucion/*.txt)
foreach(caso ${CASOS_EJECUCION})
    get_filename_component(nombre ${caso} NAME_WE)
    get_filename_component(carpeta ${caso} DIRECTORY)
    add_test(NAME babyduck7_${nombre} COMMAND babyduck7 ${caso})
    if(EXISTS ${carpeta}/${nombre}.salida)
        file(READ ${carpeta}/${nombre}.salida esperado)
        string(STRIP "${esperado}" esperado)
        # cada salto de linea acepta \n o \r\n (Windows)
        string(REGEX REPLACE "\r?\n" "[\r\n]+" esperado "${esperado}")
        set_tests_properties(babyduck7_${nombre} PROPERTIES PASS_REGULAR_EXPRESSION "${esperado}")
    else()
        set_tests_properties(babyduck7_${nombre} PROPERTIES WILL_FAIL TRUE)
    endif()
endforeach()

# Codigo objeto: la VM sola ejecuta el .obj que dejo la prueba x01
add_test(NAME babyduck7_obj_x01 COMMAND babyduck7 -vm x01_factorial.obj)
set_tests_properties(babyduck7_obj_x01 PROPERTIES
    DEPENDS babyduck7_x01_factorial
    PASS_REGULAR_EXPRESSION "f 120")
