#ifndef UTEIS_H_INCLUDED
#define UTEIS_H_INCLUDED

// Includes e tipos simples partilhados por todo o projeto.

#include <iostream>
#include <fstream>
#include <string>
#include <list>
#include <cstdlib>
using namespace std;

// Hora do dia (horário de abertura e de fecho da fábrica).
struct Hora {
    int horas;
    int minutos;
};

// Coordenadas (x, y): posição de um dispositivo ou dimensão da fábrica.
struct Posicao {
    int x;
    int y;
};

// Cores para a consola (códigos ANSI): a consola não escreve estas sequências,
// interpreta-as como "a partir daqui, escreve com esta cor".
// Usadas no painel do simulador e nas tabelas do Fabrica::Listar.
const char *const COR_NORMAL   = "\033[0m";
const char *const COR_NEGRITO  = "\033[1m";
const char *const COR_CINZA    = "\033[90m";
const char *const COR_VERMELHO = "\033[91m";
const char *const COR_VERDE    = "\033[92m";
const char *const COR_AMARELO  = "\033[93m";
const char *const COR_CIANO    = "\033[96m";

#endif // UTEIS_H_INCLUDED
