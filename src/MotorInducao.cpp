/**
 * @file MotorInducao.cpp
 * @brief Implementação da classe MotorInducao.
 */
#include "MotorInducao.h"

MotorInducao::MotorInducao(int id, string marca, Posicao p, float consumo, int t_aviso, int t_paragem, float prob)
    : Motor(id, marca, p, consumo, t_aviso, t_paragem, prob)
{
}

MotorInducao::~MotorInducao()
{
}

void MotorInducao::Start() {
    if (Estado == AVARIADO) return;
    Estado = START;
}

// O motor de inducao tem aquecimento intermedio (3 a 6 graus por hora)
void MotorInducao::Run() {
    Executar_Ciclo(3, 6);
}

void MotorInducao::Stop() {
    if (Estado == AVARIADO) return;
    Estado = STOP;
}

// Reiniciar = parar e voltar a arrancar
void MotorInducao::Restart()
{
    if (Estado == AVARIADO) return;
    Stop();
    Start();
}

bool MotorInducao::Estou_Quente()
{
    return Valor_Temp_Atual >= Temp_Aviso;
}

string MotorInducao::Get_Tipo() const { return "MINDUCAO"; }