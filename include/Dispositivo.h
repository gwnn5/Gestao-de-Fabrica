/**
 * @file Dispositivo.h
 * @brief Declaração da classe Dispositivo, base de motores e sensores.
 */
#ifndef DISPOSITIVO_H
#define DISPOSITIVO_H

#include "uteis.h"
class Fabrica;

/**
 * @brief Classe base de tudo o que está instalado na fábrica (motores e sensores).
 *
 * Guarda os dados comuns a todos os dispositivos (ID, marca, posição,
 * probabilidade de avaria e estatísticas), para não os repetir em Motor
 * e em Sensor.
 */
class Dispositivo
{
    public:
        /**
         * @brief Construtor por omissão: tudo a zero e sem fábrica.
         */
        Dispositivo();
        /**
         * @brief Construtor chamado pelas subclasses na lista de inicialização.
         * @param id Identificador único do dispositivo.
         * @param marca Marca do dispositivo.
         * @param p Posição (x, y) na fábrica.
         * @param prob Probabilidade de avaria em cada ciclo, em %.
         */
        Dispositivo(int id, string marca, Posicao p, float prob);
        /**
         * @brief Destrutor virtual, para que um delete através de um ponteiro
         *        da base chame o destrutor certo.
         */
        virtual ~Dispositivo();

        /**
         * @brief Liga o dispositivo à fábrica que o gere (chamado por Fabrica::Add).
         * @param _F Fábrica a que o dispositivo passa a pertencer.
         */
        void Atribuir_Fabrica(Fabrica *_F) { Fab = _F; }
        /**
         * @brief Escreve ID, marca e posição; as subclasses acrescentam os seus dados.
         * @param f Stream de saída (ex.: cout ou um ficheiro).
         */
        virtual void Mostrar(ostream &f) const;

        /// @brief Devolve o identificador do dispositivo.
        /// @return ID único (motores e sensores partilham a mesma numeração).
        int Get_Id() const { return Id; }
        /// @brief Devolve a marca do dispositivo.
        /// @return Marca, tal como veio do XML.
        string Get_Marca() const { return Marca; }
        /// @brief Devolve a posição do dispositivo na fábrica.
        /// @return Coordenadas (x, y).
        Posicao Get_Pos() const { return pos; }
        /// @brief Devolve a probabilidade de avaria.
        /// @return Probabilidade de avaria em cada ciclo, em %.
        float Get_Prob() const { return Prob_avaria; }
        /// @brief Devolve quantas vezes o dispositivo já avariou.
        /// @return Número de avarias (usado no Ranking_Dos_Fracos).
        int Get_Avarias() const { return Avarias; }
        /// @brief Devolve as horas que o dispositivo já trabalhou.
        /// @return Horas em funcionamento (usado no Ranking_Dos_Mais_Trabalhadores).
        int Get_Horas_Trabalhadas() const { return Horas_Trabalhadas; }

    protected:
        int Id;                  ///< Identificador único do dispositivo.
        string Marca;            ///< Marca do dispositivo.
        float Prob_avaria;       ///< Probabilidade de avaria em cada ciclo, em %.
        Fabrica *Fab;            ///< Fábrica a que pertence (nullptr até ao Add).
        Posicao pos;             ///< Posição (x, y) na fábrica.

        int Avarias;             ///< Número de avarias, usado nos rankings.
        int Horas_Trabalhadas;   ///< Horas em funcionamento, usado nos rankings.

    private:
};

#endif // DISPOSITIVO_H
