#include <iostream>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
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

    // Se a fabrica foi desligada por um missil, o estado ficou em Estado.txt
    // (no mesmo formato XML): pergunta se e para continuar a partir dele
    string ficheiro = "ExemploParaSimuladorXML.xml";
    ifstream estado("Estado.txt");
    if (estado)
    {
        estado.close();
        cout << "Existe um estado guardado (Estado.txt). Retomar a partir dele? (s/n): ";
        string resposta;
        getline(cin, resposta);
        if (resposta == "s" || resposta == "S")
            ficheiro = "Estado.txt";
    }

    if (!fab->Load(ficheiro))
    {
        cout << "Nao foi possivel carregar a fabrica." << endl;
        delete fab;
        delete admin;
        return 1;
    }

    // Uma hora simulada a cada 2 segundos (de noite mais depressa); a tecla M abre o menu
    Simulador sim(fab, 2000);
    sim.Executar();

    delete fab;     // Apaga tambem os motores, os sensores e os utilizadores adicionados
    delete admin;   // O utilizador inicial e de quem criou a fabrica
    return 0;
}
