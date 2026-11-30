/* ============================================================
   babyduck.y  -  Parser
   Indice:
     1. Variables globales del compilador
     2. Funciones de apoyo
     3. Tokens
     4. Gramatica (en el orden en que se lee un programa):
          programa -> vars -> funciones -> body/estatutos
          -> assign, if, while, print, read, return
          -> llamadas a funcion -> expresiones
     5. main (compilar + guardar .obj + ejecutar, o -vm para ejecutar un .obj)
   Los puntos neuralgicos estan marcados como  // PN
   (numerados PN1, PN2... cuando una regla tiene varios)
   ============================================================ */

/* El %union usa "Tipo", asi que parser.hpp necesita este include */
%code requires {
#include "DirFunciones.hpp"
}

%{
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include "DirFunciones.hpp"
#include "Cuadruplos.hpp"
#include "MaquinaVirtual.hpp"
#include "Objeto.hpp"

int yylex();
void yyerror(const char* s);
extern int yylineno;
extern FILE* yyin;
extern int errores_lexicos;

/* ------------------------------------------------------------
   1. Variables globales del compilador
   ------------------------------------------------------------ */
DirFunciones dir;                         // funciones y sus tablas de variables
std::string programaNombre;               // nombre del programa (scope global)
std::string funcActual;                   // scope en el que se esta compilando
std::vector<std::string> idsPendientes;   // ids de "a, b, c : int;" mientras llega el tipo

GeneradorCuadruplos gen;                  // pilas, fila de cuadruplos y memoria virtual
CuboSemantico cubo;                       // tipo resultante de cada operacion

// Llamadas abiertas. Son pilas porque puede haber f(g(x), y)
structures::Stack<std::string> pLlamadas;   // nombre de la funcion llamada
structures::Stack<int>         pArgs;       // argumentos que lleva

/* ------------------------------------------------------------
   2. Funciones de apoyo
   ------------------------------------------------------------ */

// Imprime el error con el numero de linea (despues va YYABORT)
void errorSemantico(const std::string& msg) {
    std::cerr << "Error semantico en linea " << yylineno << ": " << msg << "\n";
}

// Busca la variable en la funcion actual; si no esta, en las globales; si tampoco, regresa nullptr
const Variable* buscarVariable(const std::string& nombre) {
    const Variable* v = dir.buscar(funcActual).tabla.buscar(nombre);       // tabla de la funcion
    if (v == nullptr) v = dir.buscar(programaNombre).tabla.buscar(nombre); // tabla global
    return v;                                                              // nullptr = no existe
}

// Regresa GLOBAL si estamos en main; si no, LOCAL
Segmento segmentoActual() {
    return funcActual == programaNombre ? Segmento::GLOBAL : Segmento::LOCAL;
}

// Mete la direccion a pOperandos y su tipo a pTipos
void meterOperando(int dir, Tipo tipo) {
    gen.pOperandos.push(dir);
    gen.pTipos.push(tipo);
}

// Saca y tira el operando de arriba (y su tipo)
void sacarOperando() {
    gen.pOperandos.pop();
    gen.pTipos.pop();
}

// Da direccion a la constante y la mete a la pila; si ya no caben, error
bool meterConstante(const std::string& valor, Tipo tipo) {
    int dir = gen.mem.constante(valor, tipo);   // si ya existia, reusa su direccion
    if (dir < 0) { errorSemantico("demasiadas constantes"); return false; }
    meterOperando(dir, tipo);
    return true;
}

// Saca la condicion; si no es bool, error; si si, genera (GOTOF, cond, , ___) y guarda su numero en pSaltos
bool generarGotoF() {
    int cond = gen.pOperandos.pop();          // direccion de la condicion
    Tipo t = gen.pTipos.pop();
    if (t != Tipo::BOOL) {                    // solo > < != dan bool
        errorSemantico(std::string("la condicion debe ser bool, no ") + nombreTipo(t));
        return false;
    }
    gen.generar("GOTOF", cond, VACIO, VACIO); // destino vacio por ahora
    gen.pSaltos.push(gen.siguiente() - 1);    // numero del GOTOF recien generado
    return true;
}

// Si arriba de pOperadores esta op1, op2 u op3: saca el signo y 2 operandos,
// pregunta al cubo, genera el cuadruplo y mete el temporal; si no, no hace nada.
// Si el cubo da ERROR, regresa false
bool resolverSi(const std::string& op1, const std::string& op2,
                const std::string& op3 = "") {
    if (gen.pOperadores.isEmpty()) return true;
    std::string op = gen.pOperadores.peek();
    if (op != op1 && op != op2 && op != op3) return true;   // no es de este nivel
    gen.pOperadores.pop();

    // sale primero el derecho (fue el ultimo en entrar)
    int der = gen.pOperandos.pop();  Tipo tDer = gen.pTipos.pop();
    int izq = gen.pOperandos.pop();  Tipo tIzq = gen.pTipos.pop();

    Tipo tRes = cubo.resultado(tIzq, tDer, textoAOp(op));
    if (tRes == Tipo::ERROR) {
        errorSemantico("tipos incompatibles: " + std::string(nombreTipo(tIzq)) + " "
                       + op + " " + nombreTipo(tDer));
        return false;
    }
    int temp = gen.nuevoTemporal(tRes);       // 5000 / 6000 / 7000 segun el tipo
    if (temp < 0) { errorSemantico("demasiados temporales"); return false; }
    gen.generar(op, izq, der, temp);          // (op, izq, der, temp)
    meterOperando(temp, tRes);                // el resultado sigue en la expresion
    return true;
}
%}

