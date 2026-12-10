/**
 * @file MotorInducao.h
 * @brief Declaração da classe MotorInducao.
 */
#ifndef MOTORINDUCAO_H
#define MOTORINDUCAO_H

#include "Motor.h"

/**
 * @brief Motor de indução.
 *
 * Implementa as mudanças de estado e identifica-se no XML como MINDUCAO.
 * Tem um aquecimento intermédio (3 a 6 graus por hora).
 */
class MotorInducao : public Motor
{
      public:
        /**
         * @brief Cria um motor de indução (parado e a 20°).
         * @param id Identificador único do motor.
         * @param marca Marca do motor.
         * @param p Posição (x, y) na fábrica.
         * @param consumo Consumo por hora de funcionamento.
         * @param t_aviso Temperatura de aviso (início do AMARELO).
         * @param t_paragem Temperatura de paragem (início do VERMELHO).
         * @param prob Probabilidade de avaria em cada hora, em %.
         */
        MotorInducao(int id, string marca, Posicao p, float consumo, int t_aviso, int t_paragem, float prob);
        /// @brief Destrutor.
        virtual ~MotorInducao();

        /// @brief Trabalha uma hora: pode avariar e aquece 3 a 6 graus.
        void Run() override;
        /// @brief Põe o motor em START (exceto se estiver avariado).
        void Start() override;
        /// @brief Reinicia o motor: Stop seguido de Start (exceto se estiver avariado).
        void Restart() override;
        /// @brief Põe o motor em STOP (um motor avariado continua AVARIADO).
        void Stop() override;
        /// @brief Indica se o motor atingiu a temperatura de aviso.
        /// @return true se a temperatura atual for maior ou igual a Temp_Aviso.
        bool Estou_Quente() override;
        /// @brief Etiqueta XML do tipo.
        /// @return "MINDUCAO".
        string Get_Tipo() const override;
};

#endif // MOTORINDUCAO_H
