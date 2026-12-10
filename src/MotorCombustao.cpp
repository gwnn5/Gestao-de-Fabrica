/**
 * @file MotorCombustao.cpp
 * @brief Implementação da classe MotorCombustao.
 */
#include "MotorCombustao.h"

MotorCombustao::MotorCombustao(int id, string marca, Posicao p, float consumo, int t_aviso, int t_paragem, float prob)
    : Motor(id, marca, p, consumo, t_aviso, t_paragem, prob) {}

MotorCombustao::~MotorCombustao()
{
}

void MotorCombustao::Start() {
    // Um motor avariado so volta a funcionar apos manutencao
    if (Estado == AVARIADO) return;
    Estado = START;
}

// O motor de combustao aquece mais depressa (6 a 10 graus por hora)
void MotorCombustao::Run() {
    Executar_Ciclo(6, 10);
}

void MotorCombustao::Stop() {
    // Mantem o estado AVARIADO para nao perder a indicacao de reparacao
    if (Estado == AVARIADO) return;
    Estado = STOP;
}

// O motor de combustao volta logo a arrancar, sem passar por STOP
void MotorCombustao::Restart() {
    if (Estado == AVARIADO) return;
    Estado = START;
}

bool MotorCombustao::Estou_Quente() {
    return Valor_Temp_Atual >= Temp_Aviso;
}

string MotorCombustao::Get_Tipo() const { return "MCOMBUSTAO"; }