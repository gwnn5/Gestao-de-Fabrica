/**
 * @file SensorLuz.h
 * @brief Declaração da classe SensorLuz.
 */
#ifndef SENSORLUZ_H
#define SENSORLUZ_H
#include "Sensor.h"

/**
 * @brief Sensor de luz: emite alerta quando a luminosidade desce abaixo do valor de aviso.
 *
 * A luminosidade segue a hora do dia: ao fim da tarde escurece, o sensor entra
 * em alerta e a fábrica mostra o vídeo de bom regresso a casa.
 */
class SensorLuz : public Sensor {
private:
    int hora;   ///< Hora atual da simulação (0 a 23).

public:
    /**
     * @brief Cria um sensor de luz (considera que é meio-dia até receber a hora).
     * @param id Identificador único do sensor.
     * @param marca Marca do sensor.
     * @param pos Posição (x, y) na fábrica.
     * @param prob Probabilidade de avaria em cada leitura, em %.
     * @param valor_aviso Luminosidade abaixo da qual entra em alerta.
     * @param valor_atual Leitura inicial.
     */
    SensorLuz(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual);
    /// @brief Etiqueta XML do tipo.
    /// @return "SLUZ".
    string Get_Tipo() const override;
    /// @brief Ao contrário dos outros sensores, o alerta é quando o valor fica ABAIXO do aviso.
    /// @return true se a luminosidade for inferior ao valor de aviso (e o sensor não estiver avariado).
    bool Em_Alerta() const override;
    /// @brief Repõe uma luminosidade segura (valor de aviso + 20), para não disparar um falso alerta.
    void Reparar() override;
    /// @brief Escreve "[Luz]" seguido dos dados do sensor.
    /// @param f Stream de saída.
    void Mostrar(ostream &f) const override;
    /// @brief Guarda a hora atual da simulação.
    /// @param h Hora (0 a 23); valores fora deste intervalo são ignorados.
    void Set_Hora(int h) override;
    /// @brief Faz uma leitura: pode avariar; senão segue a luz típica da hora, com ruído de -5 a +5.
    void Run() override;
};

#endif
