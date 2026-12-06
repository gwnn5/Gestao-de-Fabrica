// As bibliotecas do Windows vem antes dos nossos headers. Os nossos tem
// "using namespace std" e, a partir do C++17, o std::byte choca com o tipo
// byte que o windows.h completo define (erro "reference to 'byte' is ambiguous").
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN   // So o essencial do Windows (deixa de fora o rpcndr.h, onde esta o byte)
#define NOMINMAX              // Sem as macros min e max do Windows, que estragam o std::min/std::max
#include <windows.h>
#include <conio.h>
#endif

#include "Simulador.h"
#include <iomanip>
#include <sstream>

using namespace std;

// ==============================================================================
// TECLADO E PAUSA
// Ler uma tecla sem parar o programa nao existe em C++ standard, por isso
// estas funcoes dependem do sistema operativo. No Windows (Code::Blocks)
// usa-se conio.h; em Linux/macOS usa-se o terminal em modo imediato.
// ==============================================================================

#ifdef _WIN32
// No Windows o _getch ja le teclas sem esperar pelo Enter: nada a mudar.
static void Modo_Tecla_Imediata(bool) {}
static bool Tecla_Disponivel() { return _kbhit() != 0; }
static int Ler_Tecla() { return _getch(); }
static void Esperar_ms(int ms) { Sleep(ms); }

#else
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>

static struct termios terminal_original;
static bool terminal_alterado = false;

// Durante a simulacao o terminal entrega cada tecla logo que e carregada,
// sem a mostrar; no menu volta ao modo normal (linha a linha, com eco).
static void Modo_Tecla_Imediata(bool ativo)
{
    if (ativo && !terminal_alterado)
    {
        if (tcgetattr(STDIN_FILENO, &terminal_original) == 0)
        {
            struct termios t = terminal_original;
            t.c_lflag &= ~(ICANON | ECHO);
            t.c_cc[VMIN] = 1;
            t.c_cc[VTIME] = 0;
            tcsetattr(STDIN_FILENO, TCSANOW, &t);
            terminal_alterado = true;
        }
    }
    else if (!ativo && terminal_alterado)
    {
        tcsetattr(STDIN_FILENO, TCSANOW, &terminal_original);
        terminal_alterado = false;
    }
}

static bool Tecla_Disponivel()
{
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    struct timeval espera;
    espera.tv_sec = 0;
    espera.tv_usec = 0;
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &espera) > 0;
}

static int Ler_Tecla()
{
    char c;
    if (read(STDIN_FILENO, &c, 1) == 1)
        return c;
    return -1;   // Fim da entrada
}

static void Esperar_ms(int ms) { usleep(ms * 1000); }
#endif

// Texto de um estado de motor, para mostrar no menu
static string Texto_Estado(ESTADO_MOTOR e)
{
    switch (e)
    {
        case STOP:     return "STOP";
        case START:    return "START";
        case RUN:      return "RUN";
        case AVARIADO: return "AVARIADO";
    }
    return "?";
}

// ==============================================================================
// CICLO DA SIMULACAO
// ==============================================================================

Simulador::Simulador(Fabrica *f, int pausa_ms)
{
    fab = f;
    dia = 1;
    hora = (f != NULL) ? f->Get_Hora_Abertura() : 8;   // O dia comeca a abertura
    this->pausa_ms = pausa_ms;
    terminar = false;
    fich_simulador = "Simulador.xml";
    fich_relatorio = "Relatorio.xml";
}

Simulador::~Simulador()
{
    // Repoe o terminal se o programa sair a meio da simulacao
    Modo_Tecla_Imediata(false);
}

