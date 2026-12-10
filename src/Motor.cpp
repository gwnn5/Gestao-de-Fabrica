/**
 * @file Motor.cpp
 * @brief Implementação da classe Motor (textos, setters e ciclo horário comum).
 */
#include "Motor.h"
#include <iostream>
#include <cstdlib>

// O motor começa parado e a 20°. As faixas ficam a zero até ao
// Set_Limites, que o Load chama com as faixas do tipo do motor.
Motor::Motor(int id, string marca, Posicao p,
             float consumo, int t_aviso,
             int t_paragem, float prob)
    : Dispositivo(id, marca, p, prob),
      Consumo_Hora(consumo),
      Temp_Aviso(t_aviso),
      Temp_Paragem(t_paragem),
      Estado(STOP),
      Limites{},
      Valor_Temp_Atual(20.0f),
      Horas_Dia(0)
{
    Limites.verde.minimo = 0;
    Limites.verde.maximo = (t_aviso > 0) ? (t_aviso - 1) : 0;
    Limites.amarelo.minimo = t_aviso;
    Limites.amarelo.maximo = (t_paragem > t_aviso) ? (t_paragem - 1) : t_aviso;
    Limites.vermelho.minimo = t_paragem;
    Limites.vermelho.maximo = t_paragem + 100;
}


Motor::~Motor() {}

string Motor::Estado_Para_Texto() const
{
    switch (Estado)
    {
        case STOP:     return "STOP";
        case START:    return "START";
        case RUN:      return "RUN";
        case AVARIADO: return "AVARIADO";
    }
    return "?";
}

string Motor::Classe_Para_Texto() const
{
    switch (Limites.Classificar(Valor_Temp_Atual))
    {
        case VERDE:    return "VERDE";
        case AMARELO:  return "AMARELO";
        case VERMELHO: return "VERMELHO";
    }
    return "?";
}

void Motor::Mostrar(ostream &f) const
{
    Dispositivo::Mostrar(f);   // Primeiro os dados comuns: ID, marca e posição
    f << " | Estado: " << Estado_Para_Texto()
      << " | Temp: " << Valor_Temp_Atual << " (" << Classe_Para_Texto() << ")"
      << " | Consumo/h: " << Consumo_Hora << endl;
}

void Motor::Set_Temperatura(float temp) {
    this->Valor_Temp_Atual = temp;
}

void Motor::Set_Estado(ESTADO_MOTOR novo_estado) {
    this->Estado = novo_estado;
}

void Motor::Set_Limites(LimitesTemp novos_limites) {
    this->Limites = novos_limites;
}

string Motor::GetEstadoString() const
{
    return Estado_Para_Texto();
}

string Motor::GetCorString() const
{
    return Classe_Para_Texto();
}

void Motor::Executar_Ciclo(int aquecimento_min, int aquecimento_max)
{
    // Motores parados ou avariados nao funcionam ate serem reativados ou reparados
    if (Estado == STOP || Estado == AVARIADO)
    {
        return;
    }

    // Se estava em arranque (START), passa a funcionar normalmente (RUN)
    Estado = RUN;

    // Avaria com probabilidade Prob_avaria % (suporta valores decimais, ex.: 0.5%)
    float chance_avaria = (rand() % 10000) / 100.0f;
    if (chance_avaria < Prob_avaria)
    {
        Estado = AVARIADO;
        Avarias++;
        return;
    }

    // Aquece de acordo com o ritmo especifico do tipo de motor
    int amplitude = aquecimento_max - aquecimento_min + 1;
    if (amplitude <= 0)
    {
        amplitude = 1;
    }
    float aquecimento = (float)(aquecimento_min + (rand() % amplitude));
    Valor_Temp_Atual += aquecimento;

    // Contabiliza mais uma hora de trabalho concluida: no total (rankings)
    // e no dia atual (consumo do dia no relatorio)
    Horas_Trabalhadas++;
    Horas_Dia++;
}