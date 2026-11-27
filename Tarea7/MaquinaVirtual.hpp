#pragma once
// Tarea 7: maquina virtual de BabyDuck
// Ejecuta la fila de cuadruplos, uno por uno, usando la memoria de ejecucion.
#include <iostream>
#include <stdexcept>
#include <string>
#include "Cuadruplos.hpp"         // Cuadruplo, fila, VACIO, MemoriaVirtual
#include "DirFunciones.hpp"       // para ERA / PARAM
#include "MemoriaEjecucion.hpp"

class MaquinaVirtual {
public:
    MaquinaVirtual(const structures::Queue<Cuadruplo>& fila, const DirFunciones& dir,
                   const MemoriaVirtual& mv, const Funcion& programa)
        : fila(fila), dir(dir) {
        // 1) Memoria global: tantas casillas como variables globales se dieron de alta
        mem.globalInt.resize(mv.usadas(Segmento::GLOBAL, Tipo::INT));
        mem.globalFloat.resize(mv.usadas(Segmento::GLOBAL, Tipo::FLOAT));

        // 2) Constantes: el texto ("5", "2.5", "\"a\"") se convierte a su valor
        mem.cteInt.resize(mv.usadas(Segmento::CONSTANTE, Tipo::INT));
        mem.cteFloat.resize(mv.usadas(Segmento::CONSTANTE, Tipo::FLOAT));
        mem.cteString.resize(mv.usadas(Segmento::CONSTANTE, Tipo::STRING));
        for (const std::string& valor : mv.listaConstantes()) {
            int d = mv.direccionConstante(valor);
            int c = d % 1000;
            if (d / 1000 == 8)      mem.cteInt[c] = std::stoi(valor);
            else if (d / 1000 == 9) mem.cteFloat[c] = std::stod(valor);
            else                    mem.cteString[c] = valor.substr(1, valor.size() - 2);  // sin comillas
        }

        // 3) Marco de main (sus temporales)
        mem.marcos.push(Marco(programa.tam));
    }

    // Ciclo principal: leer el cuadruplo actual, ejecutarlo, pasar al siguiente
    void ejecutar() {
        int ip = 1;   // numero del cuadruplo actual (instruction pointer)
        while (true) {
            const Cuadruplo& q = fila.at(ip - 1);
            const std::string& op = q.op;

            if (op == "+" || op == "-" || op == "*" || op == "/") {
                double a = mem.leer(q.izq), b = mem.leer(q.der);
                if (op == "/" && b == 0) throw std::runtime_error("division entre cero");
                double r = op == "+" ? a + b : op == "-" ? a - b : op == "*" ? a * b : a / b;
                mem.escribir(q.res, r);
                ip++;
            } else if (op == ">" || op == "<" || op == "!=") {
                double a = mem.leer(q.izq), b = mem.leer(q.der);
                bool r = op == ">" ? a > b : op == "<" ? a < b : a != b;
                mem.escribir(q.res, r);
                ip++;
            } else if (op == "=") {
                mem.escribir(q.res, mem.leer(q.izq));
                ip++;
            } else if (op == "GOTO") {
                ip = q.res;
            } else if (op == "GOTOF") {
                ip = mem.leer(q.izq) == 0 ? q.res : ip + 1;
            } else if (op == "print") {
                if (q.izq == VACIO) {                 // fin del print: salto de linea
                    std::cout << "\n";
                    inicioLinea = true;
                } else {
                    if (!inicioLinea) std::cout << " ";   // espacio entre elementos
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
            } else if (op == "ERA") {
                // Crear el marco de la funcion (todavia no se activa)
                const Funcion* f = dir.buscarPorInicio(q.res);
                mem.pendientes.push(Marco(f->tam));
                llamadas.push(f);
                ip++;
            } else if (op == "PARAM") {
                // Copiar el argumento (del marco actual) al parametro k (del marco nuevo)
                const Funcion* f = llamadas.peek();
                mem.escribirParametro(f->dirParametros[q.res - 1], mem.leer(q.izq));
                ip++;
            } else if (op == "GOSUB") {
                // Activar el marco nuevo y recordar a donde regresar
                Marco m = mem.pendientes.pop();
                llamadas.pop();
                m.regreso = ip + 1;
                mem.marcos.push(m);
                ip = q.res;
            } else if (op == "RETURN") {
                // Dejar el valor en la variable global de la funcion y terminarla
                mem.escribir(q.res, mem.leer(q.izq));
                ip = mem.marcos.pop().regreso;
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
    structures::Stack<const Funcion*> llamadas;   // funcion de cada ERA pendiente (para PARAM)
    bool inicioLinea = true;                      // para separar con espacios lo que imprime print
};
