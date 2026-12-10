/**
 * @file SensorLuz.cpp
 * @brief Implementação da classe SensorLuz.
 */
#include "SensorLuz.h"
#include <iostream>
#include <cstdlib>

using namespace std;

/**
 * @brief Luminosidade típica de cada hora do dia (0 = noite escura, 100 = sol forte).
 *
 * Às 16h já está a escurecer: com o aviso a 50 (como no XML de exemplo), o
 * alerta dispara à hora de fecho da fábrica.
 */
static const int LUZ_POR_HORA[24] = {
      0,   0,   0,   0,   0,   0,   5,  30,    //  0h a  7h
     60,  75,  85,  95, 100, 100,  95,  80,    //  8h a 15h
     40,  25,  10,   5,   0,   0,   0,   0     // 16h a 23h
};

SensorLuz::SensorLuz(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual)
    : Sensor(id, marca, pos, prob, valor_aviso, valor_atual)
{
    hora = 12;   // Ate a fabrica dizer a hora, considera-se que e de dia
}

string SensorLuz::Get_Tipo() const {
    return "SLUZ";
}

bool SensorLuz::Em_Alerta() const {
    // Um sensor avariado nao emite alertas de leitura normal
    if (this->valor_atual == -1) {
        return false;
    }
    // Alerta quando a luminosidade e inferior ao valor de aviso
    return this->valor_atual < this->valor_aviso;
}

void SensorLuz::Reparar() {
    // Repoe uma luminosidade segura acima do valor de aviso para nao disparar falso alerta
    Set_Valor(this->valor_aviso + 20.0f);
}

void SensorLuz::Mostrar(ostream &f) const {
    f << "[Luz] ";
    Sensor::Mostrar(f);
}

void SensorLuz::Set_Hora(int h) {
    if (h >= 0 && h < 24) {
        this->hora = h;
    }
}

void SensorLuz::Run() {
    // A avaria funciona como em todos os sensores
    Sensor::Run();
    if (this->valor_atual == -1) {
        return;
    }

    // Em vez de variar ao acaso, a leitura segue a luz do dia (com um ruido de -5 a +5)
    float leitura = LUZ_POR_HORA[this->hora] + (rand() % 11) - 5;
    if (leitura < 0) {
        leitura = 0;
    }
    if (leitura > 100) {
        leitura = 100;
    }
    this->valor_atual = leitura;
}
