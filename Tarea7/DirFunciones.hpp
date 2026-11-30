#pragma once
// ============================================================
// DirFunciones.hpp  -  Directorio de funciones y tablas de variables
//   DirFunciones: nombre -> Funcion
//   Funcion: firma, inicio, tamano y su TablaVariables
//   TablaVariables: nombre -> Variable (tipo y direccion)
// ============================================================
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include "Semantica.hpp"

struct Variable {
    std::string nombre;
    Tipo tipo;
    int dir;
};

// Variables de un scope (global o una funcion)
class TablaVariables {
public:
    // Regresa true si el nombre ya esta
    bool existe(const std::string& nombre) const {
        return vars.count(nombre) > 0;
    }

    // Agrega la variable; si ya existia, regresa false
    bool agregar(const std::string& nombre, Tipo tipo, int dir) {
        if (existe(nombre)) return false;
        vars[nombre] = Variable{nombre, tipo, dir};
        return true;
    }

    // Regresa la variable; si no existe, nullptr
    const Variable* buscar(const std::string& nombre) const {
        auto it = vars.find(nombre);
        return it == vars.end() ? nullptr : &it->second;
    }

    void imprimir() const {
        for (const auto& par : vars)
            std::cout << "    " << par.first << " : " << nombreTipo(par.second.tipo)
                      << " -> " << par.second.dir << "\n";
    }

private:
    std::unordered_map<std::string, Variable> vars;
};

// Casillas que pide una funcion en cada llamada
struct Tamano {
    int localInt = 0, localFloat = 0;
    int tempInt = 0, tempFloat = 0, tempBool = 0;
};

struct Funcion {
    std::string nombre;
    Tipo retorno;
    std::vector<Tipo> parametros;   // tipos en orden
    std::vector<int> dirParametros; // donde PARAM copia cada argumento
    TablaVariables tabla;           // parametros y locales
    int inicio = -1;                // primer cuadruplo
    int dirRetorno = -1;            // global donde deja su resultado
    Tamano tam;
};

// El programa (global) tambien se guarda aqui, como funcion void
class DirFunciones {
public:
    // Regresa true si el nombre ya esta
    bool existe(const std::string& nombre) const {
        return funcs.count(nombre) > 0;
    }

    // Agrega la funcion vacia; si ya existia, regresa false
    bool agregar(const std::string& nombre, Tipo retorno) {
        if (existe(nombre)) return false;
        Funcion f;                  // tabla vacia, sin parametros todavia
        f.nombre = nombre;
        f.retorno = retorno;
        funcs[nombre] = f;
        return true;
    }

    // Regresa la funcion (debe existir)
    Funcion& buscar(const std::string& nombre) {
        return funcs.at(nombre);
    }

    // Regresa todas las funciones (para guardar el .obj)
    const std::unordered_map<std::string, Funcion>& todas() const { return funcs; }

    // Regresa la funcion que empieza en ese cuadruplo; si ninguna, nullptr
    const Funcion* buscarPorInicio(int inicio) const {
        for (const auto& par : funcs)
            if (par.second.inicio == inicio) return &par.second;
        return nullptr;
    }

    void imprimir() const {
        for (const auto& par : funcs) {
            const Funcion& f = par.second;
            std::cout << f.nombre << " (" << nombreTipo(f.retorno) << ", "
                      << f.parametros.size() << " parametros";
            if (f.inicio != -1) std::cout << ", inicia en " << f.inicio;
            if (f.dirRetorno != -1) std::cout << ", regresa en " << f.dirRetorno;
            std::cout << ")\n";
            if (f.inicio != -1)
                std::cout << "    ERA -> locales int " << f.tam.localInt
                          << ", float " << f.tam.localFloat
                          << " | temporales int " << f.tam.tempInt
                          << ", float " << f.tam.tempFloat
                          << ", bool " << f.tam.tempBool << "\n";
            f.tabla.imprimir();
        }
    }

private:
    std::unordered_map<std::string, Funcion> funcs;
};