void Simulador::Executar()
{
    if (fab == NULL)
        return;

    cout << "==========================================================" << endl;
    cout << " Simulacao da fabrica: " << fab->Get_Nome() << endl;
    cout << " Horario: " << fab->Get_Hora_Abertura() << "h - " << fab->Get_Hora_Fecho() << "h" << endl;
    cout << " Carregue na tecla M a qualquer momento para abrir o menu." << endl;
    cout << " O estado e gravado a cada hora em " << fich_simulador
         << " (para o simulador grafico)." << endl;
    cout << "==========================================================" << endl;

    Modo_Tecla_Imediata(true);
    while (!terminar)
    {
        Executar_Hora_Atual();

        if (!fab->Esta_Desligada() && Esperar_Tecla_M())
            Menu();

        // Um alerta de míssil desliga a fábrica por completo: acaba a simulação
        if (fab->Esta_Desligada())
        {
            cout << endl << "*** A fabrica foi desligada por um alerta de missil. ***" << endl
                 << "O estado ficou guardado em Estado.txt; ao reabrir o programa pode retoma-lo." << endl;
            terminar = true;
        }

        Avancar_Relogio();
    }
    Modo_Tecla_Imediata(false);
    cout << "Simulacao terminada." << endl;
}

// Simula a hora atual e mostra o resumo dessa hora.
void Simulador::Executar_Hora_Atual()
{
    cout << endl << "=== Dia " << dia << " | " << setw(2) << setfill('0') << hora << ":00"
         << setfill(' ') << " | " << (fab->Esta_Aberta(hora) ? "ABERTA " : "FECHADA")
         << " ===  (M = menu)" << endl;

    int avisos = fab->Executar_Hora(hora, dia);

    cout << "  Motores: " << fab->Contar_Motores(RUN) << " RUN, "
         << fab->Contar_Motores(START) << " START, "
         << fab->Contar_Motores(STOP) << " STOP, "
         << fab->Contar_Motores(AVARIADO) << " AVARIADO"
         << " | Consumo: " << fab->Consumo_Atual() << " /h";
    if (avisos > 0)
        cout << " | Avisos ao gestor: " << avisos;
    cout << endl;

    // Estado atual para o simulador grafico
    fab->Relatorio(fich_simulador);

    // Ao fecho, guarda o relatorio do dia (com o consumo total)
    if (hora == fab->Get_Hora_Fecho())
    {
        fab->Relatorio(fich_relatorio);
        cout << "  >> Relatorio do dia " << dia << " guardado em " << fich_relatorio << endl;
    }
}

void Simulador::Avancar_Relogio()
{
    hora++;
    if (hora == 24)
    {
        hora = 0;
        dia++;
    }
}

// Espera o tempo entre duas horas em pequenos intervalos, para reagir
// logo a tecla M. As outras teclas sao ignoradas.
bool Simulador::Esperar_Tecla_M()
{
    int passos = pausa_ms / 50;
    if (passos < 1)
        passos = 1;

    for (int i = 0; i < passos; i++)
    {
        while (Tecla_Disponivel())
        {
            int c = Ler_Tecla();
            if (c == 'm' || c == 'M')
                return true;
            if (c == -1)
                break;
        }
        Esperar_ms(50);
    }
    return false;
}

// ==============================================================================
// MENU
// ==============================================================================

// A simulacao esta parada enquanto o menu esta aberto. Executa uma opcao
// e volta a simulacao, como pede o enunciado.
void Simulador::Menu()
{
    Modo_Tecla_Imediata(false);

    User *ut = fab->Get_Utilizador_Atual();
    cout << endl << "================ MENU (simulacao em pausa) ================" << endl;
    cout << " Dia " << dia << ", " << setw(2) << setfill('0') << hora << ":00" << setfill(' ')
         << " | Utilizador: " << ut->Get_Nome() << " (" << ut->Get_Tipo() << ")" << endl;
    cout << "  1 - Listar o estado da fabrica" << endl;
    cout << "  2 - Listar motores de um tipo" << endl;
    cout << "  3 - Estado de um motor" << endl;
    cout << "  4 - Desligar um motor" << endl;
    cout << "  5 - Ligar um motor" << endl;
    cout << "  6 - Adicionar motor" << endl;
    cout << "  7 - Adicionar sensor" << endl;
    cout << "  8 - Adicionar utilizador" << endl;
    cout << "  9 - Remover motor, sensor ou utilizador" << endl;
    cout << " 10 - Manutencao" << endl;
    cout << " 11 - Rankings (marcas que mais avariam e motores que mais trabalharam)" << endl;
    cout << " 12 - Relatorio XML" << endl;
    cout << " 13 - Listagem HTML" << endl;
    cout << " 14 - Ver utilizadores / trocar de utilizador" << endl;
    cout << " 15 - Velocidade da simulacao" << endl;
    cout << " 16 - Historico de avisos ao gestor" << endl;
    cout << " 17 - Testar um aviso (mudar o valor de um sensor)" << endl;
    cout << "  0 - Continuar a simulacao" << endl;
    cout << " 99 - Sair do programa" << endl;

    int opcao = Ler_Inteiro("Opcao: ");
    if (!terminar)
        Executar_Opcao(opcao);

    if (!terminar && opcao != 0)
        Ler_Texto("\n(Enter para voltar a simulacao)", " ");

    if (!terminar)
    {
        if (!fab->Esta_Desligada())
            cout << "A retomar a simulacao..." << endl;
        Modo_Tecla_Imediata(true);
    }
}