/* ------------------------------------------------------------
   3. Tokens
   ------------------------------------------------------------ */
%union {
    char* texto;   // texto de ID y constantes (viene del scanner)
    Tipo  tipo;    // lo que regresan type y typef
}

%token PROGRAM MAIN END VAR INT FLOAT VOID IF ELSE WHILE DO PRINT READ RETURN
%token NE
%token <texto> ID CTE_INT CTE_FLOAT CTE_STRING
%type  <tipo>  type typef

%%

/* ------------------------------------------------------------
   4. Gramatica
   ------------------------------------------------------------ */

/* ===== Programa ===== */
programa : PROGRAM ID
             {   // PN1: alta del programa en el directorio y GOTO a main
                 programaNombre = $2;
                 funcActual = $2;
                 dir.agregar($2, Tipo::VOID);
                 free($2);
                 gen.generar("GOTO", VACIO, VACIO, VACIO);   // cuadruplo 1: salto a main
             }
           ';' vars funcs MAIN
             {   // PN2: inicio de main
                 gen.rellenar(1, gen.siguiente());           // el GOTO del cuadruplo 1 llega aqui
                 gen.mem.reiniciarLocales();
                 dir.buscar(programaNombre).inicio = gen.siguiente();
             }
           body END
             {   // PN3: fin del programa
                 gen.generar("END", VACIO, VACIO, VACIO);
                 // temporales que necesita main al ejecutarse
                 Tamano& t = dir.buscar(programaNombre).tam;
                 t.tempInt   = gen.mem.usadas(Segmento::TEMPORAL, Tipo::INT);
                 t.tempFloat = gen.mem.usadas(Segmento::TEMPORAL, Tipo::FLOAT);
                 t.tempBool  = gen.mem.usadas(Segmento::TEMPORAL, Tipo::BOOL);
             }
         ;

/* ===== Declaracion de variables ===== */
vars : VAR variables
     | %empty
     ;

variables : decl variables
          | decl
          ;

decl : ids ':' type ';'
       {   // PN: ya se sabe el tipo; cada id va a la tabla con su direccion
           for (const std::string& nombre : idsPendientes) {
               if (dir.buscar(funcActual).tabla.existe(nombre)) {
                   errorSemantico("variable doblemente declarada: " + nombre);
                   YYABORT;
               }
               int d = gen.mem.pedir(segmentoActual(), $3);   // 1000.. global, 3000.. local
               if (d < 0) { errorSemantico("demasiadas variables"); YYABORT; }
               dir.buscar(funcActual).tabla.agregar(nombre, $3, d);
           }
           idsPendientes.clear();
       }
     ;

// PN: se juntan los nombres hasta que llegue el tipo
ids : ID { idsPendientes.push_back($1); free($1); } ',' ids
    | ID { idsPendientes.push_back($1); free($1); }
    ;

type : INT   { $$ = Tipo::INT; }
     | FLOAT { $$ = Tipo::FLOAT; }
     ;

