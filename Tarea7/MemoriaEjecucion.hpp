#pragma once
// ============================================================
// MemoriaEjecucion.hpp  -  Valores mientras corre el programa
//   segmento = dir / 1000      casilla = dir % 1000
//
//   1 global int     2 global float
//   3 local int      4 local float                       <- marco de la llamada
//   5 temporal int   6 temporal float   7 temporal bool  <- marco de la llamada
//   8 constante int  9 constante float  10 constante string
#include <stdexcept>
#include <string>
#include <vector>
#include "structures/Stack.hpp"
#include "DirFunciones.hpp"

// Locales y temporales de una llamada (cada llamada tiene el suyo)
struct Marco {
    std::vector<int>    localInt, tempInt, tempBool;
    std::vector<double> localFloat, tempFloat;
    int regreso = 0;   // a donde volver al terminar

    Marco() = default;
    explicit Marco(const Tamano& t)
        : localInt(t.localInt), tempInt(t.tempInt), tempBool(t.tempBool),
          localFloat(t.localFloat), tempFloat(t.tempFloat) {}
};

class MemoriaEjecucion {
public:
    // Globales (incluye donde dejan su resultado las funciones)
    std::vector<int>    globalInt;
    std::vector<double> globalFloat;
    // Constantes (se cargan antes de ejecutar)
    std::vector<int>         cteInt;
    std::vector<double>      cteFloat;
    std::vector<std::string> cteString;

    structures::Stack<Marco> marcos;      // arriba = la funcion que corre
    structures::Stack<Marco> pendientes;  // creados por ERA, esperando GOSUB

    // Regresa el valor de la direccion; local y temporal se leen del marco de arriba
    double leer(int dir) {
        int c = dir % 1000;              // casilla dentro del segmento
        switch (dir / 1000) {            // segmento (ver tabla de arriba)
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

    // Guarda el valor en la direccion (en el marco de arriba)
    void escribir(int dir, double valor) {
        escribirEn(marcos.peek(), dir, valor);
    }

    // Guarda el valor en el marco que creo ERA (todavia no activo)
    void escribirParametro(int dir, double valor) {
        escribirEn(pendientes.peek(), dir, valor);
    }

    // Regresa true si la direccion es un letrero (10000..)
    bool esString(int dir) const { return dir / 1000 == 10; }
    // Regresa el texto del letrero
    const std::string& leerString(int dir) { return casilla(cteString, dir % 1000); }

    // Regresa true si la direccion es de tipo float
    static bool esFloat(int dir) {
        int s = dir / 1000;
        return s == 2 || s == 4 || s == 6 || s == 9;
    }

private:
    // Guarda el valor en el marco m; si el segmento es int, corta el decimal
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

    // Regresa la casilla c del vector; si no existe, error
    template <typename T>
    static T& casilla(std::vector<T>& v, int c) {
        if (c < 0 || c >= (int)v.size())
            throw std::runtime_error("casilla fuera de rango");
        return v[c];
    }
};
