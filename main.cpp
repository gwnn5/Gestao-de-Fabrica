/**
 * @file main.cpp
 * @brief Ponto de entrada: cria a fábrica, carrega o XML e arranca a simulação.
 */

/**
 * @mainpage Gestão de Fábrica
 *
 * @authors Afonso Almeida (33826)
 * @authors Kauan Santos (32359)
 * @authors Weina Guan (33594)
 *
 * @section intro Introdução
 *
 * Programa em C++ que simula a gestão (domótica e controlo de motores) de uma
 * fábrica, desenvolvido para a unidade curricular de Programação Orientada a
 * Objetos (Engenharia Informática, ESTGV, 2026/2027).
 *
 * A configuração da fábrica (horário, faixas de temperatura, motores e
 * sensores) é lida de um ficheiro XML. A simulação avança hora a hora: os
 * motores trabalham, aquecem e podem avariar; os sensores fazem leituras e
 * podem entrar em alerta; o gestor é avisado de cada problema. A simulação
 * está sempre a correr e a tecla M abre um menu para consultar e alterar a
 * fábrica.
 *
 * @section classes Organização das classes
 *
 * - **Fabrica**: dona dos utilizadores, motores e sensores. Carrega o XML,
 *   simula cada hora, reage aos alertas e gera os relatórios.
 * - **Simulador**: ciclo hora a hora, painel na consola, tecla M e menu.
 *   Usa a Fabrica, mas não é dono dela.
 * - **Dispositivo** → **Motor** → MotorCombustao, MotorEletrico, MotorInducao.
 * - **Dispositivo** → **Sensor** → SensorHumidade, SensorLuz, SensorFumo,
 *   SensorFogo, SensorMissil, SensorTemperatura.
 * - **User** → Admin, Normal, Visitante (cada um com as suas permissões, ver user.h).
 * - **uteis.h**: estruturas Hora e Posicao e as cores da consola.
 *
 * Motor, Sensor e User são classes abstratas (têm métodos virtuais puros).
 * A Fabrica guarda ponteiros para a classe base e chama Run(), Mostrar(),
 * Get_Tipo() ou Em_Alerta() sem saber o tipo concreto: cada subclasse
 * responde à sua maneira (polimorfismo).
 *
 * | Classe         | Etiqueta no XML | Aquecimento por hora | Restart               |
 * |----------------|-----------------|----------------------|-----------------------|
 * | MotorCombustao | MCOMBUSTAO      | 6 a 10 graus         | volta logo a START    |
 * | MotorEletrico  | MELETRICO       | 1 a 3 graus          | Stop seguido de Start |
 * | MotorInducao   | MINDUCAO        | 3 a 6 graus          | Stop seguido de Start |
 *
 * @section funcionamento Funcionamento
 *
 * 1. O main() cria um Admin (ID 1, "Gestor") e a Fabrica. Se existir um
 *    Estado.txt (gravado por um alerta de míssil), pergunta se é para retomar;
 *    senão carrega o ExemploParaSimuladorXML.xml com Fabrica::Load().
 * 2. O Simulador::Executar() começa à hora de abertura do dia 1. Cada hora
 *    simulada demora 2 segundos com a fábrica aberta e 4 vezes menos com ela
 *    fechada; a velocidade pode ser mudada no menu.
 * 3. Em cada hora, a Fabrica::Executar_Hora():
 *    - à hora de abertura começa um novo dia de trabalho (as horas do dia de
 *      cada motor voltam a zero) e põe os motores parados em START; fora do
 *      horário pára-os todos;
 *    - faz Run() de cada motor: START passa a RUN, o motor pode avariar (com a
 *      probabilidade do seu tipo), aquece e soma uma hora trabalhada. Os motores
 *      parados ou avariados arrefecem 10 graus por hora, até aos 20;
 *    - verifica a classe de temperatura: no AMARELO avisa o gestor (só quando
 *      o motor entra nessa classe); no VERMELHO pára o motor e avisa; se o
 *      motor avariou, também avisa;
 *    - faz Run() de cada sensor: pode avariar (leitura -1) ou fazer uma nova
 *      leitura. Quando um sensor entra em alerta, o gestor é avisado e a
 *      fábrica reage (ver @ref alertas).
 * 4. A cada hora é gravado o Simulador.xml para o simulador gráfico; à hora
 *    de fecho é gravado o Relatorio.xml do dia.
 * 5. O Simulador::Esperar_Tecla_M() verifica o teclado de 50 em 50 ms. Se for
 *    carregada a tecla M, o Simulador::Menu() é chamado dentro do próprio
 *    ciclo, por isso a simulação fica parada até uma opção ser executada.
 *
 * Cada opção do menu verifica primeiro a permissão do utilizador atual:
 *
 * | Opção          | O que faz                                      | Permissão      |
 * |----------------|------------------------------------------------|----------------|
 * | 1              | Estado da fábrica                              | PodeListar     |
 * | 2              | Motores de um tipo                             | PodeListar     |
 * | 3              | Estado de um motor                             | -              |
 * | 4 / 5          | Desligar / ligar um motor                      | PodeRun        |
 * | 6 / 7 / 8      | Adicionar motor / sensor / utilizador          | PodeAdicionar  |
 * | 9              | Remover motor, sensor ou utilizador            | PodeRemover    |
 * | 10             | Manutenção                                     | PodeManutencao |
 * | 11             | Rankings                                       | PodeListar     |
 * | 12 / 13        | Relatório XML / listagem HTML                  | PodeListar     |
 * | 14             | Listar e trocar de utilizador                  | -              |
 * | 15             | Velocidade da simulação                        | -              |
 * | 16             | Histórico de avisos                            | PodeListar     |
 * | 17             | Testar um aviso (mudar a leitura de um sensor) | PodeRun        |
 * | 0 / 99         | Continuar a simulação / sair do programa       | -              |
 *
 * @section xml Leitura do XML (pugixml)
 *
 * O XML é lido com a biblioteca pugixml (versão 1.14, licença MIT), incluída
 * no projeto em três ficheiros (pugixml.hpp, pugiconfig.hpp e pugixml.cpp).
 * A pugixml transforma o ficheiro numa árvore de nós; a Fabrica::Load()
 * percorre essa árvore:
 *
 * - **DADOS/DEFINICOES**: nome, horário, vizinhança, dimensão e as faixas
 *   VERDE, AMARELO e VERMELHO e a probabilidade de avaria de cada tipo de motor;
 * - **DADOS/MOTORES** e **DADOS/SENSORES**: o nome de cada tag (ex.: MCOMBUSTAO,
 *   SHUMIDADE) decide a classe a criar (Fabrica::Criar_Motor() e
 *   Fabrica::Criar_Sensor()); cada objeto criado entra na fábrica com Add().
 *
 * A pugixml só devolve texto: a conversão para números é feita pelo projeto e
 * aceita formatos como "85%", "0,5" ou "0, 80". Uma tag em falta ou com um
 * valor inválido gera um aviso e fica com o valor por omissão; um XML mal
 * formado é recusado, com a linha do erro.
 *
 * Os relatórios são escritos com o mesmo formato de tags (Fabrica::Relatorio()),
 * por isso o Load também consegue ler um relatório ou o Estado.txt.
 *
 * @section alertas Reação aos alertas dos sensores
 *
 * O gestor é avisado uma vez quando um sensor entra em alerta (e não a cada
 * hora em que o alerta se mantém). Todos os avisos ficam no histórico (opção 16).
 *
 * | Classe            | Entra em alerta quando                   | Reação da fábrica |
 * |-------------------|------------------------------------------|-------------------|
 * | SensorHumidade    | leitura >= valor de aviso                | Desliga os motores a trabalhar a uma distância do sensor <= VIZINHANCA_AVISO (Fabrica::Aviso_Humidade()) |
 * | SensorFumo        | deteta fumo (leitura 1)                  | Desliga todos os motores e mostra o vídeo das saídas (Fabrica::Aviso_Fumo()) |
 * | SensorFogo        | deteta fogo (leitura 1)                  | Igual ao fumo |
 * | SensorLuz         | leitura < valor de aviso (ao escurecer)  | Mostra o vídeo de bom regresso a casa (Fabrica::Aviso_Luz()) |
 * | SensorMissil      | deteta um míssil (leitura 1)             | Mostra o vídeo dos abrigos, pára tudo, grava o Estado.txt e termina a simulação (Fabrica::Aviso_Missel()) |
 * | SensorTemperatura | leitura >= valor de aviso                | Só avisa o gestor |
 *
 * Os vídeos estão na pasta videos do projeto (saidas.mp4, boa_noite.mp4 e
 * abrigos.mp4) e abrem no leitor predefinido do sistema, sem parar o programa.
 *
 * @section ficheiros Ficheiros gerados
 *
 * | Ficheiro      | Quando                                 | Conteúdo |
 * |---------------|----------------------------------------|----------|
 * | Simulador.xml | A cada hora                            | Estado atual, para o simulador gráfico |
 * | Relatorio.xml | À hora de fecho de cada dia e na opção 12 | Estado, horas trabalhadas (no total e no dia) e consumo do dia de cada motor, e o consumo total do dia (CONSUMO_TOTAL_DIA) |
 * | Fabrica.html  | Na opção 13                            | Tabelas de motores e sensores para ver no browser |
 * | Estado.txt    | Num alerta de míssil                   | Estado em XML, para retomar ao reabrir o programa |
 *
 * @section memoria Gestão de memória
 *
 * - A Fabrica é dona dos motores, sensores e utilizadores que aceita com
 *   Add(): o Remover() e o destrutor fazem delete deles.
 * - Se um Add() devolver false, quem chamou continua dono do objeto e faz o
 *   delete (é o que fazem o Load e o menu).
 * - O utilizador passado ao construtor da Fabrica pertence ao main(), que o
 *   apaga no fim.
 * - As listas devolvidas por Fabrica::Listar_Tipo() e pelos rankings são novas:
 *   quem chama apaga a lista, mas nunca os motores, que continuam na fábrica.
 * - As classes base (Dispositivo, Motor, Sensor, User) têm destrutor virtual,
 *   para que um delete através de um ponteiro da base chame o destrutor certo.
 * - O Simulador usa a Fabrica, mas não a apaga.
 *
 * @section limitacoes Limitações conhecidas e possíveis melhorias
 *
 * - Ao retomar a partir do Estado.txt, as horas trabalhadas e as avarias não
 *   são recuperadas, por isso os rankings recomeçam do zero.
 * - Ler uma tecla sem parar o programa não existe em C++ standard: a leitura
 *   da tecla M usa conio.h no Windows e termios em Linux/macOS.
 * - O horário da fábrica só usa horas inteiras (os minutos ficam a 0).
 * - A ligação ao simulador gráfico é feita só através do ficheiro Simulador.xml.
 */
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include "Fabrica.h"
#include "user.h"
#include "Simulador.h"

using namespace std;

/**
 * @brief Cria o administrador e a fábrica, carrega o XML e corre a simulação.
 *
 * Se existir um Estado.txt (gravado por um alerta de míssil), pergunta se é
 * para retomar a partir dele. No fim liberta a fábrica e o administrador.
 * @return 0 se o programa terminou normalmente; 1 se não foi possível carregar a fábrica.
 */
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
