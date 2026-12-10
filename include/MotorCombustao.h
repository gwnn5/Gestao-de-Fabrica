/**
 * @file MotorCombustao.h
 * @brief Declaração da classe MotorCombustao.
 */
#ifndef MOTORCOMBUSTAO_H
#define MOTORCOMBUSTAO_H

#include "Motor.h"

/**
 * @brief Motor de combustão.
 *
 * Implementa as mudanças de estado e identifica-se no XML como MCOMBUSTAO.
 * É o tipo que aquece mais depressa (6 a 10 graus por hora).
 */
class MotorCombustao : public Motor {
    public:
        /**
         * @brief Cria um motor de combustão (parado e a 20°).
         * @param id Identificador único do motor.
         * @param marca Marca do motor.
         * @param p Posição (x, y) na fábrica.
         * @param consumo Consumo por hora de funcionamento.
         * @param t_aviso Temperatura de aviso (início do AMARELO).
         * @param t_paragem Temperatura de paragem (início do VERMELHO).
         * @param prob Probabilidade de avaria em cada hora, em %.
         */
        MotorCombustao(int id, string marca, Posicao p, float consumo, int t_aviso, int t_paragem, float prob);
        /// @brief Destrutor.
        virtual ~MotorCombustao();
        /// @brief Trabalha uma hora: pode avariar e aquece 6 a 10 graus.
        void Run() override;
        /// @brief Põe o motor em START (exceto se estiver avariado).
        void Start() override;
        /// @brief Volta logo a START, sem passar por STOP (exceto se estiver avariado).
        void Restart() override;
        /// @brief Põe o motor em STOP (um motor avariado continua AVARIADO).
        void Stop() override;
        /// @brief Indica se o motor atingiu a temperatura de aviso.
        /// @return true se a temperatura atual for maior ou igual a Temp_Aviso.
        bool Estou_Quente() override;
        /// @brief Etiqueta XML do tipo.
        /// @return "MCOMBUSTAO".
        string Get_Tipo() const override;
};



#endif // MOTORCOMBUSTAO_H
