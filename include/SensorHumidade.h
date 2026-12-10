/**
 * @file SensorHumidade.h
 * @brief Declaração da classe SensorHumidade.
 */
#ifndef SENSORHUMIDADE_H
#define SENSORHUMIDADE_H

#include "Sensor.h"

/**
 * @brief Sensor de humidade. No XML o valor aparece em percentagem (ex.: "85%").
 *
 * Quando entra em alerta, a fábrica desliga os motores que estão na
 * vizinhança do sensor (Fabrica::Aviso_Humidade).
 */
class SensorHumidade : public Sensor {
public:
    /**
     * @brief Cria um sensor de humidade.
     * @param id Identificador único do sensor.
     * @param marca Marca do sensor.
     * @param p Posição (x, y) na fábrica.
     * @param prob Probabilidade de avaria em cada leitura, em %.
     * @param valor_aviso Humidade (%) a partir da qual entra em alerta.
     * @param valor_atual Leitura inicial, em %.
     */
    SensorHumidade(int id, string marca, Posicao p, float prob, float valor_aviso, float valor_atual);
    /// @brief Etiqueta XML do tipo.
    /// @return "SHUMIDADE".
    string Get_Tipo() const override;
    /// @brief Leitura em texto, com o símbolo de percentagem.
    /// @return Ex.: "85%", ou "AVARIA" se o sensor estiver avariado.
    string GetValorAtualString() const override;
    /// @brief Escreve "[Humidade]" seguido dos dados do sensor.
    /// @param f Stream de saída.
    void Mostrar(ostream &f) const override;
};

#endif