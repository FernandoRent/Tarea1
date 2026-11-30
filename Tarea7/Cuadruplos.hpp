#pragma once
// ============================================================
// Cuadruplos.hpp  -  Pilas, fila de cuadruplos y textoAOp
// El objeto "gen" del parser es un GeneradorCuadruplos.
// ============================================================
#include <iomanip>
#include <iostream>
#include <string>
#include "structures/Stack.hpp"
#include "structures/Queue.hpp"
#include "Semantica.hpp"
#include "Memoria.hpp"

// (op, izq, der, res)   ej. a + b -> (+, 1000, 1001, 5000)
// VACIO = casilla sin usar
const int VACIO = -1;

struct Cuadruplo {
    std::string op;
    int izq;
    int der;
    int res;
};

// Regresa el numero como texto; si es VACIO, regresa ""
inline std::string casilla(int x) {
    return x == VACIO ? "" : std::to_string(x);
}

// Imprime un cuadruplo como (op, izq, der, res)
inline std::ostream& operator<<(std::ostream& os, const Cuadruplo& q) {
    os << "(" << q.op << ", " << casilla(q.izq) << ", " << casilla(q.der)
       << ", " << casilla(q.res) << ")";
    return os;
}

class GeneradorCuadruplos {
public:
    structures::Stack<std::string> pOperadores;  // operadores; "(" separa sub-expresiones
    structures::Stack<int>         pOperandos;   // direcciones
    structures::Stack<Tipo>        pTipos;       // tipo de cada operando
    structures::Stack<int>         pSaltos;      // saltos por rellenar y regresos de ciclos
    structures::Queue<Cuadruplo>   fila;
    MemoriaVirtual                 mem;

    // Regresa el siguiente temporal del tipo (int 5000, float 6000, bool 7000)
    int nuevoTemporal(Tipo t) {
        return mem.pedir(Segmento::TEMPORAL, t);
    }

    // Regresa el numero que tendra el proximo cuadruplo
    int siguiente() const {
        return (int)fila.size() + 1;
    }

    // Pone destino en la columna res del cuadruplo numero cuad
    void rellenar(int cuad, int destino) {
        fila.at(cuad - 1).res = destino;    // -1 porque la fila empieza en 0
    }

    // Agrega un cuadruplo al final de la fila
    void generar(const std::string& op, int izq, int der, int res) {
        fila.enqueue(Cuadruplo{op, izq, der, res});
    }

    // Imprime la fila completa como tabla
    void imprimir() const {
        std::cout << "\nFila de cuadruplos (" << fila.size() << ")\n";
        std::cout << std::left
                  << std::setw(4) << "#"   << "| " << std::setw(8) << "op"
                  << "| " << std::setw(8) << "izq" << "| " << std::setw(8) << "der"
                  << "| " << "res" << "\n";
        std::cout << "----+---------+---------+---------+-------\n";
        int i = 1;
        for (const Cuadruplo& q : fila) {
            std::cout << std::setw(4) << i++ << "| " << std::setw(8) << q.op
                      << "| " << std::setw(8) << casilla(q.izq) << "| " << std::setw(8)
                      << casilla(q.der) << "| " << casilla(q.res) << "\n";
        }
    }
};

// Convierte "+" en Op::SUMA, etc.; si no lo encuentra, regresa ASIG
inline Op textoAOp(const std::string& op) {
    if (op == "+")  return Op::SUMA;
    if (op == "-")  return Op::RESTA;
    if (op == "*")  return Op::MULT;
    if (op == "/")  return Op::DIV;
    if (op == ">")  return Op::MAYOR;
    if (op == "<")  return Op::MENOR;
    if (op == "!=") return Op::DIF;
    return Op::ASIG;   // "="
}
