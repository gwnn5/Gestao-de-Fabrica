/**
 * @file SensorFumo.h
 * @brief Declaração da classe SensorFumo.
 */
#ifndef SENSORFUMO_H
#define SENSORFUMO_H
#include "Sensor.h"

/**
 * @brief Sensor de fumo. O valor é 1 (fumo detetado) ou 0 (sem fumo).
 *
 * Quando entra em alerta, a fábrica desliga todos os motores e mostra o
 * vídeo das zonas de saída (Fabrica::Aviso_Fumo).
 */
class SensorFumo : public Sensor {
public:
    /**
     * @brief Cria um sensor de fumo.
     * @param id Identificador único do sensor.
     * @param marca Marca do sensor.
     * @param pos Posição (x, y) na fábrica.
     * @param prob Probabilidade de avaria em cada leitura, em %.
     * @param valor_aviso Valor a partir do qual entra em alerta (normalmente 1).
     * @param valor_atual Leitura inicial.
     */
    SensorFumo(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual);
    /// @brief Etiqueta XML do tipo.
    /// @return "SFUMO".
    string Get_Tipo() const override;
    /// @brief Escreve "[Fumo]" seguido dos dados do sensor.
    /// @param f Stream de saída.
    void Mostrar(ostream &f) const override;
    /// @brief Faz uma leitura: pode avariar; senão deteta fumo, em média, 1 vez em 500.
    void Run() override;
};

#endif