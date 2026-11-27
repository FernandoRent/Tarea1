#pragma once
// Tarea 7: memoria de ejecucion de BabyDuck
// Guarda los VALORES reales mientras corre el programa.
// Se indexa con las mismas direcciones virtuales que genero el compilador:
//
//   segmento = dir / 1000      (1 = global int, 2 = global float, ... 10 = constante string)
//   casilla  = dir % 1000      (posicion dentro de ese segmento)
//
//   1 global int     2 global float
//   3 local int      4 local float                       <- en el marco de la funcion
//   5 temporal int   6 temporal float   7 temporal bool  <- en el marco de la funcion
//   8 constante int  9 constante float  10 constante string
#include <stdexcept>
#include <string>
#include <vector>
#include "structures/Stack.hpp"   // pila propia (Tarea 1)
#include "DirFunciones.hpp"       // Tamano (cuantas casillas pide cada funcion)

// Un marco (registro de activacion): locales y temporales de UNA llamada.
// Cada llamada tiene el suyo, asi la recursion no pisa valores.
struct Marco {
    std::vector<int>    localInt, tempInt, tempBool;   // bool se guarda como 0 / 1
    std::vector<double> localFloat, tempFloat;
    int regreso = 0;   // cuadruplo al que se regresa despues de la llamada (GOSUB)

    Marco() = default;
    explicit Marco(const Tamano& t)
        : localInt(t.localInt), tempInt(t.tempInt), tempBool(t.tempBool),
          localFloat(t.localFloat), tempFloat(t.tempFloat) {}
};

class MemoriaEjecucion {
public:
    // Memoria global (variables del programa y valores de retorno de las funciones)
    std::vector<int>    globalInt;
    std::vector<double> globalFloat;
    // Constantes (se llenan una vez, antes de ejecutar)
    std::vector<int>         cteInt;
    std::vector<double>      cteFloat;
    std::vector<std::string> cteString;

    structures::Stack<Marco> marcos;      // marco de arriba = funcion que se esta ejecutando
    structures::Stack<Marco> pendientes;  // marcos creados por ERA que aun no hacen GOSUB

    // Leer el valor de una direccion (int y bool regresan como double: 5 -> 5.0)
    double leer(int dir) {
        int c = dir % 1000;
        switch (dir / 1000) {
            case 1:  return casilla(globalInt, c);
            case 2:  return casilla(globalFloat, c);
            case 3:  return casilla(marcos.peek().localInt, c);
            case 4:  return casilla(marcos.peek().localFloat, c);
            case 5:  return casilla(marcos.peek().tempInt, c);
            case 6:  return casilla(marcos.peek().tempFloat, c);
            case 7:  return casilla(marcos.peek().tempBool, c);
            case 8:  return casilla(cteInt, c);
            case 9:  return casilla(cteFloat, c);
        }
        throw std::runtime_error("direccion invalida " + std::to_string(dir));
    }

    // Escribir un valor en una direccion; si el segmento es int se corta el decimal
    void escribir(int dir, double valor) {
        escribirEn(marcos.peek(), dir, valor);
    }

    // PARAM: escribir en el marco NUEVO (el que creo ERA), no en el actual
    void escribirParametro(int dir, double valor) {
        escribirEn(pendientes.peek(), dir, valor);
    }

    // Es un letrero de print? (rango 10000)
    bool esString(int dir) const { return dir / 1000 == 10; }
    const std::string& leerString(int dir) { return casilla(cteString, dir % 1000); }

    // El tipo de la direccion es float?
    static bool esFloat(int dir) {
        int s = dir / 1000;
        return s == 2 || s == 4 || s == 6 || s == 9;
    }

private:
    void escribirEn(Marco& m, int dir, double valor) {
        int c = dir % 1000;
        switch (dir / 1000) {
            case 1: casilla(globalInt, c) = (int)valor;     return;
            case 2: casilla(globalFloat, c) = valor;        return;
            case 3: casilla(m.localInt, c) = (int)valor;    return;
            case 4: casilla(m.localFloat, c) = valor;       return;
            case 5: casilla(m.tempInt, c) = (int)valor;     return;
            case 6: casilla(m.tempFloat, c) = valor;        return;
            case 7: casilla(m.tempBool, c) = valor != 0;    return;
        }
        throw std::runtime_error("no se puede escribir en " + std::to_string(dir));
    }

    // Acceso a una casilla revisando que exista
    template <typename T>
    static T& casilla(std::vector<T>& v, int c) {
        if (c < 0 || c >= (int)v.size())
            throw std::runtime_error("casilla fuera de rango");
        return v[c];
    }
};