/* ===== Declaracion de funciones ===== */
funcs : func funcs
      | %empty
      ;

func : typef ID
         {   // PN1: alta de la funcion y cambio a su scope
             if (!dir.agregar($2, $1)) {
                 errorSemantico(std::string("funcion doblemente declarada: ") + $2);
                 free($2);
                 YYABORT;
             }
             funcActual = $2;                     // lo que se declare ahora es de la funcion
             gen.mem.reiniciarLocales();          // locales desde 3000, temporales desde 5000
             if ($1 != Tipo::VOID) {
                 // variable global donde la funcion deja su resultado
                 int d = gen.mem.pedir(Segmento::GLOBAL, $1);
                 if (d < 0) { errorSemantico("demasiadas variables"); free($2); YYABORT; }
                 dir.buscar($2).dirRetorno = d;
             }
             free($2);
         }
       '(' parametro ')' '[' vars
         {   // PN2: aqui empieza el codigo de la funcion (ERA y GOSUB apuntan aqui)
             dir.buscar(funcActual).inicio = gen.siguiente();
         }
       body ']' ';'
         {   // PN3: fin de la funcion
             gen.generar("ENDFUNC", VACIO, VACIO, VACIO);
             // cuanta memoria pide la funcion en cada llamada (lo usa ERA)
             Tamano& t = dir.buscar(funcActual).tam;
             t.localInt   = gen.mem.usadas(Segmento::LOCAL, Tipo::INT);
             t.localFloat = gen.mem.usadas(Segmento::LOCAL, Tipo::FLOAT);
             t.tempInt    = gen.mem.usadas(Segmento::TEMPORAL, Tipo::INT);
             t.tempFloat  = gen.mem.usadas(Segmento::TEMPORAL, Tipo::FLOAT);
             t.tempBool   = gen.mem.usadas(Segmento::TEMPORAL, Tipo::BOOL);
             funcActual = programaNombre;                        // de vuelta al global
         }
     ;

typef : VOID { $$ = Tipo::VOID; }
      | type { $$ = $1; }
      ;

parametro : lista_parametro
          | %empty
          ;

lista_parametro : param ',' lista_parametro
                | param
                ;

param : ID ':' type
        {   // PN: el parametro es una variable local y tambien parte de la firma
            Funcion& f = dir.buscar(funcActual);
            if (f.tabla.existe($1)) {
                errorSemantico(std::string("parametro repetido: ") + $1);
                free($1);
                YYABORT;
            }
            int d = gen.mem.pedir(Segmento::LOCAL, $3);
            if (d < 0) { errorSemantico("demasiadas variables"); free($1); YYABORT; }
            f.tabla.agregar($1, $3, d);
            f.parametros.push_back($3);       // firma: tipos en orden
            f.dirParametros.push_back(d);     // donde PARAM copia cada argumento
            free($1);
        }
      ;

/* ===== Cuerpo y estatutos ===== */
body : '{' statements '}'
     ;

statements : statement statements
           | %empty
           ;

statement : assign
          | condition
          | cycle
          | print
          | read
          | return
          | f_call ';' { sacarOperando(); }   // PN: llamada suelta, su valor no se usa
          | '[' statements ']'
          ;

/* ===== Asignacion  (x = expresion;) ===== */
assign : ID '='
           {   // PN1: la variable debe existir; entra a la pila junto con "="
               const Variable* v = buscarVariable($1);
               if (v == nullptr) {
                   errorSemantico(std::string("variable no declarada: ") + $1);
                   free($1);
                   YYABORT;
               }
               meterOperando(v->dir, v->tipo);
               gen.pOperadores.push("=");
           }
         expresion ';'
           {   // PN2: la expresion ya esta resuelta arriba de la pila
               gen.pOperadores.pop();                                         // quita "="
               int valor = gen.pOperandos.pop();  Tipo tValor = gen.pTipos.pop();   // lado derecho
               int var   = gen.pOperandos.pop();  Tipo tVar   = gen.pTipos.pop();   // la variable
               if (cubo.resultado(tVar, tValor, Op::ASIG) == Tipo::ERROR) {
                   errorSemantico("no se puede asignar " + std::string(nombreTipo(tValor))
                                  + " a " + $1 + " (" + nombreTipo(tVar) + ")");
                   free($1);
                   YYABORT;
               }
               gen.generar("=", valor, VACIO, var);
               free($1);
           }
       ;

