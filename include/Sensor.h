/**
 * @file Sensor.h
 * @brief Declaração da classe abstrata Sensor.
 */
#ifndef SENSOR_H
#define SENSOR_H

#include "uteis.h"
#include "Dispositivo.h"
#include <string>

using namespace std;

class Fabrica;

/**
 * @brief Classe abstrata de todos os sensores.
 *
 * Um sensor guarda a última leitura e o valor a partir do qual dispara
 * um aviso. Uma leitura de -1 significa que o sensor está avariado.
 * As subclasses são SensorHumidade, SensorLuz, SensorFumo, SensorFogo,
 * SensorMissil e SensorTemperatura.
 */
class Sensor : public Dispositivo {
    protected:
        float valor_aviso;   ///< A partir deste valor o sensor está em alerta.
        float valor_atual;   ///< Última leitura (-1 = avariado).

    public:
        /// @brief Devolve o valor de aviso do sensor.
        /// @return Valor a partir do qual o sensor entra em alerta.
        float Get_Aviso() const { return valor_aviso; }

        /**
         * @brief Cria um sensor.
         * @param _id Identificador único do sensor.
         * @param _marca Marca do sensor.
         * @param _pos Posição (x, y) na fábrica.
         * @param _prob_avaria Probabilidade de avaria em cada leitura, em %.
         * @param _valor_aviso Valor a partir do qual o sensor entra em alerta.
         * @param _valor_atual Leitura inicial (-1 se o sensor estiver avariado).
         */
        Sensor(int _id, string _marca, Posicao _pos, float _prob_avaria, float _valor_aviso, float _valor_atual);
        /// @brief Destrutor virtual.
        virtual ~Sensor();

        /// @brief Devolve a última leitura do sensor.
        /// @return Valor lido (-1 se o sensor estiver avariado).
        float Get_Valor() const;
        /**
         * @brief Atualiza a leitura do sensor.
         *
         * Usado na reparação durante a manutenção e para testar avisos no menu.
         * @param novo_valor Nova leitura.
         */
        void Set_Valor(float novo_valor);
        /**
         * @brief Repõe o sensor num valor normal após uma avaria (-1).
         *
         * Por omissão põe a leitura a 0.
         */
        virtual void Reparar();

        /**
         * @brief Indica se a leitura atual atingiu o valor de aviso.
         * @return true se o sensor está em alerta; false se não está ou está avariado.
         */
        virtual bool Em_Alerta() const;

        /**
         * @brief Etiqueta XML do tipo de sensor.
         * @return "SHUMIDADE", "SLUZ", "SFUMO", "SFOGO", "SMISSIL" ou "STEMPERATURA".
         */
        virtual string Get_Tipo() const = 0;

        /**
         * @brief Leitura em texto, para o XML e o HTML.
         * @return O valor lido, ou "AVARIA" se o sensor estiver avariado.
         */
        virtual string GetValorAtualString() const;

        /**
         * @brief Simula uma leitura (uma hora de funcionamento).
         *
         * O sensor pode avariar (com probabilidade Prob_avaria %) ou o valor
         * varia entre -5 e +5. Um sensor avariado não lê até à manutenção.
         */
        virtual void Run();

        /**
         * @brief Recebe a hora atual da simulação, dada pela fábrica antes de cada Run.
         *
         * Por omissão os sensores não precisam dela; o de luz redefine este
         * método para saber se é de dia ou de noite.
         */
        virtual void Set_Hora(int) {}

        /**
         * @brief Escreve os dados do sensor (tipo, leitura e valor de aviso).
         * @param f Stream de saída.
         */
        void Mostrar(ostream &f) const override;
};

#endif // SENSOR_H