void Simulador::Executar_Opcao(int opcao)
{
    User *ut = fab->Get_Utilizador_Atual();

    switch (opcao)
    {
        case 0:
            break;
        case 1:
            if (Tem_Permissao(ut->PodeListar(), "listar"))
                fab->Listar();
            break;
        case 2:  Op_Listar_Tipo(); break;
        case 3:  Op_Estado_Motor(); break;
        case 4:  Op_Desligar_Motor(); break;
        case 5:  Op_Ligar_Motor(); break;
        case 6:  Op_Adicionar_Motor(); break;
        case 7:  Op_Adicionar_Sensor(); break;
        case 8:  Op_Adicionar_Utilizador(); break;
        case 9:  Op_Remover(); break;
        case 10: Op_Manutencao(); break;
        case 11: Op_Rankings(); break;
        case 12: Op_Relatorio(); break;
        case 13: Op_HTML(); break;
        case 14: Op_Utilizadores(); break;
        case 15: Op_Velocidade(); break;
        case 16:
            if (Tem_Permissao(ut->PodeListar(), "ver o historico"))
                fab->Listar_Avisos();
            break;
        case 17: Op_Testar_Aviso(); break;
        case 99:
            terminar = true;
            break;
        default:
            cout << "Opcao invalida." << endl;
    }
}

bool Simulador::Tem_Permissao(bool permitido, const string &acao)
{
    if (!permitido)
    {
        User *ut = fab->Get_Utilizador_Atual();
        cout << "Sem permissao: o utilizador " << ut->Get_Nome() << " (" << ut->Get_Tipo()
             << ") nao pode " << acao << "." << endl;
    }
    return permitido;
}

void Simulador::Op_Listar_Tipo()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeListar(), "listar"))
        return;

    int t = Ler_Inteiro("Tipo (1 Combustao, 2 Eletrico, 3 Inducao): ");
    string tipo;
    if (t == 1)      tipo = "MCOMBUSTAO";
    else if (t == 2) tipo = "MELETRICO";
    else if (t == 3) tipo = "MINDUCAO";
    else
    {
        cout << "Tipo invalido." << endl;
        return;
    }

    list<Motor *> *lista = fab->Listar_Tipo(tipo);
    delete lista;   // Apaga so a lista; os motores continuam na fabrica
}

void Simulador::Op_Estado_Motor()
{
    int id = Ler_Inteiro("ID do motor: ");
    Motor *m = fab->Procurar_Motor(id);
    if (m == NULL)
    {
        cout << "Nao existe nenhum motor com o ID " << id << "." << endl;
        return;
    }
    cout << "Motor " << id << ": " << Texto_Estado(fab->Get_Estado(id))
         << " | Temperatura " << m->Get_Temperatura() << " (" << m->GetCorString() << ")"
         << " | Horas trabalhadas: " << m->Get_Horas_Trabalhadas()
         << " | Avarias: " << m->Get_Avarias() << endl;
}

