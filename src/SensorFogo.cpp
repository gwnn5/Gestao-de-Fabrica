/**
 * @file SensorFogo.cpp
 * @brief Implementação da classe SensorFogo.
 */
#include "SensorFogo.h"
#include <iostream>
#include <cstdlib>

using namespace std;

SensorFogo::SensorFogo(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual)
    : Sensor(id, marca, pos, prob, valor_aviso, valor_atual) {}

string SensorFogo::Get_Tipo() const {
    return "SFOGO";
}

void SensorFogo::Mostrar(ostream &f) const {
    f << "[Fogo] ";
    Sensor::Mostrar(f);
}

// Em vez de variar o valor, o sensor de fogo apenas indica presenca (1) ou ausencia (0)
void SensorFogo::Run() {
    if (this->valor_atual == -1) {
        return;
    }

    float chance_avaria = (rand() % 10000) / 100.0f;
    if (chance_avaria < Get_Prob()) {
        this->valor_atual = -1;
        this->Avarias++;
        return;
    }

    int chance_fogo = rand() % 500;
    if (chance_fogo == 0) {
        this->valor_atual = 1;
    } else {
        this->valor_atual = 0;
    }
}