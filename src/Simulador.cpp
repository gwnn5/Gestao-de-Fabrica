/**
 * @file Simulador.cpp
 * @brief Implementação da classe Simulador: ciclo hora a hora, painel,
 *        tecla M e menu.
 *
 * Ler uma tecla sem parar o programa não existe em C++ standard, por isso as
 * funções de teclado, pausa e cores têm duas versões: Windows (conio.h e
 * windows.h) e Linux/macOS (termios). Só uma delas é compilada.
 */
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
// TECLADO, PAUSA E CORES
// Ler uma tecla sem parar o programa nao existe em C++ standard, por isso
// estas funcoes dependem do sistema operativo. No Windows (Code::Blocks)
// usa-se conio.h; em Linux/macOS usa-se o terminal em modo imediato.
// ==============================================================================

#ifdef _WIN32
// No Windows o _getch ja le teclas sem esperar pelo Enter: nada a mudar.
/// @brief Liga ou desliga a leitura imediata de teclas (no Windows não é preciso fazer nada).
static void Modo_Tecla_Imediata(bool) {}
/// @brief Indica se há uma tecla carregada à espera de ser lida.
/// @return true se houver uma tecla disponível.
static bool Tecla_Disponivel() { return _kbhit() != 0; }
/// @brief Lê uma tecla sem esperar pelo Enter.
/// @return Código da tecla.
static int Ler_Tecla() { return _getch(); }
/// @brief Espera um tempo sem gastar processador.
/// @param ms Milissegundos a esperar.
static void Esperar_ms(int ms) { Sleep(ms); }

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004   // Falta nos headers do MinGW mais antigos
#endif

/**
 * @brief Liga as cores na consola.
 *
 * A consola do Windows 10/11 só percebe os códigos de cor (e o de limpar
 * o ecrã) depois de ligado o modo de terminal virtual.
 * @return false se não for possível (ex.: a saída foi redirecionada para um ficheiro).
 */
