#include "SensorLuz.h"
#include <iostream>

using namespace std;

SensorLuz::SensorLuz(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual)
    : Sensor(id, marca, pos, prob, valor_aviso, valor_atual) {}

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