void Simulador::Op_Desligar_Motor()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeRun(), "desligar motores"))
        return;

    int id = Ler_Inteiro("ID do motor a desligar: ");
    if (fab->Procurar_Motor(id) == NULL)
    {
        cout << "Nao existe nenhum motor com o ID " << id << "." << endl;
        return;
    }
    fab->Desligar(id);
    cout << "Motor " << id << " agora: " << Texto_Estado(fab->Get_Estado(id)) << endl;
}

void Simulador::Op_Ligar_Motor()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeRun(), "ligar motores"))
        return;

    int id = Ler_Inteiro("ID do motor a ligar: ");
    Motor *m = fab->Procurar_Motor(id);
    if (m == NULL)
    {
        cout << "Nao existe nenhum motor com o ID " << id << "." << endl;
        return;
    }
    if (m->Get_Estado() == AVARIADO)
    {
        cout << "O motor " << id << " esta avariado: faca a manutencao primeiro (opcao 10)." << endl;
        return;
    }
    if (!fab->Esta_Aberta(hora))
    {
        cout << "A fabrica esta fechada: todos os motores arrancam a abertura ("
             << fab->Get_Hora_Abertura() << "h)." << endl;
        return;
    }
    m->Start();
    cout << "Motor " << id << " agora: " << Texto_Estado(m->Get_Estado()) << endl;
}

void Simulador::Op_Adicionar_Motor()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeAdicionar(), "adicionar motores"))
        return;

    int t = Ler_Inteiro("Tipo (1 Combustao, 2 Eletrico, 3 Inducao): ");
    string tipo;
    if (t == 1)      tipo = "MCOMBUSTAO";
    else if (t == 2) tipo = "MELETRICO";
    else if (t == 3) tipo = "MINDUCAO";
    else
    {
        cout << "Tipo invalido." << endl;
        return;
    }

    int id = Ler_Inteiro("ID: ");
    if (fab->Procurar_Motor(id) != NULL || fab->Procurar_Sensor(id) != NULL)
    {
        cout << "Ja existe um dispositivo com o ID " << id << "." << endl;
        return;
    }
    string marca = Ler_Texto("Marca: ");
    Posicao p = Ler_Posicao();
    float consumo = Ler_Real("Consumo por hora: ");

    Motor *m = fab->Criar_Motor(tipo, id, marca, p, consumo);
    if (m == NULL || !fab->Add(m))
    {
        delete m;   // Nao entrou na fabrica: continua a ser nosso
        cout << "Nao foi possivel adicionar o motor." << endl;
        return;
    }
    cout << "Motor adicionado:" << endl;
    m->Mostrar(cout);
}

void Simulador::Op_Adicionar_Sensor()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeAdicionar(), "adicionar sensores"))
        return;

    int t = Ler_Inteiro("Tipo (1 Humidade, 2 Luz, 3 Fumo, 4 Missil, 5 Temperatura, 6 Fogo): ");
    const char *tipos[] = { "SHUMIDADE", "SLUZ", "SFUMO", "SMISSIL", "STEMPERATURA", "SFOGO" };
    if (t < 1 || t > 6)
    {
        cout << "Tipo invalido." << endl;
        return;
    }

    int id = Ler_Inteiro("ID: ");
    if (fab->Procurar_Motor(id) != NULL || fab->Procurar_Sensor(id) != NULL)
    {
        cout << "Ja existe um dispositivo com o ID " << id << "." << endl;
        return;
    }
    string marca = Ler_Texto("Marca: ");
    Posicao p = Ler_Posicao();
    float prob = Ler_Real("Probabilidade de avaria (%): ");
    float aviso = Ler_Real("Valor de aviso: ");
    float atual = Ler_Real("Valor atual: ");

    Sensor *s = fab->Criar_Sensor(tipos[t - 1], id, marca, p, prob, aviso, atual);
    if (s == NULL || !fab->Add(s))
    {
        delete s;
        cout << "Nao foi possivel adicionar o sensor." << endl;
        return;
    }
    cout << "Sensor adicionado:" << endl;
    s->Mostrar(cout);
}