/* ===== If / else ===== */
condition : cond_inicio statement ';'
              {   // PN2: if sin else; el GOTOF salta aqui
                  gen.rellenar(gen.pSaltos.pop(), gen.siguiente());
              }
          | cond_inicio statement ELSE
              {   // PN3: fin del bloque verdadero
                  gen.generar("GOTO", VACIO, VACIO, VACIO);   // brincar el else
                  int falso = gen.pSaltos.pop();
                  gen.pSaltos.push(gen.siguiente() - 1);
                  gen.rellenar(falso, gen.siguiente());        // GOTOF -> inicio del else
              }
            statement ';'
              {   // PN4: fin del else; el GOTO salta aqui
                  gen.rellenar(gen.pSaltos.pop(), gen.siguiente());
              }
          ;

// Inicio comun de los dos if (evita un conflicto en Bison)
cond_inicio : IF '(' expresion ')'
                {   // PN1: condicion lista -> GOTOF pendiente
                    if (!generarGotoF()) YYABORT;
                }
            ;

/* ===== While ===== */
cycle : WHILE
          {   // PN1: recordar donde empieza la condicion
              gen.pSaltos.push(gen.siguiente());
          }
        '(' expresion ')'
          {   // PN2: condicion lista -> GOTOF pendiente
              if (!generarGotoF()) YYABORT;
          }
        DO statement ';'
          {   // PN3: fin del cuerpo
              int falso   = gen.pSaltos.pop();          // el GOTOF (entro al ultimo)
              int regreso = gen.pSaltos.pop();          // inicio de la condicion
              gen.generar("GOTO", VACIO, VACIO, regreso);   // volver a evaluar
              gen.rellenar(falso, gen.siguiente());          // GOTOF -> salida
          }
      ;

/* ===== Print ===== */
print : PRINT '(' print_list ')' ';'
          {   // PN: fin del print, (print, , , ) = salto de linea
              gen.generar("print", VACIO, VACIO, VACIO);
          }
      ;

print_list : elemento ',' print_list
           | elemento
           ;

elemento : expresion
             {   // PN: imprimir el resultado de la expresion
                 int valor = gen.pOperandos.pop();
                 if (gen.pTipos.pop() == Tipo::VOID) {
                     errorSemantico("una funcion void no regresa valor para imprimir");
                     YYABORT;
                 }
                 gen.generar("print", valor, VACIO, VACIO);
             }
         | CTE_STRING
             {   // PN: imprimir un letrero (constante 10000..)
                 int d = gen.mem.constante($1, Tipo::STRING);
                 free($1);
                 if (d < 0) { errorSemantico("demasiadas constantes"); YYABORT; }
                 gen.generar("print", d, VACIO, VACIO);
             }
         ;

/* ===== Read ===== */
read : READ '(' ID ')' ';'
       {   // PN: la variable debe existir; (read, , , var)
           const Variable* v = buscarVariable($3);
           if (v == nullptr) {
               errorSemantico(std::string("variable no declarada: ") + $3);
               free($3);
               YYABORT;
           }
           gen.generar("read", VACIO, VACIO, v->dir);
           free($3);
       }
     ;

/* ===== Return ===== */
return : RETURN expresion ';'
           {   // PN: el valor va a la global de la funcion y la funcion termina
               Funcion& f = dir.buscar(funcActual);
               int valor = gen.pOperandos.pop();  Tipo t = gen.pTipos.pop();
               if (f.retorno == Tipo::VOID) {
                   errorSemantico("return en " + f.nombre + ", que no regresa valor");
                   YYABORT;
               }
               if (cubo.resultado(f.retorno, t, Op::ASIG) == Tipo::ERROR) {
                   errorSemantico("la funcion " + f.nombre + " regresa " + nombreTipo(f.retorno)
                                  + ", no " + nombreTipo(t));
                   YYABORT;
               }
               gen.generar("RETURN", valor, VACIO, f.dirRetorno);
           }
       ;

/* ===== Llamada a funcion  (ERA, PARAM..., GOSUB) =====
   No lleva ';' porque tambien se usa dentro de expresiones */
