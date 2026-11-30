#pragma once
// ============================================================
// Semantica.hpp  -  Tipos, operadores y cubo semantico
// cubo.resultado(izq, der, op) -> tipo del resultado o ERROR
// ============================================================
#include <initializer_list>

// BOOL sale de > < != (no se declara). STRING solo para letreros de print.
enum class Tipo { INT, FLOAT, BOOL, VOID, STRING, ERROR };

// Cada operador nuevo va aqui, en NUM_OPS y en textoAOp (Cuadruplos.hpp)
enum class Op { SUMA, RESTA, MULT, DIV, MAYOR, MENOR, DIF, ASIG };

class CuboSemantico {
public:
    CuboSemantico() {
        // Lo que no se llene abajo queda como ERROR
        for (int i = 0; i < NUM_TIPOS; i++)
            for (int j = 0; j < NUM_TIPOS; j++)
                for (int k = 0; k < NUM_OPS; k++)
                    cubo[i][j][k] = Tipo::ERROR;

        // + - * : int si ambos son int, float si hay un float
        for (Op op : {Op::SUMA, Op::RESTA, Op::MULT}) {
            poner(Tipo::INT,   Tipo::INT,   op, Tipo::INT);
            poner(Tipo::INT,   Tipo::FLOAT, op, Tipo::FLOAT);
            poner(Tipo::FLOAT, Tipo::INT,   op, Tipo::FLOAT);
            poner(Tipo::FLOAT, Tipo::FLOAT, op, Tipo::FLOAT);
        }

        // / : siempre float
        poner(Tipo::INT,   Tipo::INT,   Op::DIV, Tipo::FLOAT);
        poner(Tipo::INT,   Tipo::FLOAT, Op::DIV, Tipo::FLOAT);
        poner(Tipo::FLOAT, Tipo::INT,   Op::DIV, Tipo::FLOAT);
        poner(Tipo::FLOAT, Tipo::FLOAT, Op::DIV, Tipo::FLOAT);

        // > < != : dan bool
        for (Op op : {Op::MAYOR, Op::MENOR, Op::DIF}) {
            poner(Tipo::INT,   Tipo::INT,   op, Tipo::BOOL);
            poner(Tipo::INT,   Tipo::FLOAT, op, Tipo::BOOL);
            poner(Tipo::FLOAT, Tipo::INT,   op, Tipo::BOOL);
            poner(Tipo::FLOAT, Tipo::FLOAT, op, Tipo::BOOL);
        }

        // = : [variable][valor]
        poner(Tipo::INT,   Tipo::INT,   Op::ASIG, Tipo::INT);
        poner(Tipo::FLOAT, Tipo::FLOAT, Op::ASIG, Tipo::FLOAT);
        poner(Tipo::FLOAT, Tipo::INT,   Op::ASIG, Tipo::FLOAT);
        // int = float no se permite
    }

    // Regresa el tipo de izq op der; si no se puede, ERROR
    Tipo resultado(Tipo izq, Tipo der, Op op) const {
        return cubo[(int)izq][(int)der][(int)op];
    }

private:
    static const int NUM_TIPOS = 6;
    static const int NUM_OPS = 8;
    Tipo cubo[NUM_TIPOS][NUM_TIPOS][NUM_OPS];   // [izq][der][op]

    // Llena una casilla del cubo
    void poner(Tipo izq, Tipo der, Op op, Tipo res) {
        cubo[(int)izq][(int)der][(int)op] = res;
    }
};

// Regresa el tipo como texto ("int", "float", ...)
inline const char* nombreTipo(Tipo t) {
    switch (t) {
        case Tipo::INT:   return "int";
        case Tipo::FLOAT: return "float";
        case Tipo::BOOL:  return "bool";
        case Tipo::VOID:  return "void";
        case Tipo::STRING: return "string";
        default:          return "error";
    }
}
