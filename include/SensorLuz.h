#ifndef SENSORLUZ_H
#define SENSORLUZ_H
#include "Sensor.h"

// Sensor de luz: emite alerta quando a luminosidade desce abaixo do valor de aviso.
class SensorLuz : public Sensor {
public:
    SensorLuz(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual);
    string Get_Tipo() const override;
    bool Em_Alerta() const override;
    void Reparar() override;
    void Mostrar(ostream &f) const override;
};

#endif