f_call : ID
           {   // PN1: la funcion debe existir; ERA y contador de argumentos en 0
               if (!dir.existe($1)) {
                   errorSemantico(std::string("funcion no declarada: ") + $1);
                   free($1);
                   YYABORT;
               }
               gen.pOperadores.push("(");    // los argumentos no se mezclan con lo de afuera
               gen.generar("ERA", VACIO, VACIO, dir.buscar($1).inicio);
               pLlamadas.push($1);
               pArgs.push(0);
           }
         '(' llamada_f ')'
           {   // PN3: revisar cuantos argumentos llegaron, GOSUB y tomar el resultado
               gen.pOperadores.pop();                 // quita el "(" de PN1
               Funcion& f = dir.buscar($1);
               int k = pArgs.pop();
               pLlamadas.pop();
               if (k != (int)f.parametros.size()) {
                   errorSemantico("la funcion " + f.nombre + " espera "
                                  + std::to_string(f.parametros.size()) + " argumentos y recibio "
                                  + std::to_string(k));
                   free($1);
                   YYABORT;
               }
               gen.generar("GOSUB", VACIO, VACIO, f.inicio);
               if (f.retorno == Tipo::VOID) {
                   meterOperando(VACIO, Tipo::VOID);
               } else {
                   // el resultado se copia a un temporal antes de otra llamada
                   int temp = gen.nuevoTemporal(f.retorno);
                   if (temp < 0) { errorSemantico("demasiados temporales"); free($1); YYABORT; }
                   gen.generar("=", f.dirRetorno, VACIO, temp);
                   meterOperando(temp, f.retorno);
               }
               free($1);
           }
       ;

llamada_f : funcion
          | %empty
          ;

funcion : argumento ',' funcion
        | argumento
        ;

argumento : expresion
              {   // PN2: cada argumento se revisa contra su parametro y genera PARAM
                  Funcion& f = dir.buscar(pLlamadas.peek());
                  int k = pArgs.pop() + 1;            // este es el argumento k (desde 1)
                  pArgs.push(k);
                  int valor = gen.pOperandos.pop();  Tipo t = gen.pTipos.pop();
                  if (k > (int)f.parametros.size()) {
                      errorSemantico("demasiados argumentos para " + f.nombre);
                      YYABORT;
                  }
                  Tipo tParam = f.parametros[k - 1];
                  if (cubo.resultado(tParam, t, Op::ASIG) == Tipo::ERROR) {
                      errorSemantico("el argumento " + std::to_string(k) + " de " + f.nombre
                                     + " debe ser " + nombreTipo(tParam) + ", no " + nombreTipo(t));
                      YYABORT;
                  }
                  gen.generar("PARAM", valor, VACIO, k);
              }
          ;

/* ===== Expresiones =====
   De menor a mayor prioridad:
     expresion (> < !=)  ->  exp (+ -)  ->  termino (* /)  ->  factor
   En cada operador hay 2 PN:
     PN1 despues del signo: meterlo a pOperadores
     PN2 despues del lado derecho: resolverSi genera el cuadruplo */
expresion : exp
          | exp '>' { gen.pOperadores.push(">"); }   // PN1
                exp { if (!resolverSi(">", "<", "!=")) YYABORT; }   // PN2
          | exp '<' { gen.pOperadores.push("<"); }   // PN1
                exp { if (!resolverSi(">", "<", "!=")) YYABORT; }   // PN2
          | exp NE  { gen.pOperadores.push("!="); }   // PN1
                exp { if (!resolverSi(">", "<", "!=")) YYABORT; }   // PN2
          ;

exp : exp '+' { gen.pOperadores.push("+"); }   // PN1
          termino { if (!resolverSi("+", "-")) YYABORT; }   // PN2
    | exp '-' { gen.pOperadores.push("-"); }   // PN1
          termino { if (!resolverSi("+", "-")) YYABORT; }   // PN2
    | termino
    ;

termino : termino '*' { gen.pOperadores.push("*"); }   // PN1
              factor { if (!resolverSi("*", "/")) YYABORT; }   // PN2
        | termino '/' { gen.pOperadores.push("/"); }   // PN1
              factor { if (!resolverSi("*", "/")) YYABORT; }   // PN2
        | factor
        ;

