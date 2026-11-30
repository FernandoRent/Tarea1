#pragma once
// ============================================================
// Objeto.hpp  -  Codigo objeto (.obj)
//   guardarObj: el compilador escribe todo lo que necesita la VM
//   cargarObj:  la VM lo lee y ejecuta sin volver a compilar
//
// Formato (texto, un dato por renglon):
//   PROGRAMA nombre
//   GLOBALES cuantas_int cuantas_float
//   CONSTANTES n    y n renglones:  segmento valor     (8 int, 9 float, 10 string)
//   FUNCIONES n     y n renglones:  nombre inicio locInt locFloat tmpInt tmpFloat tmpBool k dir1..dirk
//   CUADRUPLOS n    y n renglones:  op izq der res     (-1 = vacio)
// ============================================================
#include <fstream>
#include <stdexcept>
#include <string>
#include "Cuadruplos.hpp"
#include "DirFunciones.hpp"

// Convierte "pruebas\fib.txt" en "fib.obj" (se guarda en la carpeta actual)
inline std::string nombreObj(const std::string& ruta) {
    size_t barra = ruta.find_last_of("/\\");
    std::string nombre = barra == std::string::npos ? ruta : ruta.substr(barra + 1);
    size_t punto = nombre.find_last_of('.');
    if (punto != std::string::npos) nombre = nombre.substr(0, punto);
    return nombre + ".obj";
}

// Escribe el .obj; si no se puede crear el archivo, regresa false
inline bool guardarObj(const std::string& ruta, const structures::Queue<Cuadruplo>& fila,
                       const DirFunciones& dir, const MemoriaVirtual& mem,
                       const std::string& programa) {
    std::ofstream out(ruta);
    if (!out) return false;
    out << "PROGRAMA " << programa << "\n";
    out << "GLOBALES " << mem.usadas(Segmento::GLOBAL, Tipo::INT) << " "
        << mem.usadas(Segmento::GLOBAL, Tipo::FLOAT) << "\n";

    out << "CONSTANTES " << mem.listaConstantes().size() << "\n";
    for (const std::string& valor : mem.listaConstantes())
        out << mem.direccionConstante(valor) / 1000 << " " << valor << "\n";

    out << "FUNCIONES " << dir.todas().size() << "\n";
    for (const auto& par : dir.todas()) {
        const Funcion& f = par.second;
        out << f.nombre << " " << f.inicio << " "
            << f.tam.localInt << " " << f.tam.localFloat << " "
            << f.tam.tempInt << " " << f.tam.tempFloat << " " << f.tam.tempBool << " "
            << f.dirParametros.size();
        for (int d : f.dirParametros) out << " " << d;
        out << "\n";
    }

    out << "CUADRUPLOS " << fila.size() << "\n";
    for (const Cuadruplo& q : fila)
        out << q.op << " " << q.izq << " " << q.der << " " << q.res << "\n";
    return true;
}

// Lee el .obj y llena fila, dir y mem igual que si se acabara de compilar.
// Regresa el nombre del programa; si el archivo no existe o esta incompleto, lanza error
inline std::string cargarObj(const std::string& ruta, structures::Queue<Cuadruplo>& fila,
                             DirFunciones& dir, MemoriaVirtual& mem) {
    std::ifstream in(ruta);
    if (!in) throw std::runtime_error("no se pudo abrir " + ruta);
    std::string etiqueta, programa;
    int n, gi, gf;

    in >> etiqueta >> programa;
    in >> etiqueta >> gi >> gf;
    for (int i = 0; i < gi; i++) mem.pedir(Segmento::GLOBAL, Tipo::INT);
    for (int i = 0; i < gf; i++) mem.pedir(Segmento::GLOBAL, Tipo::FLOAT);

    in >> etiqueta >> n;
    for (int i = 0; i < n; i++) {
        int seg;
        std::string valor;
        in >> seg;
        in.get();                                   // el espacio despues del segmento
        std::getline(in, valor);                    // el valor puede ser " " (un espacio)
        if (!valor.empty() && valor.back() == '\r') valor.pop_back();
        Tipo t = seg == 8 ? Tipo::INT : seg == 9 ? Tipo::FLOAT : Tipo::STRING;
        mem.constante(valor, t);                    // mismo orden = misma direccion
    }

    in >> etiqueta >> n;
    for (int i = 0; i < n; i++) {
        std::string nombre;
        int k;
        in >> nombre;
        dir.agregar(nombre, Tipo::VOID);            // a la VM no le importa el tipo
        Funcion& f = dir.buscar(nombre);
        in >> f.inicio >> f.tam.localInt >> f.tam.localFloat
           >> f.tam.tempInt >> f.tam.tempFloat >> f.tam.tempBool >> k;
        for (int j = 0; j < k; j++) {
            int d;
            in >> d;
            f.dirParametros.push_back(d);
        }
    }

    in >> etiqueta >> n;
    for (int i = 0; i < n; i++) {
        Cuadruplo q;
        in >> q.op >> q.izq >> q.der >> q.res;
        fila.enqueue(q);
    }
    if (!in) throw std::runtime_error("archivo .obj incompleto: " + ruta);
    return programa;
}
