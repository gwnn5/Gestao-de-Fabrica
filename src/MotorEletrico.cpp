/**
 * @file MotorEletrico.cpp
 * @brief Implementação da classe MotorEletrico.
 */
#include "MotorEletrico.h"

MotorEletrico::MotorEletrico(int id, string marca, Posicao p, float consumo, int t_aviso, int t_paragem, float prob)
    : Motor(id, marca, p, consumo, t_aviso, t_paragem, prob)
{
}

MotorEletrico::~MotorEletrico()
{
}

void MotorEletrico::Start() {
    if (Estado == AVARIADO) return;
    Estado = START;
}

// O motor eletrico aquece mais devagar (1 a 3 graus por hora)
void MotorEletrico::Run() {
    Executar_Ciclo(1, 3);
}

void MotorEletrico::Stop() {
    if (Estado == AVARIADO) return;
    Estado = STOP;
}

// Reiniciar = parar e voltar a arrancar
void MotorEletrico::Restart()
{
    if (Estado == AVARIADO) return;
    Stop();
    Start();
}

bool MotorEletrico::Estou_Quente()
{
    return Valor_Temp_Atual >= Temp_Aviso;
}

string MotorEletrico::Get_Tipo() const { return "MELETRICO"; }