void Simulador::Op_Adicionar_Utilizador()
{
    User *atual = fab->Get_Utilizador_Atual();
    if (!Tem_Permissao(atual->PodeAdicionar(), "adicionar utilizadores"))
        return;

    int t = Ler_Inteiro("Tipo (1 Admin, 2 Normal, 3 Visitante): ");
    if (t < 1 || t > 3)
    {
        cout << "Tipo invalido." << endl;
        return;
    }
    if (t == 1 && atual->Get_Tipo() != "ADMIN")
    {
        cout << "So um Admin pode criar outro Admin." << endl;
        return;
    }

    int id = Ler_Inteiro("ID: ");
    if (fab->Procurar_User(id) != NULL)
    {
        cout << "Ja existe um utilizador com o ID " << id << "." << endl;
        return;
    }
    string nome = Ler_Texto("Nome: ");

    User *novo = NULL;
    if (t == 1)      novo = new Admin(id, nome);
    else if (t == 2) novo = new Normal(id, nome);
    else             novo = new Visitante(id, nome);

    if (!fab->Add(novo))
    {
        delete novo;
        cout << "Nao foi possivel adicionar o utilizador." << endl;
        return;
    }
    cout << "Utilizador " << nome << " (" << novo->Get_Tipo() << ") adicionado." << endl;
}

void Simulador::Op_Remover()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeRemover(), "remover"))
        return;

    int o = Ler_Inteiro("Remover (1 Motor, 2 Sensor, 3 Utilizador): ");
    int id = Ler_Inteiro("ID: ");
    bool removido = false;

    if (o == 1)
    {
        Motor *m = fab->Procurar_Motor(id);
        if (m == NULL)
            cout << "Nao existe nenhum motor com o ID " << id << "." << endl;
        else
            removido = fab->Remover(m);
    }
    else if (o == 2)
    {
        Sensor *s = fab->Procurar_Sensor(id);
        if (s == NULL)
            cout << "Nao existe nenhum sensor com o ID " << id << "." << endl;
        else
            removido = fab->Remover(s);
    }
    else if (o == 3)
    {
        User *u = fab->Procurar_User(id);
        if (u == NULL)
            cout << "Nao existe nenhum utilizador com o ID " << id << "." << endl;
        else if (u == fab->Get_Utilizador_Atual())
            cout << "Nao pode remover o utilizador que esta a usar." << endl;
        else
        {
            removido = fab->Remover(u);
            if (!removido)
                cout << "O utilizador que criou a fabrica nao pode ser removido." << endl;
        }
    }
    else
    {
        cout << "Opcao invalida." << endl;
    }

    if (removido)
        cout << "Removido com sucesso." << endl;
}

void Simulador::Op_Manutencao()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeManutencao(), "fazer manutencao"))
        return;

    if (fab->Manutencao())
        cout << "Manutencao feita: motores de volta a faixa VERDE e em RUN,"
             << " sensores avariados reparados." << endl;
    else
        cout << "Nao havia dispositivos para manutencao." << endl;
}

void Simulador::Op_Rankings()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeListar(), "ver os rankings"))
        return;

    list<string> *fracos = fab->Ranking_Dos_Fracos();
    cout << "--- Marcas que mais avariam ---" << endl;
    int pos = 1;
    for (list<string>::iterator it = fracos->begin(); it != fracos->end(); it++)
        cout << "  " << pos++ << ". " << *it << endl;
    delete fracos;

    list<Motor *> *trabalhadores = fab->Ranking_Dos_Mais_Trabalhadores();
    cout << "--- Motores que mais trabalharam ---" << endl;
    pos = 1;
    for (list<Motor *>::iterator it = trabalhadores->begin(); it != trabalhadores->end(); it++)
        cout << "  " << pos++ << ". Motor " << (*it)->Get_Id() << " (" << (*it)->Get_Marca()
             << "): " << (*it)->Get_Horas_Trabalhadas() << " h" << endl;
    delete trabalhadores;   // So a lista; os motores sao da fabrica
}

void Simulador::Op_Relatorio()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeListar(), "gerar relatorios"))
        return;

    string nome = Ler_Texto("Ficheiro [Relatorio.xml]: ", "Relatorio.xml");
    fab->Relatorio(nome);
    cout << "Relatorio guardado em " << nome << endl;
}