static bool Ativar_Cores()
{
    HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    if (consola == INVALID_HANDLE_VALUE || !GetConsoleMode(consola, &modo))
        return false;   // A saida nao e uma consola (ex.: foi redirecionada para um ficheiro)
    return SetConsoleMode(consola, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
}

#else
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>

static struct termios terminal_original;   ///< Configuração do terminal antes da simulação (Linux/macOS).
static bool terminal_alterado = false;     ///< true enquanto o terminal está em modo de tecla imediata.

/**
 * @brief Liga ou desliga a leitura imediata de teclas.
 *
 * Durante a simulação o terminal entrega cada tecla logo que é carregada,
 * sem a mostrar; no menu volta ao modo normal (linha a linha, com eco).
 * No Windows esta função não faz nada, porque o _getch já lê sem esperar pelo Enter.
 * @param ativo true para o modo de tecla imediata; false para o modo normal.
 */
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

/**
 * @brief Indica se há uma tecla carregada à espera de ser lida, sem bloquear.
 *
 * No Windows usa _kbhit(); em Linux/macOS usa select() com tempo de espera zero.
 * @return true se houver uma tecla disponível.
 */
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

/**
 * @brief Lê uma tecla sem esperar pelo Enter.
 *
 * No Windows usa _getch(); em Linux/macOS lê um carácter do terminal.
 * @return Código da tecla, ou -1 se a entrada tiver acabado.
 */
static int Ler_Tecla()
{
    char c;
    if (read(STDIN_FILENO, &c, 1) == 1)
        return c;
    return -1;   // Fim da entrada
}

/**
 * @brief Espera um tempo sem gastar processador (Sleep no Windows, usleep em Linux/macOS).
 * @param ms Milissegundos a esperar.
 */
static void Esperar_ms(int ms) { usleep(ms * 1000); }

/**
 * @brief Liga as cores na consola.
 *
 * Os terminais de Linux/macOS já percebem as cores; só não se usam
 * quando a saída vai para um ficheiro em vez do ecrã. No Windows é
 * preciso ligar o modo de terminal virtual.
 * @return true se a saída for um terminal que aceita cores.
 */
static bool Ativar_Cores() { return isatty(STDOUT_FILENO) != 0; }
#endif

// ==============================================================================
// AJUDAS PARA O PAINEL E O MENU
// As cores (COR_VERDE, ...) estao no uteis.h, porque a Fabrica tambem as usa.
// ==============================================================================

static const int LARGURA = 78;   ///< Largura das linhas do painel.

/**
 * @brief Linha horizontal com a largura do painel.
 * @param c Carácter usado para desenhar a linha (ex.: '=' ou '-').
 * @return Texto com LARGURA caracteres iguais.
 */
static string Linha(char c)
{
    return string(LARGURA, c);
}

/**
 * @brief Texto de um estado de motor, para mostrar no painel e no menu.
 * @param e Estado do motor.
 * @return "STOP", "START", "RUN" ou "AVARIADO".
 */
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

/**
 * @brief Cor de uma linha de aviso, conforme a gravidade do que diz.
 * @param linha Texto do aviso.
 * @return Vermelho (avaria, VERMELHO, míssil, fumo), amarelo (AMARELO, alerta,
 *         humidade, luz), ciano (eventos ">>") ou a cor normal.
 */
static const char *Cor_Do_Aviso(const string &linha)
{
    if (linha.find("VERMELHO") != string::npos || linha.find("AVARIOU") != string::npos ||
        linha.find("MISSIL") != string::npos || linha.find("FUMO") != string::npos)
        return COR_VERMELHO;
    if (linha.find("AMARELO") != string::npos || linha.find("ALERTA") != string::npos ||
        linha.find("Humidade") != string::npos || linha.find("Luz") != string::npos)
        return COR_AMARELO;
    if (linha.find(">>") != string::npos)
        return COR_CIANO;
    return COR_NORMAL;
}

/**
 * @brief Escreve uma linha do menu: duas colunas dentro da caixa.
 * @param esquerda Texto da coluna da esquerda.
 * @param direita Texto da coluna da direita.
 */
static void Linha_Menu(const string &esquerda, const string &direita)
{
    cout << "  | " << setw(32) << left << esquerda
         << "| " << setw(31) << left << direita << "|" << endl;
}

/// @brief Escreve a borda horizontal da caixa do menu.
static void Borda_Menu()
{
    cout << "  +" << string(66, '-') << "+" << endl;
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
    cores = Ativar_Cores();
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

    // A fabrica tal como foi carregada, seguida das instrucoes
    cout << endl;
    fab->Listar(cout, cores);
    cout << Linha('-') << endl;
    cout << Cor(COR_NEGRITO) << "  SIMULACAO" << Cor(COR_NORMAL) << endl;
    cout << "  - O ecra e atualizado a cada hora simulada (de noite passa mais depressa)." << endl;
    cout << "  - Carregue na tecla M a qualquer momento para abrir o menu." << endl;
    cout << "  - O estado e gravado a cada hora em " << fich_simulador
         << " (para o simulador grafico)." << endl;
    cout << Linha('=') << endl;
    Ler_Texto("Carregue Enter para comecar a simulacao...", " ");

    Modo_Tecla_Imediata(true);
    while (!terminar)
    {
        Executar_Hora_Atual();

        // Com a fabrica fechada nada trabalha: a noite passa 4 vezes mais depressa
        int espera = fab->Esta_Aberta(hora) ? pausa_ms : pausa_ms / 4;
        if (!fab->Esta_Desligada() && Esperar_Tecla_M(espera))
            Menu();

        // Um alerta de míssil desliga a fábrica por completo: acaba a simulação
        if (fab->Esta_Desligada())
        {
            cout << endl << Cor(COR_VERMELHO) << Cor(COR_NEGRITO)
                 << "*** A fabrica foi desligada por um alerta de missil. ***" << Cor(COR_NORMAL) << endl
                 << "O estado ficou guardado em Estado.txt; ao reabrir o programa pode retoma-lo." << endl;
            terminar = true;
        }

        Avancar_Relogio();
    }
    Modo_Tecla_Imediata(false);
    cout << "Simulacao terminada." << endl;
}

// Simula a hora atual e mostra o painel dessa hora.
void Simulador::Executar_Hora_Atual()
{
    // Durante a hora a fabrica escreve avisos ao gestor (e a abertura e o
    // fecho) no cout. O rdbuf desvia o cout para a string 'eventos' enquanto
    // isso acontece, para esses avisos aparecerem no fundo do painel.
    stringstream eventos;
    streambuf *ecra = cout.rdbuf(eventos.rdbuf());

    int avisos = fab->Executar_Hora(hora, dia);

    // Estado atual para o simulador grafico
    fab->Relatorio(fich_simulador);

    // Ao fecho, guarda o relatorio do dia (com o consumo total)
    if (hora == fab->Get_Hora_Fecho())
    {
        fab->Relatorio(fich_relatorio);
        cout << "  >> Relatorio do dia " << dia << " guardado em " << fich_relatorio << endl;
    }

    cout.rdbuf(ecra);   // O cout volta a escrever no ecra
    Mostrar_Painel(eventos.str(), avisos);
}

// Mostra o estado da fabrica numa so pagina: cabecalho, motores, sensores
// e os avisos desta hora.
void Simulador::Mostrar_Painel(const string &eventos, int avisos)
{
    // O painel e montado todo numa string e so depois vai para o ecra,
    // de uma vez, para o ecra nao "piscar" enquanto e escrito.
    stringstream p;
    User *ut = fab->Get_Utilizador_Atual();
    bool aberta = fab->Esta_Aberta(hora);

    // ---------- Cabecalho ----------
    p << Linha('=') << endl;
    p << Cor(COR_NEGRITO) << "  " << fab->Get_Nome() << Cor(COR_NORMAL)
      << "    Dia " << dia << "  " << setw(2) << setfill('0') << hora << ":00" << setfill(' ') << "  "
      << Cor(aberta ? COR_VERDE : COR_CINZA) << (aberta ? "ABERTA" : "FECHADA") << Cor(COR_NORMAL)
      << " (" << fab->Get_Hora_Abertura() << "h-" << fab->Get_Hora_Fecho() << "h)"
      << "    Utilizador: " << ut->Get_Nome() << " (" << ut->Get_Tipo() << ")" << endl;
    p << Linha('=') << endl;

    // ---------- Motores e sensores (tabelas da Fabrica) ----------
    fab->Listar_Tabela(p, cores);

    // ---------- Avisos desta hora ----------
    p << Linha('-') << endl;
    p << Cor(COR_NEGRITO) << "  AVISOS DESTA HORA" << Cor(COR_NORMAL);
    if (avisos > 0)
        p << " (" << avisos << " ao gestor)";
    p << endl;

    const string prefixo = "[AVISO AO GESTOR] ";
    stringstream texto(eventos);
    string linha;
    bool algum = false;
    while (getline(texto, linha))
    {
        if (linha.empty())
            continue;
        // O titulo ja diz que sao avisos: troca o prefixo por um '!'
        size_t pos = linha.find(prefixo);
        if (pos != string::npos)
            linha = "  ! " + linha.substr(pos + prefixo.size());
        p << Cor(Cor_Do_Aviso(linha)) << linha << Cor(COR_NORMAL) << endl;
        algum = true;
    }
    if (!algum)
        p << Cor(COR_CINZA) << "    Nada a assinalar." << Cor(COR_NORMAL) << endl;

    // ---------- Rodape ----------
    p << Linha('=') << endl;
    p << "  " << Cor(COR_NEGRITO) << "[M]" << Cor(COR_NORMAL) << " Menu        1 hora = "
      << fixed << setprecision(1) << pausa_ms / 1000.0 << " s (de noite "
      << pausa_ms / 4000.0 << " s), muda no menu 15" << endl;

    Limpar_Ecra();
    cout << p.str() << flush;
}

void Simulador::Limpar_Ecra()
{
    if (cores)
        cout << "\033[2J\033[H";   // Apaga o ecra e poe o cursor no canto de cima
    else
        cout << endl;              // Saida para ficheiro: so separa as horas
}

string Simulador::Cor(const char *codigo) const
{
    if (cores)
        return codigo;
    return "";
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
bool Simulador::Esperar_Tecla_M(int ms)
{
    int passos = ms / 50;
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
    stringstream titulo, quem;
    titulo << "MENU (simulacao em pausa)          Dia " << dia << ", "
           << setw(2) << setfill('0') << hora << ":00";
    quem << "Utilizador: " << ut->Get_Nome() << " (" << ut->Get_Tipo() << ")";

    cout << endl;
    Borda_Menu();
    cout << "  | " << Cor(COR_NEGRITO) << setw(64) << left << titulo.str() << Cor(COR_NORMAL) << " |" << endl;
    cout << "  | " << setw(64) << left << quem.str() << " |" << endl;
    Borda_Menu();
    Linha_Menu("CONSULTAR",                    "MOTORES");
    Linha_Menu("   1  Estado da fabrica",      "   4  Desligar um motor");
    Linha_Menu("   2  Motores de um tipo",     "   5  Ligar um motor");
    Linha_Menu("   3  Estado de um motor",     "  10  Manutencao");
    Linha_Menu("  11  Rankings",               "");
    Linha_Menu("  16  Historico de avisos",    "FICHEIROS");
    Linha_Menu("",                             "  12  Relatorio XML");
    Linha_Menu("ADICIONAR / REMOVER",          "  13  Listagem HTML");
    Linha_Menu("   6  Adicionar motor",        "");
    Linha_Menu("   7  Adicionar sensor",       "OUTROS");
    Linha_Menu("   8  Adicionar utilizador",   "  14  Utilizadores / trocar");
    Linha_Menu("   9  Remover",                "  15  Velocidade");
    Linha_Menu("",                             "  17  Testar um aviso");
    Borda_Menu();
    Linha_Menu("   0  Continuar a simulacao",  "  99  Sair do programa");
    Borda_Menu();

    int opcao = Ler_Inteiro("  Opcao: ");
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
                fab->Listar(cout, cores);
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
    cout << "Cada hora simulada demora agora " << pausa_ms << " ms (de noite "
         << pausa_ms / 4 << " ms)." << endl;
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