factor : '(' { gen.pOperadores.push("("); }      // PN1: lo de adentro se resuelve aparte
         expresion ')' { gen.pOperadores.pop(); }  // PN2: quitar el "("
       | variable
       | cte
       | f_call
       | '+' variable
       | '+' cte
       | '-' variable
           {   // PN: -a se genera como 0 - a
               int a = gen.pOperandos.pop();  Tipo t = gen.pTipos.pop();
               int cero = gen.mem.constante("0", Tipo::INT);
               int temp = gen.nuevoTemporal(t);
               if (cero < 0 || temp < 0) { errorSemantico("sin direcciones libres"); YYABORT; }
               gen.generar("-", cero, a, temp);
               meterOperando(temp, t);
           }
       | '-' CTE_INT                               // PN: la constante se guarda ya negativa
           {   bool ok = meterConstante("-" + std::string($2), Tipo::INT);   free($2);
               if (!ok) YYABORT; }
       | '-' CTE_FLOAT
           {   bool ok = meterConstante("-" + std::string($2), Tipo::FLOAT); free($2);
               if (!ok) YYABORT; }
       ;

variable : ID
           {   // PN: la variable debe existir; entra su direccion y su tipo
               const Variable* v = buscarVariable($1);
               if (v == nullptr) {
                   errorSemantico(std::string("variable no declarada: ") + $1);
                   free($1);
                   YYABORT;
               }
               meterOperando(v->dir, v->tipo);
               free($1);
           }
         ;

// PN: la constante entra a la pila con su direccion
cte : CTE_INT   { bool ok = meterConstante($1, Tipo::INT);   free($1); if (!ok) YYABORT; }
    | CTE_FLOAT { bool ok = meterConstante($1, Tipo::FLOAT); free($1); if (!ok) YYABORT; }
    ;

%%

/* ------------------------------------------------------------
   5. main: compilar, guardar el .obj y ejecutar
   ------------------------------------------------------------ */
// Bison la llama si hay error de sintaxis
void yyerror(const char* s) {
    std::cerr << "Error de sintaxis en linea " << yylineno << ": " << s << "\n";
}

// Compila el archivo; si hay error regresa 1; si no, imprime la fila y la ejecuta (con -c no ejecuta)
int main(int argc, char* argv[]) {
    // -vm archivo.obj: solo ejecutar un codigo objeto ya generado (sin compilar)
    if (argc > 2 && std::strcmp(argv[1], "-vm") == 0) {
        try {
            programaNombre = cargarObj(argv[2], gen.fila, dir, gen.mem);
            std::cout << "--- Ejecucion ---\n";
            MaquinaVirtual vm(gen.fila, dir, gen.mem, dir.buscar(programaNombre));
            vm.ejecutar();
        } catch (const std::exception& e) {
            std::cerr << "Error de ejecucion: " << e.what() << "\n";
            return 3;
        }
        return 0;
    }

    if (argc > 1) yyin = std::fopen(argv[1], "r");
    if (!yyin) { std::cerr << "No se pudo abrir el archivo\n"; return 2; }
    if (yyparse() != 0 || errores_lexicos != 0) return 1;   // compila todo; 1 = error

    // -t: imprimir tablas    -c: solo compilar
    bool tablas = false, soloCompilar = false;
    for (int i = 2; i < argc; i++) {
        if (std::strcmp(argv[i], "-t") == 0) tablas = true;
        if (std::strcmp(argv[i], "-c") == 0) soloCompilar = true;
    }
    std::cout << "Programa aceptado\n";
    if (tablas) dir.imprimir();
    gen.mem.imprimirConstantes();
    gen.imprimir();

    // Codigo objeto: prog.txt -> prog.obj (en la carpeta desde donde se corre)
    std::string obj = nombreObj(argv[1]);
    if (guardarObj(obj, gen.fila, dir, gen.mem, programaNombre))
        std::cout << "\nCodigo objeto: " << obj << "\n";
    if (soloCompilar) return 0;

    // Ejecutar los cuadruplos
    std::cout << "\n--- Ejecucion ---\n";
    try {
        MaquinaVirtual vm(gen.fila, dir, gen.mem, dir.buscar(programaNombre));
        vm.ejecutar();
    } catch (const std::exception& e) {
        std::cerr << "Error de ejecucion: " << e.what() << "\n";
        return 3;                                    // error al ejecutar
    }
    return 0;
}
