#ifndef SENSORLUZ_H
#define SENSORLUZ_H
#include "Sensor.h"

// Sensor de luz: emite alerta quando a luminosidade desce abaixo do valor de aviso.
// A luminosidade segue a hora do dia: ao fim da tarde escurece, o sensor entra
// em alerta e a fabrica mostra o video de bom regresso a casa.
class SensorLuz : public Sensor {
private:
    int hora;   // Hora atual da simulacao (0 a 23)

public:
    SensorLuz(int id, string marca, Posicao pos, float prob, float valor_aviso, float valor_atual);
    string Get_Tipo() const override;
    bool Em_Alerta() const override;
    void Reparar() override;
    void Mostrar(ostream &f) const override;
    void Set_Hora(int h) override;
    void Run() override;
};

#endif
