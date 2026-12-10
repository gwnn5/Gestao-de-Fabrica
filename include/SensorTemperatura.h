/**
 * @file SensorTemperatura.h
 * @brief Declaração da classe SensorTemperatura.
 */
#ifndef SENSORTEMPERATURA_H
#define SENSORTEMPERATURA_H
#include "Sensor.h"

/**
 * @brief Sensor de temperatura ambiente.
 *
 * Usa o comportamento comum dos sensores; quando entra em alerta, a
 * fábrica só avisa o gestor.
 */
class SensorTemperatura : public Sensor {
public:
    /**
     * @brief Cria um sensor de temperatura ambiente.
     * @param id Identificador único do sensor.
     * @param marca Marca do sensor.
     * @param pos Posição (x, y) na fábrica.
     * @param prob Probabilidade de avaria em cada leitura, em %.
     * @param valor_aviso Temperatura a partir da qual entra em alerta.
     * @param valor_atual Leitura inicial.
     */
    SensorTemperatura(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual);
    /// @brief Etiqueta XML do tipo.
    /// @return "STEMPERATURA".
    string Get_Tipo() const override;
    /// @brief Escreve "[Temperatura]" seguido dos dados do sensor.
    /// @param f Stream de saída.
    void Mostrar(ostream &f) const override;
};

#endif