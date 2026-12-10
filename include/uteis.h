/**
 * @file uteis.h
 * @brief Includes e tipos simples partilhados por todo o projeto.
 *
 * Define as estruturas Hora e Posicao e as cores ANSI usadas na consola.
 */
#ifndef UTEIS_H_INCLUDED
#define UTEIS_H_INCLUDED

#include <iostream>
#include <fstream>
#include <string>
#include <list>
#include <cstdlib>
using namespace std;

/**
 * @brief Hora do dia (horário de abertura e de fecho da fábrica).
 */
struct Hora {
    int horas;     ///< Horas (0 a 23).
    int minutos;   ///< Minutos (0 a 59).
};

/**
 * @brief Coordenadas (x, y): posição de um dispositivo ou dimensão da fábrica.
 */
struct Posicao {
    int x;   ///< Coordenada horizontal.
    int y;   ///< Coordenada vertical.
};

/**
 * @name Cores da consola
 * Códigos ANSI: a consola não escreve estas sequências, interpreta-as como
 * "a partir daqui, escreve com esta cor". Usadas no painel do simulador e
 * nas tabelas do Fabrica::Listar.
 * @{
 */
const char *const COR_NORMAL   = "\033[0m";    ///< Repõe a cor e o estilo normais.
const char *const COR_NEGRITO  = "\033[1m";    ///< Texto em negrito.
const char *const COR_CINZA    = "\033[90m";   ///< Texto cinzento (informação secundária).
const char *const COR_VERMELHO = "\033[91m";   ///< Texto vermelho (alertas graves).
const char *const COR_VERDE    = "\033[92m";   ///< Texto verde (tudo normal).
const char *const COR_AMARELO  = "\033[93m";   ///< Texto amarelo (avisos).
const char *const COR_CIANO    = "\033[96m";   ///< Texto ciano (eventos da fábrica).
/** @} */

#endif // UTEIS_H_INCLUDED
