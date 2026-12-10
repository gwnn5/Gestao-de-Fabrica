/**
 * @file SensorMissil.h
 * @brief Declaração da classe SensorMissil.
 */
#ifndef SENSORMISSIL_H
#define SENSORMISSIL_H
#include "Sensor.h"

/**
 * @brief Sensor de mísseis. O valor é 1 (míssil detetado) ou 0 (zona segura).
 *
 * Quando entra em alerta, a fábrica mostra o vídeo dos abrigos, desliga-se
 * por completo e guarda o estado (Fabrica::Aviso_Missel).
 */
class SensorMissil : public Sensor {
public:
    /**
     * @brief Cria um sensor de mísseis.
     * @param id Identificador único do sensor.
     * @param marca Marca do sensor.
     * @param pos Posição (x, y) na fábrica.
     * @param prob Probabilidade de avaria em cada leitura, em %.
     * @param valor_aviso Valor a partir do qual entra em alerta (normalmente 1).
     * @param valor_atual Leitura inicial.
     */
    SensorMissil(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual);
    /// @brief Etiqueta XML do tipo.
    /// @return "SMISSIL".
    string Get_Tipo() const override;
    /// @brief Escreve "[Missil]" seguido dos dados do sensor.
    /// @param f Stream de saída.
    void Mostrar(ostream &f) const override;
    /// @brief Faz uma leitura: pode avariar; senão deteta um míssil, em média, 1 vez em 1000.
    void Run() override;
};

#endif