void Simulador::Op_HTML()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeListar(), "gerar a listagem"))
        return;

    string nome = Ler_Texto("Ficheiro [Fabrica.html]: ", "Fabrica.html");
    fab->Listagem_HTML(nome);
}

void Simulador::Op_Utilizadores()
{
    fab->Listar_Utilizadores();
    int id = Ler_Inteiro("ID do utilizador a usar (0 para manter o atual): ");
    if (id == 0)
        return;

    if (fab->Trocar_Utilizador(id))
    {
        User *ut = fab->Get_Utilizador_Atual();
        cout << "Agora esta a usar: " << ut->Get_Nome() << " (" << ut->Get_Tipo() << ")" << endl;
    }
    else
    {
        cout << "Nao existe nenhum utilizador com o ID " << id << "." << endl;
    }
}

// Muda a leitura de um sensor para ver a reação da fábrica sem esperar
// que o acaso a provoque (ex.: humidade 90, fumo 1, luz 10, missil 1).
void Simulador::Op_Testar_Aviso()
{
    if (!Tem_Permissao(fab->Get_Utilizador_Atual()->PodeRun(), "mexer nos sensores"))
        return;

    cout << "Exemplos: humidade 90 | fumo 1 | fogo 1 | luz 10 | missil 1 (desliga a fabrica!)" << endl;
    int id = Ler_Inteiro("ID do sensor: ");
    if (fab->Procurar_Sensor(id) == NULL)
    {
        cout << "Nao existe nenhum sensor com o ID " << id << "." << endl;
        return;
    }
    float valor = Ler_Real("Novo valor: ");
    fab->Forcar_Valor_Sensor(id, valor);
}

void Simulador::Op_Velocidade()
{
    int ms = Ler_Inteiro("Milissegundos entre cada hora simulada (100 a 10000): ");
    if (ms < 100)
        ms = 100;
    if (ms > 10000)
        ms = 10000;
    pausa_ms = ms;
    cout << "Cada hora simulada demora agora " << pausa_ms << " ms." << endl;
}

// ==============================================================================
// LEITURA DE DADOS
// Le sempre linhas inteiras, para nunca ficar lixo no teclado entre perguntas.
// ==============================================================================

int Simulador::Ler_Inteiro(const string &pergunta)
{
    while (true)
    {
        cout << pergunta << flush;
        string linha;
        if (!getline(cin, linha))
        {
            terminar = true;   // Acabou a entrada: nao ha mais nada a ler
            return 0;
        }
        stringstream ss(linha);
        int valor;
        string resto;
        if (ss >> valor && !(ss >> resto))
            return valor;
        cout << "  Escreva um numero inteiro." << endl;
    }
}

float Simulador::Ler_Real(const string &pergunta)
{
    while (true)
    {
        cout << pergunta << flush;
        string linha;
        if (!getline(cin, linha))
        {
            terminar = true;
            return 0.0f;
        }
        // Aceita a virgula decimal portuguesa ("0,5")
        for (size_t i = 0; i < linha.size(); i++)
            if (linha[i] == ',')
                linha[i] = '.';
        stringstream ss(linha);
        float valor;
        string resto;
        if (ss >> valor && !(ss >> resto))
            return valor;
        cout << "  Escreva um numero (ex.: 2.5)." << endl;
    }
}

// Se a resposta ficar vazia, devolve 'omissao'; sem omissao, volta a perguntar.
string Simulador::Ler_Texto(const string &pergunta, const string &omissao)
{
    while (true)
    {
        cout << pergunta << flush;
        string linha;
        if (!getline(cin, linha))
        {
            terminar = true;
            return omissao;
        }
        if (!linha.empty())
            return linha;
        if (!omissao.empty())
            return omissao;
    }
}

Posicao Simulador::Ler_Posicao()
{
    Posicao p;
    p.x = Ler_Inteiro("Posicao X: ");
    p.y = Ler_Inteiro("Posicao Y: ");
    return p;
}
