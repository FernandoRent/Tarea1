#pragma once
// ============================================================
// MaquinaVirtual.hpp  -  Ejecuta la fila de cuadruplos
//   ejecutar(): un if por cada op, en este orden:
//     aritmeticos, relacionales, =, saltos, print/read,
//     funciones (ERA PARAM GOSUB RETURN ENDFUNC), END
// ============================================================
#include <iostream>
#include <stdexcept>
#include <string>
#include "Cuadruplos.hpp"
#include "DirFunciones.hpp"
#include "MemoriaEjecucion.hpp"

class MaquinaVirtual {
public:
    // Crea las globales, carga las constantes y mete el marco de main
    MaquinaVirtual(const structures::Queue<Cuadruplo>& fila, const DirFunciones& dir,
                   const MemoriaVirtual& mv, const Funcion& programa)
        : fila(fila), dir(dir) {
        // Globales
        mem.globalInt.resize(mv.usadas(Segmento::GLOBAL, Tipo::INT));
        mem.globalFloat.resize(mv.usadas(Segmento::GLOBAL, Tipo::FLOAT));

        // Constantes: de texto a valor
        mem.cteInt.resize(mv.usadas(Segmento::CONSTANTE, Tipo::INT));
        mem.cteFloat.resize(mv.usadas(Segmento::CONSTANTE, Tipo::FLOAT));
        mem.cteString.resize(mv.usadas(Segmento::CONSTANTE, Tipo::STRING));
        for (const std::string& valor : mv.listaConstantes()) {
            int d = mv.direccionConstante(valor);
            int c = d % 1000;                                     // casilla
            if (d / 1000 == 8)      mem.cteInt[c] = std::stoi(valor);
            else if (d / 1000 == 9) mem.cteFloat[c] = std::stod(valor);
            else                    mem.cteString[c] = valor.substr(1, valor.size() - 2);
        }

        // Marco de main
        mem.marcos.push(Marco(programa.tam));
    }

    // Ejecuta el cuadruplo ip y avanza; los saltos cambian ip; termina en END
    void ejecutar() {
        int ip = 1;   // cuadruplo actual
        while (true) {
            const Cuadruplo& q = fila.at(ip - 1);   // la fila empieza en 0
            const std::string& op = q.op;

            // --- Operadores ---
            if (op == "+" || op == "-" || op == "*" || op == "/") {
                double a = mem.leer(q.izq), b = mem.leer(q.der);
                if (op == "/" && b == 0) throw std::runtime_error("division entre cero");
                // ? : elige la operacion; la ultima opcion es "/"
                double r = op == "+" ? a + b : op == "-" ? a - b : op == "*" ? a * b : a / b;
                mem.escribir(q.res, r);
                ip++;
            } else if (op == ">" || op == "<" || op == "!=") {
                double a = mem.leer(q.izq), b = mem.leer(q.der);
                // la ultima opcion es "!="
                bool r = op == ">" ? a > b : op == "<" ? a < b : a != b;
                mem.escribir(q.res, r);
                ip++;
            } else if (op == "=") {
                mem.escribir(q.res, mem.leer(q.izq));
                ip++;

            // --- Saltos ---
            } else if (op == "GOTO") {
                ip = q.res;
            } else if (op == "GOTOF") {
                ip = mem.leer(q.izq) == 0 ? q.res : ip + 1;   // falso = saltar

            // --- Entrada / salida ---
            } else if (op == "print") {
                if (q.izq == VACIO) {                 // fin del print
                    std::cout << "\n";
                    inicioLinea = true;
                } else {
                    if (!inicioLinea) std::cout << " ";
                    if (mem.esString(q.izq))                    std::cout << mem.leerString(q.izq);
                    else if (MemoriaEjecucion::esFloat(q.izq))  std::cout << mem.leer(q.izq);
                    else                                        std::cout << (int)mem.leer(q.izq);
                    inicioLinea = false;
                }
                ip++;
            } else if (op == "read") {
                double v;
                if (!(std::cin >> v)) throw std::runtime_error("no se pudo leer un numero");
                mem.escribir(q.res, v);
                ip++;

            // --- Funciones ---
            } else if (op == "ERA") {
                // marco nuevo, todavia sin activar
                const Funcion* f = dir.buscarPorInicio(q.res);
                mem.pendientes.push(Marco(f->tam));       // tamano calculado al compilar
                llamadas.push(f);
                ip++;
            } else if (op == "PARAM") {
                // argumento (marco actual) -> parametro res (marco nuevo)
                const Funcion* f = llamadas.peek();
                mem.escribirParametro(f->dirParametros[q.res - 1], mem.leer(q.izq));
                ip++;
            } else if (op == "GOSUB") {
                // activar el marco y guardar el regreso
                Marco m = mem.pendientes.pop();
                llamadas.pop();
                m.regreso = ip + 1;                       // el cuadruplo despues del GOSUB
                mem.marcos.push(m);
                ip = q.res;
            } else if (op == "RETURN") {
                // resultado a la global de la funcion y salir
                mem.escribir(q.res, mem.leer(q.izq));
                ip = mem.marcos.pop().regreso;            // sacar el marco y volver
            } else if (op == "ENDFUNC") {
                ip = mem.marcos.pop().regreso;

            } else if (op == "END") {
                return;
            } else {
                throw std::runtime_error("codigo de operacion desconocido: " + op);
            }
        }
    }

private:
    const structures::Queue<Cuadruplo>& fila;
    const DirFunciones& dir;
    MemoriaEjecucion mem;
    structures::Stack<const Funcion*> llamadas;   // funcion de cada ERA (la usa PARAM)
    bool inicioLinea = true;
};
