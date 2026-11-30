#pragma once
// ============================================================
// Memoria.hpp  -  Direcciones virtuales (en compilacion)
// El rango de la direccion dice el segmento y el tipo:
//
//   Segmento    int          float        bool         string
//   Global      1000-1999    2000-2999
//   Local       3000-3999    4000-4999
//   Temporal    5000-5999    6000-6999    7000-7999
//   Constante   8000-8999    9000-9999                 10000-10999
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include "Semantica.hpp"

enum class Segmento { GLOBAL, LOCAL, TEMPORAL, CONSTANTE };

class MemoriaVirtual {
public:
    static const int TAM = 1000;   // casillas por segmento y tipo

    // Regresa la siguiente direccion libre de ese segmento y tipo; si se lleno, -1
    int pedir(Segmento s, Tipo t) {
        int idx = indice(s, t);                          // que rango es
        if (idx < 0 || contador[idx] >= TAM) return -1;
        return base(idx) + contador[idx]++;              // inicio del rango + usadas
    }

    // Regresa locales a 3000/4000 y temporales a 5000/6000/7000
    void reiniciarLocales() {
        for (Segmento s : {Segmento::LOCAL, Segmento::TEMPORAL})
            for (Tipo t : {Tipo::INT, Tipo::FLOAT, Tipo::BOOL}) {
                int idx = indice(s, t);
                if (idx >= 0) contador[idx] = 0;
            }
    }

    // Regresa cuantas direcciones se han usado de ese segmento y tipo
    int usadas(Segmento s, Tipo t) const {
        int idx = indice(s, t);
        return idx < 0 ? 0 : contador[idx];
    }

    // Si la constante ya existe, regresa su direccion; si no, le da una nueva
    int constante(const std::string& valor, Tipo t) {
        auto it = constantes.find(valor);
        if (it != constantes.end()) return it->second;   // ya existia
        int dir = pedir(Segmento::CONSTANTE, t);         // nueva: 8000.., 9000.. o 10000..
        if (dir < 0) return -1;
        constantes[valor] = dir;
        ordenConstantes.push_back(valor);
        return dir;
    }

    // Regresan las constantes y su direccion (para la VM)
    const std::vector<std::string>& listaConstantes() const { return ordenConstantes; }
    int direccionConstante(const std::string& valor) const { return constantes.at(valor); }

    // Imprime la tabla de constantes
    void imprimirConstantes() const {
        std::cout << "\nTabla de constantes\n";
        for (const std::string& valor : ordenConstantes)
            std::cout << "  " << constantes.at(valor) << " : " << valor << "\n";
    }

private:
    // Un contador por rango, en el orden de la tabla de arriba
    int contador[10] = {0};
    std::unordered_map<std::string, int> constantes;   // valor -> direccion
    std::vector<std::string> ordenConstantes;          // orden de alta

    // Regresa el inicio del rango: 0 -> 1000, 1 -> 2000, ...
    static int base(int idx) { return (idx + 1) * TAM; }

    // Regresa el numero de rango (0..9) de ese segmento y tipo; si no existe, -1
    static int indice(Segmento s, Tipo t) {
        switch (s) {
            case Segmento::GLOBAL:
                if (t == Tipo::INT) return 0;
                if (t == Tipo::FLOAT) return 1;
                return -1;
            case Segmento::LOCAL:
                if (t == Tipo::INT) return 2;
                if (t == Tipo::FLOAT) return 3;
                return -1;
            case Segmento::TEMPORAL:
                if (t == Tipo::INT) return 4;
                if (t == Tipo::FLOAT) return 5;
                if (t == Tipo::BOOL) return 6;
                return -1;
            case Segmento::CONSTANTE:
                if (t == Tipo::INT) return 7;
                if (t == Tipo::FLOAT) return 8;
                if (t == Tipo::STRING) return 9;
                return -1;
        }
        return -1;
    }
};
