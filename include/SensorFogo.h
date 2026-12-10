/**
 * @file SensorFogo.h
 * @brief Declaração da classe SensorFogo.
 */
#ifndef SENSORFOGO_H
#define SENSORFOGO_H
#include "Sensor.h"

/**
 * @brief Sensor de fogo. O valor é 1 (fogo detetado) ou 0 (sem fogo).
 *
 * Quando entra em alerta, a fábrica reage como no fumo: desliga todos
 * os motores e mostra o vídeo das saídas.
 */
class SensorFogo : public Sensor {
public:
    /**
     * @brief Cria um sensor de fogo.
     * @param id Identificador único do sensor.
     * @param marca Marca do sensor.
     * @param pos Posição (x, y) na fábrica.
     * @param prob Probabilidade de avaria em cada leitura, em %.
     * @param valor_aviso Valor a partir do qual entra em alerta (normalmente 1).
     * @param valor_atual Leitura inicial.
     */
    SensorFogo(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual);
    /// @brief Etiqueta XML do tipo.
    /// @return "SFOGO".
    string Get_Tipo() const override;
    /// @brief Escreve "[Fogo]" seguido dos dados do sensor.
    /// @param f Stream de saída.
    void Mostrar(ostream &f) const override;
    /// @brief Faz uma leitura: pode avariar; senão deteta fogo, em média, 1 vez em 500.
    void Run() override;
};

#endif