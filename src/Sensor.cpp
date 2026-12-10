/**
 * @file Sensor.cpp
 * @brief Implementação da classe Sensor (leitura, avaria e alerta comuns).
 */
#include "Sensor.h"
#include <cstdlib>
#include <string>
#include <iostream>

using namespace std;

Sensor::Sensor(int _id, string _marca, Posicao _pos, float _prob_avaria, float _valor_aviso, float _valor_atual)
    : Dispositivo(_id, _marca, _pos, _prob_avaria)
{
    this->valor_aviso = _valor_aviso;
    this->valor_atual = _valor_atual;
}

Sensor::~Sensor() {}

float Sensor::Get_Valor() const {
    return this->valor_atual;
}

void Sensor::Set_Valor(float novo_valor) {
    this->valor_atual = novo_valor;
}

void Sensor::Reparar() {
    Set_Valor(0.0f);
}

bool Sensor::Em_Alerta() const {
    // Um sensor avariado nao emite alertas de leitura normal
    if (this->valor_atual == -1) {
        return false;
    }
    return this->valor_atual >= this->valor_aviso;
}

// Comportamento comum (Luz, Temperatura, Humidade).
// Fumo, Fogo e Missil tem o seu proprio Run.
void Sensor::Run() {
    // Se o sensor ja estiver avariado, permanece inativo ate a manutencao
    if (this->valor_atual == -1) {
        return;
    }

    // 1. Avaria com probabilidade Prob_avaria % (suporta valores decimais, ex.: 0.5%)
    float chance_avaria = (rand() % 10000) / 100.0f;
    if (chance_avaria < this->Prob_avaria) {
        this->valor_atual = -1;   // -1 e o codigo de avaria
        this->Avarias++;          // Contabiliza a avaria para as estatisticas
        return;
    }

    // 2. Funcionamento normal: o valor varia entre -5 e +5
    float variacao = (rand() % 11) - 5;
    this->valor_atual += variacao;

    // Uma leitura nao pode ser negativa (o -1 esta reservado para avaria)
    if (this->valor_atual < 0 && this->valor_atual != -1) {
        this->valor_atual = 0;
    }
}

void Sensor::Mostrar(ostream &f) const
{
    Dispositivo::Mostrar(f);
    f << " | Tipo: " << Get_Tipo()
      << " | Valor Atual: " << GetValorAtualString()
      << " | Aviso: " << valor_aviso << endl;
}

// Por omissao mostra so o numero; a humidade redefine para acrescentar '%'
string Sensor::GetValorAtualString() const {
    if (this->valor_atual == -1) {
        return "AVARIA";
    }
    return to_string((int)this->valor_atual);
}