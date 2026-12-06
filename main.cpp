#include <iostream>
#include <cstdlib>
#include <ctime>
#include "Fabrica.h"
#include "User.h"
#include "Simulador.h"

using namespace std;

int main()
{
    // Semente aleatoria: avarias, aquecimento e leituras dos sensores
    // mudam de uma execucao para a outra
    srand((unsigned)time(NULL));

    // O Load usa Add, por isso o utilizador inicial tem de poder adicionar
    Admin *admin = new Admin(1, "Gestor");
    Fabrica *fab = new Fabrica(admin);

    if (!fab->Load("ExemploParaSimuladorXML.xml"))
    {
        cout << "Nao foi possivel carregar a fabrica." << endl;
        delete fab;
        delete admin;
        return 1;
    }

    fab->Listar();

    // Uma hora simulada por segundo; a tecla M abre o menu
    Simulador sim(fab, 1000);
    sim.Executar();

    delete fab;     // Apaga tambem os motores, os sensores e os utilizadores adicionados
    delete admin;   // O utilizador inicial e de quem criou a fabrica
    return 0;
}
