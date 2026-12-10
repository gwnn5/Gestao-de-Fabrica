/**
 * @file Fabrica.cpp
 * @brief Implementação da classe Fabrica: gestão, Load do XML, relatórios,
 *        rankings, simulação de cada hora e reações aos avisos dos sensores.
 */
#include "Fabrica.h"
#include "uteis.h"
#include "Motor.h"
#include "Sensor.h"
#include "MotorCombustao.h"
#include "MotorEletrico.h"
#include "MotorInducao.h"
#include "SensorHumidade.h"
#include "SensorLuz.h"
#include "SensorFumo.h"
#include "SensorMissil.h"
#include "SensorTemperatura.h"
#include "SensorFogo.h"
#include "pugixml.hpp"   // Biblioteca para ler XML (pugixml.org, licença MIT)
#include <fstream>
#include <iostream>
#include <cstdlib>   // rand(), usado na Manutenção
#include <cctype>    // toupper
#include <cmath>     // sqrt, para a distância no aviso de humidade
#include <sstream>
#include <iomanip>
#include <map>
#include <utility>

using namespace std;

// ==============================================================================
// FUNÇÕES AUXILIARES (enums para texto)
// ==============================================================================

/**
 * @brief Converte o enumerador ESTADO_MOTOR para o texto usado no XML do simulador.
 * @param e Estado do motor (STOP, START, RUN, AVARIADO).
 * @return Texto exato exigido pelas tags do simulador gráfico.
 */
string EstadoParaString(ESTADO_MOTOR e) {
    switch(e) {
        case STOP: return "STOP";
        case START: return "START";
        case RUN: return "RUN";
        case AVARIADO: return "AVARIADO";
        default: return "STOP";
    }
}

/**
 * @brief Converte o enumerador CLASSE_TEMP para o texto de cor usado no XML do simulador.
 * @param c Classe de temperatura do motor (VERDE, AMARELO, VERMELHO).
 * @return Cor correspondente, para visualização no simulador.
 */
string CorParaString(CLASSE_TEMP c) {
    switch(c) {
        case VERDE: return "VERDE";
        case AMARELO: return "AMARELO";
        case VERMELHO: return "VERMELHO";
        default: return "VERDE";
    }
}

// ==============================================================================
// GESTÃO DA FÁBRICA
// ==============================================================================

// Cria a fábrica com valores por omissão (o Load substitui-os pelos do XML).
// ut: Utilizador que está a operar o sistema.
Fabrica::Fabrica(User *ut)
{
    utilizadorAtual = ut;
    utilizadorInicial = ut;
    Nome = "Sem nome";
    Hora_abertura.horas = 8;
    Hora_abertura.minutos = 0;
    Hora_encerramento.horas = 18;
    Hora_encerramento.minutos = 0;
    Vizinhanca = 0;
    Dimensao.x = 100;
    Dimensao.y = 120;

    // Faixas e probabilidades por omissao (substituidas pelos valores do XML no Load)
    limElet = { {0, 80}, {81, 100}, {101, 500} };
    limComb = { {0, 80}, {81, 100}, {101, 250} };
    limInd  = { {0, 50}, {51, 70},  {71, 100} };
    probElet = 0.01f;
    probComb = 0.1f;
    probInd  = 1.0f;

    diaAtual = 1;
    horaAtual = -1;
    desligada = false;
    videoSaidas = "videos/saidas.mp4";
    videoBoaNoite = "videos/boa_noite.mp4";
    videoAbrigos = "videos/abrigos.mp4";
}

// Liberta a memória de todos os motores e sensores da fábrica.
Fabrica::~Fabrica()
{
    list<Motor *>::iterator itM;
    for (itM = listaMotores.begin(); itM != listaMotores.end(); itM++)
        delete *itM;
    listaMotores.clear();

    list<Sensor *>::iterator itS;
    for (itS = listaSensores.begin(); itS != listaSensores.end(); itS++)
        delete *itS;
    listaSensores.clear();

    // Os utilizadores adicionados com Add também pertencem à fábrica
    // (o utilizador inicial não está nesta lista)
    list<User *>::iterator itU;
    for (itU = listaUsers.begin(); itU != listaUsers.end(); itU++)
        delete *itU;
    listaUsers.clear();
}

// ---------- Setters (usados pelo Load) ----------
void Fabrica::Set_Nome(string n) { Nome = n; }

void Fabrica::Set_Horas(Hora abertura, Hora encerramento)
{
    Hora_abertura = abertura;
    Hora_encerramento = encerramento;
}

void Fabrica::Set_Vizinhanca(int v) { Vizinhanca = v; }
void Fabrica::Set_Dimensao(Posicao d) { Dimensao = d; }
string Fabrica::Get_Nome() const { return Nome; }

// Procura um motor pelo ID.
// Devolve apontador para o motor, ou NULL se não existir.
Motor *Fabrica::Procurar_Motor(int id)
{
    list<Motor *>::iterator it;
    for (it = listaMotores.begin(); it != listaMotores.end(); it++)
    {
        if ((*it)->Get_Id() == id)
            return *it;
    }
    return NULL;
}

// Procura um sensor pelo ID.
// Devolve apontador para o sensor, ou NULL se nao existir.
Sensor *Fabrica::Procurar_Sensor(int id)
{
    list<Sensor *>::iterator it;
    for (it = listaSensores.begin(); it != listaSensores.end(); it++)
    {
        if ((*it)->Get_Id() == id)
            return *it;
    }
    return NULL;
}

// true se já existir um motor ou sensor com este ID
// (motores e sensores partilham a mesma numeração no XML).
bool Fabrica::Id_Existe(int id)
{
    return Procurar_Motor(id) != NULL || Procurar_Sensor(id) != NULL;
}

// Adiciona um utilizador, respeitando as regras:
//  - o utilizador atual tem de poder adicionar (Admin ou Normal);
//  - não pode haver dois utilizadores com o mesmo ID;
//  - só um Admin pode criar outro Admin (um Normal não pode dar a
//    alguém mais permissões do que as que ele próprio tem).
// Se for aceite, a fábrica fica dona do utilizador.
bool Fabrica::Add(User *ut)
{
    if (ut == NULL || utilizadorAtual == NULL || !utilizadorAtual->PodeAdicionar())
        return false;
    if (Procurar_User(ut->Get_Id()) != NULL)
        return false;
    if (ut->Get_Tipo() == "ADMIN" && utilizadorAtual->Get_Tipo() != "ADMIN")
        return false;
    listaUsers.push_back(ut);
    return true;
}

// Adiciona um motor, se o utilizador atual tiver permissão e o ID for novo.
bool Fabrica::Add(Motor *m)
{
    if (m == NULL || utilizadorAtual == NULL || !utilizadorAtual->PodeAdicionar())
        return false;
    if (Id_Existe(m->Get_Id()))
        return false;
    listaMotores.push_back(m);
    m->Atribuir_Fabrica(this);
    return true;
}

// Adiciona um sensor, se o utilizador atual tiver permissão e o ID for novo.
bool Fabrica::Add(Sensor *s)
{
    if (s == NULL || utilizadorAtual == NULL || !utilizadorAtual->PodeAdicionar())
        return false;
    if (Id_Existe(s->Get_Id()))
        return false;
    listaSensores.push_back(s);
    s->Atribuir_Fabrica(this);
    return true;
}

// Remove um sensor da fabrica e liberta a sua memoria,
// caso o utilizador atual tenha permissao para remover (apenas Admin).
bool Fabrica::Remover(Sensor *s)
{
    if (s == NULL || utilizadorAtual == NULL || !utilizadorAtual->PodeRemover())
        return false;

    list<Sensor *>::iterator it;
    for (it = listaSensores.begin(); it != listaSensores.end(); it++)
    {
        if (*it == s)
        {
            sensorEmAlerta.erase(s->Get_Id());
            delete *it;
            listaSensores.erase(it);
            return true;
        }
    }
    return false;
}

// Remove um motor da fábrica e liberta a sua memória (apenas Admin).
bool Fabrica::Remover(Motor *m)
{
    if (m == NULL || utilizadorAtual == NULL || !utilizadorAtual->PodeRemover())
        return false;

    list<Motor *>::iterator it;
    for (it = listaMotores.begin(); it != listaMotores.end(); it++)
    {
        if (*it == m)
        {
            ultimaClasse.erase(m->Get_Id());
            delete *it;
            listaMotores.erase(it);
            return true;
        }
    }
    return false;
}

// Remove um utilizador e liberta a sua memória (apenas Admin).
// Não deixa remover quem está a operar nem quem criou a fábrica,
// para o sistema nunca ficar sem utilizador.
bool Fabrica::Remover(User *ut)
{
    if (ut == NULL || utilizadorAtual == NULL || !utilizadorAtual->PodeRemover())
        return false;
    if (ut == utilizadorAtual || ut == utilizadorInicial)
        return false;

    list<User *>::iterator it;
    for (it = listaUsers.begin(); it != listaUsers.end(); it++)
    {
        if (*it == ut)
        {
            delete *it;
            listaUsers.erase(it);
            return true;
        }
    }
    return false;
}

// Procura um utilizador pelo ID, incluindo o que criou a fábrica.
User *Fabrica::Procurar_User(int id)
{
    if (utilizadorInicial != NULL && utilizadorInicial->Get_Id() == id)
        return utilizadorInicial;

    list<User *>::iterator it;
    for (it = listaUsers.begin(); it != listaUsers.end(); it++)
    {
        if ((*it)->Get_Id() == id)
            return *it;
    }
    return NULL;
}

// Muda o utilizador atual. As permissões passam a ser as do novo utilizador.
bool Fabrica::Trocar_Utilizador(int id)
{
    User *ut = Procurar_User(id);
    if (ut == NULL)
        return false;
    utilizadorAtual = ut;
    return true;
}

// Escreve todos os utilizadores, marcando o atual com '*'.
void Fabrica::Listar_Utilizadores(ostream &f)
{
    f << "--- Utilizadores ---" << endl;
    if (utilizadorInicial != NULL)
    {
        f << (utilizadorInicial == utilizadorAtual ? " * " : "   ")
          << "ID: " << utilizadorInicial->Get_Id() << " | " << utilizadorInicial->Get_Nome()
          << " | " << utilizadorInicial->Get_Tipo() << endl;
    }
    list<User *>::iterator it;
    for (it = listaUsers.begin(); it != listaUsers.end(); it++)
    {
        f << (*it == utilizadorAtual ? " * " : "   ")
          << "ID: " << (*it)->Get_Id() << " | " << (*it)->Get_Nome()
          << " | " << (*it)->Get_Tipo() << endl;
    }
}

// Desliga (STOP) o motor com o ID indicado, se existir.
void Fabrica::Desligar(int id_motor)
{
    Motor *m = Procurar_Motor(id_motor);
    if (m != NULL)
        m->Stop();
}

// Devolve o estado de um motor (STOP se não existir).
ESTADO_MOTOR Fabrica::Get_Estado(int id_motor)
{
    Motor *m = Procurar_Motor(id_motor);
    if (m != NULL)
        return m->Get_Estado();
    return STOP;
}

// Lista a fábrica: nome, horário, motores e sensores.
// f: Stream de saída (por omissão, o ecrã).
// ---------- Ajudas para as tabelas do Listar ----------

/**
 * @brief Código de cor ANSI, só quando se usam cores.
 * @param cores true se a saída aceita cores.
 * @param codigo Código da cor (ex.: COR_VERDE).
 * @return O próprio código, ou "" quando não se usam cores (ex.: ficheiro).
 */
static string Cor(bool cores, const char *codigo)
{
    if (cores)
        return codigo;
    return "";
}

/**
 * @brief Cor usada na tabela para o estado de um motor.
 * @param e Estado do motor.
 * @return Verde para RUN, ciano para START, cinzento para STOP e vermelho para AVARIADO.
 */
static const char *Cor_Do_Estado(ESTADO_MOTOR e)
{
    switch (e)
    {
        case RUN:      return COR_VERDE;
        case START:    return COR_CIANO;
        case STOP:     return COR_CINZA;
        case AVARIADO: return COR_VERMELHO;
    }
    return COR_NORMAL;
}

/**
 * @brief Cor usada na tabela para a classe de temperatura de um motor.
 * @param c Classe de temperatura.
 * @return Código ANSI da cor com o mesmo nome (verde, amarelo ou vermelho).
 */
static const char *Cor_Da_Classe(CLASSE_TEMP c)
{
    switch (c)
    {
        case VERDE:    return COR_VERDE;
        case AMARELO:  return COR_AMARELO;
        case VERMELHO: return COR_VERMELHO;
    }
    return COR_NORMAL;
}

/**
 * @brief Nome curto de um tipo, para as tabelas.
 * @param tipo Etiqueta do XML (ex.: "MCOMBUSTAO", "SHUMIDADE").
 * @return Nome sem a primeira letra e em minúsculas (ex.: "Combustao", "Humidade").
 */
static string Nome_Do_Tipo(const string &tipo)
{
    if (tipo.size() < 2)
        return tipo;
    string nome = tipo.substr(1);   // Tira o M ou o S do início
    for (size_t i = 1; i < nome.size(); i++)
        nome[i] = (char)tolower((unsigned char)nome[i]);
    return nome;
}

/**
 * @brief Corta um texto para caber numa coluna da tabela.
 * @param texto Texto original.
 * @param maximo Número máximo de caracteres.
 * @return O texto, com no máximo 'maximo' caracteres.
 */
static string Cortar(const string &texto, size_t maximo)
{
    if (texto.size() <= maximo)
        return texto;
    return texto.substr(0, maximo);
}

void Fabrica::Listar(ostream &f, bool cores)
{
    f << string(78, '=') << endl;
    f << Cor(cores, COR_NEGRITO) << "  " << Nome << Cor(cores, COR_NORMAL)
      << "    Horario: " << Hora_abertura.horas << "h - " << Hora_encerramento.horas << "h"
      << "    Dimensao: " << Dimensao.x << " x " << Dimensao.y << endl;
    f << string(78, '=') << endl;
    Listar_Tabela(f, cores);
}

void Fabrica::Listar_Tabela(ostream &f, bool cores)
{
    // O setw/left/right mudam o formato do stream: guarda-se o original
    // para o repor no fim e não estragar o que se escreve a seguir
    ios::fmtflags formato = f.flags();

    // ---------- Motores ----------
    f << Cor(cores, COR_NEGRITO) << "  MOTORES (" << listaMotores.size() << ")" << Cor(cores, COR_NORMAL)
      << "   " << Contar_Motores(RUN) + Contar_Motores(START) << " a trabalhar, "
      << Contar_Motores(STOP) << " parados, "
      << Contar_Motores(AVARIADO) << " avariados    Consumo: " << Consumo_Atual() << " /h" << endl;
    f << Cor(cores, COR_CINZA) << "  " << setw(4) << right << "ID" << "  " << setw(11) << left << "Tipo"
      << "  " << setw(13) << left << "Marca" << "  " << setw(7) << left << "Posicao"
      << "  " << setw(5) << right << "Temp." << "  " << setw(9) << left << "Estado"
      << "  Cor" << Cor(cores, COR_NORMAL) << endl;
    if (listaMotores.empty())
        f << "    (sem motores)" << endl;

    list<Motor *>::iterator itM;
    for (itM = listaMotores.begin(); itM != listaMotores.end(); itM++)
    {
        Motor *m = *itM;
        stringstream pos;
        pos << m->Get_Pos().x << "," << m->Get_Pos().y;
        f << "  " << setw(4) << right << m->Get_Id()
          << "  " << setw(11) << left << Nome_Do_Tipo(m->Get_Tipo())
          << "  " << setw(13) << left << Cortar(m->Get_Marca(), 13)
          << "  " << setw(7) << left << pos.str()
          << "  " << setw(5) << right << (int)m->Get_Temperatura() << "  "
          << Cor(cores, Cor_Do_Estado(m->Get_Estado())) << setw(9) << left << m->GetEstadoString()
          << Cor(cores, COR_NORMAL) << "  "
          << Cor(cores, Cor_Da_Classe(m->Get_Classe_Temp())) << m->GetCorString()
          << Cor(cores, COR_NORMAL) << endl;
    }

    // ---------- Sensores ----------
    // As linhas são montadas primeiro, para o título poder dizer quantos há em alerta
    stringstream linhas;
    int em_alerta = 0, avariados = 0;
    list<Sensor *>::iterator itS;
    for (itS = listaSensores.begin(); itS != listaSensores.end(); itS++)
    {
        Sensor *s = *itS;
        string estado = "OK";
        const char *cor = COR_VERDE;
        if (s->Get_Valor() == -1)
        {
            estado = "AVARIADO";
            cor = COR_VERMELHO;
            avariados++;
        }
        else if (s->Em_Alerta())
        {
            estado = "ALERTA";
            cor = COR_AMARELO;
            em_alerta++;
        }
        stringstream pos;
        pos << s->Get_Pos().x << "," << s->Get_Pos().y;
        linhas << "  " << setw(4) << right << s->Get_Id()
               << "  " << setw(11) << left << Nome_Do_Tipo(s->Get_Tipo())
               << "  " << setw(13) << left << Cortar(s->Get_Marca(), 13)
               << "  " << setw(7) << left << pos.str()
               << "  " << setw(6) << right << s->GetValorAtualString()
               << "  " << setw(5) << right << s->Get_Aviso() << "  "
               << Cor(cores, cor) << estado << Cor(cores, COR_NORMAL) << endl;
    }

    f << endl << Cor(cores, COR_NEGRITO) << "  SENSORES (" << listaSensores.size() << ")"
      << Cor(cores, COR_NORMAL) << "   " << em_alerta << " em alerta, " << avariados << " avariados" << endl;
    f << Cor(cores, COR_CINZA) << "  " << setw(4) << right << "ID" << "  " << setw(11) << left << "Tipo"
      << "  " << setw(13) << left << "Marca" << "  " << setw(7) << left << "Posicao"
      << "  " << setw(6) << right << "Valor" << "  " << setw(5) << right << "Aviso"
      << "  Estado" << Cor(cores, COR_NORMAL) << endl;
    if (listaSensores.empty())
        f << "    (sem sensores)" << endl;
    f << linhas.str();

    f.flags(formato);
}

/**
 * @brief Converte um texto para maiúsculas (para comparar tipos sem ligar a maiúsculas).
 * @param s Texto original.
 * @return O texto em maiúsculas.
 */
static string Maiusculas(string s)
{
    for (size_t i = 0; i < s.size(); i++)
        s[i] = (char)toupper((unsigned char)s[i]);
    return s;
}

// Lista os motores de um tipo e devolve-os numa lista nova.
// Aceita a etiqueta do XML ("MCOMBUSTAO") ou só o nome ("combustao").
// Quem chama faz delete da lista devolvida, mas nunca dos motores,
// que continuam a pertencer à fábrica.
list<Motor *> *Fabrica::Listar_Tipo(string Tipo, ostream &f)
{
    string tipo = Maiusculas(Tipo);
    if (tipo.empty() || tipo[0] != 'M')
        tipo = "M" + tipo;

    list<Motor *> *resultado = new list<Motor *>();
    list<Motor *>::iterator it;
    for (it = listaMotores.begin(); it != listaMotores.end(); it++)
    {
        if ((*it)->Get_Tipo() == tipo)
            resultado->push_back(*it);
    }

    f << "--- Motores do tipo " << tipo << " (" << resultado->size() << ") ---" << endl;
    for (it = resultado->begin(); it != resultado->end(); it++)
        (*it)->Mostrar(f);

    return resultado;
}

// Cria um motor do tipo indicado com as faixas de temperatura e a
// probabilidade de avaria desse tipo. Temp_Aviso é o início do AMARELO
// e Temp_Paragem o início do VERMELHO (o XML só dá as faixas).
Motor *Fabrica::Criar_Motor(string tipo, int id, string marca, Posicao p, float consumo)
{
    tipo = Maiusculas(tipo);
    Motor *m = NULL;
    LimitesTemp lim;

    if (tipo == "MCOMBUSTAO")
    {
        lim = limComb;
        m = new MotorCombustao(id, marca, p, consumo, lim.amarelo.minimo, lim.vermelho.minimo, probComb);
    }
    else if (tipo == "MELETRICO")
    {
        lim = limElet;
        m = new MotorEletrico(id, marca, p, consumo, lim.amarelo.minimo, lim.vermelho.minimo, probElet);
    }
    else if (tipo == "MINDUCAO")
    {
        lim = limInd;
        m = new MotorInducao(id, marca, p, consumo, lim.amarelo.minimo, lim.vermelho.minimo, probInd);
    }
    else
    {
        return NULL;
    }

    m->Set_Limites(lim);
    return m;
}

// Cria um sensor do tipo indicado (etiqueta do XML, ex.: "SHUMIDADE").
Sensor *Fabrica::Criar_Sensor(string tipo, int id, string marca, Posicao p,
                              float prob, float valor_aviso, float valor_atual)
{
    tipo = Maiusculas(tipo);
    if (tipo == "SHUMIDADE")    return new SensorHumidade(id, marca, p, prob, valor_aviso, valor_atual);
    if (tipo == "SLUZ")         return new SensorLuz(id, marca, p, prob, valor_aviso, valor_atual);
    if (tipo == "SFUMO")        return new SensorFumo(id, marca, p, prob, valor_aviso, valor_atual);
    if (tipo == "SMISSIL")      return new SensorMissil(id, marca, p, prob, valor_aviso, valor_atual);
    if (tipo == "STEMPERATURA") return new SensorTemperatura(id, marca, p, prob, valor_aviso, valor_atual);
    if (tipo == "SFOGO")        return new SensorFogo(id, marca, p, prob, valor_aviso, valor_atual);
    return NULL;
}

// ==============================================================================
// LOAD DO XML (biblioteca pugixml)
// A pugixml lê qualquer XML válido (espaços, comentários, atributos,
// ordem das tags), por isso o Load já não depende de o ficheiro estar
// escrito exatamente como o exemplo. Aqui só se convertem os textos.
// ==============================================================================

/**
 * @brief Tira espaços, tabs e mudanças de linha do início e do fim.
 * @param s Texto original.
 * @return O texto sem espaços nas pontas.
 */
static string Aparar(const string &s)
{
    size_t ini = s.find_first_not_of(" \t\r\n");
    if (ini == string::npos)
        return "";
    size_t fim = s.find_last_not_of(" \t\r\n");
    return s.substr(ini, fim - ini + 1);
}

/**
 * @brief Converte texto em inteiro. Aceita um '%' no fim ("85%" dá 85).
 * @param s Texto a converter.
 * @param valor Recebe o número lido (só é alterado se a conversão correr bem).
 * @return false se o texto não for um número inteiro.
 */
static bool Texto_Para_Int(string s, int &valor)
{
    s = Aparar(s);
    if (!s.empty() && s[s.size() - 1] == '%')
        s.erase(s.size() - 1);
    if (s.empty())
        return false;
    char *fim;
    long v = strtol(s.c_str(), &fim, 10);
    if (*fim != '\0')
        return false;
    valor = (int)v;
    return true;
}

/**
 * @brief Converte texto em número decimal. Aceita vírgula decimal ("0,5") e '%' no fim.
 * @param s Texto a converter.
 * @param valor Recebe o número lido (só é alterado se a conversão correr bem).
 * @return false se o texto não for um número.
 */
static bool Texto_Para_Float(string s, float &valor)
{
    s = Aparar(s);
    if (!s.empty() && s[s.size() - 1] == '%')
        s.erase(s.size() - 1);
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == ',')
            s[i] = '.';
    if (s.empty())
        return false;
    char *fim;
    double v = strtod(s.c_str(), &fim);
    if (*fim != '\0')
        return false;
    valor = (float)v;
    return true;
}

/**
 * @brief Converte um texto "a,b" em dois inteiros ("0, 80" dá 0 e 80; "100,120" dá 100 e 120).
 *
 * Usado nas faixas de temperatura, nas posições e na dimensão da fábrica.
 * @param s Texto a converter.
 * @param a Recebe o primeiro número.
 * @param b Recebe o segundo número.
 * @return false se o texto não tiver dois inteiros separados por vírgula.
 */
static bool Texto_Para_Par(const string &s, int &a, int &b)
{
    size_t virgula = s.find(',');
    if (virgula == string::npos)
        return false;
    int x, y;
    if (!Texto_Para_Int(s.substr(0, virgula), x) || !Texto_Para_Int(s.substr(virgula + 1), y))
        return false;
    a = x;
    b = y;
    return true;
}

// As funções Ler_* procuram a tag dentro de 'no'. Se ela faltar ou o valor
// estiver mal escrito, devolvem o valor por omissão e, quando 'avisar' é
// true, dizem onde está o problema ('onde', ex.: "MCOMBUSTAO 100").

/**
 * @brief Lê o texto de uma tag filha (sem espaços nas pontas).
 * @param no Nó XML onde procurar.
 * @param tag Nome da tag (ex.: "MARCA").
 * @param omissao Valor devolvido se a tag faltar.
 * @param onde Descrição do sítio, para a mensagem de aviso (ex.: "MCOMBUSTAO 100").
 * @param avisar true para escrever um aviso se a tag faltar.
 * @return O texto da tag, ou 'omissao'.
 */
static string Ler_Texto(pugi::xml_node no, const char *tag, const string &omissao,
                        const string &onde, bool avisar = true)
{
    pugi::xml_node t = no.child(tag);
    if (!t)
    {
        if (avisar)
            cout << "  Load: falta <" << tag << "> em " << onde << endl;
        return omissao;
    }
    return Aparar(t.child_value());
}

/**
 * @brief Lê um inteiro de uma tag filha.
 * @param no Nó XML onde procurar.
 * @param tag Nome da tag (ex.: "ID").
 * @param omissao Valor devolvido se a tag faltar ou não for um inteiro.
 * @param onde Descrição do sítio, para a mensagem de aviso.
 * @param avisar true para escrever um aviso em caso de problema.
 * @return O número lido, ou 'omissao'.
 */
static int Ler_Int(pugi::xml_node no, const char *tag, int omissao,
                   const string &onde, bool avisar = true)
{
    pugi::xml_node t = no.child(tag);
    int v;
    if (t && Texto_Para_Int(t.child_value(), v))
        return v;
    if (avisar)
    {
        if (!t)
            cout << "  Load: falta <" << tag << "> em " << onde << endl;
        else
            cout << "  Load: valor invalido em <" << tag << "> de " << onde
                 << ": '" << t.child_value() << "'" << endl;
    }
    return omissao;
}

/**
 * @brief Lê um número decimal de uma tag filha.
 * @param no Nó XML onde procurar.
 * @param tag Nome da tag (ex.: "CONSUMO_HORA").
 * @param omissao Valor devolvido se a tag faltar ou não for um número.
 * @param onde Descrição do sítio, para a mensagem de aviso.
 * @param avisar true para escrever um aviso em caso de problema.
 * @return O número lido, ou 'omissao'.
 */
static float Ler_Float(pugi::xml_node no, const char *tag, float omissao,
                       const string &onde, bool avisar = true)
{
    pugi::xml_node t = no.child(tag);
    float v;
    if (t && Texto_Para_Float(t.child_value(), v))
        return v;
    if (avisar)
    {
        if (!t)
            cout << "  Load: falta <" << tag << "> em " << onde << endl;
        else
            cout << "  Load: valor invalido em <" << tag << "> de " << onde
                 << ": '" << t.child_value() << "'" << endl;
    }
    return omissao;
}

/**
 * @brief Lê uma posição "x,y" de uma tag filha.
 * @param no Nó XML onde procurar.
 * @param tag Nome da tag (ex.: "POSICAO").
 * @param onde Descrição do sítio, para a mensagem de aviso.
 * @return A posição lida, ou (0, 0) se a tag faltar ou estiver mal escrita.
 */
static Posicao Ler_Posicao(pugi::xml_node no, const char *tag, const string &onde)
{
    Posicao p;
    p.x = 0;
    p.y = 0;
    pugi::xml_node t = no.child(tag);
    if (!t)
        cout << "  Load: falta <" << tag << "> em " << onde << endl;
    else if (!Texto_Para_Par(t.child_value(), p.x, p.y))
        cout << "  Load: valor invalido em <" << tag << "> de " << onde
             << ": '" << t.child_value() << "' (esperado \"x,y\")" << endl;
    return p;
}

/**
 * @brief Lê as faixas VERDE, AMARELO e VERMELHO e a probabilidade de avaria de um tipo de motor.
 *
 * Se o tipo não estiver definido no XML, ficam os valores por omissão.
 * @param def Nó DEFINICOES do XML.
 * @param tipo Etiqueta do tipo de motor (ex.: "MCOMBUSTAO").
 * @param lim Recebe as faixas de temperatura lidas.
 * @param prob Recebe a probabilidade de avaria lida.
 */
static void Ler_Definicao_Motor(pugi::xml_node def, const char *tipo, LimitesTemp &lim, float &prob)
{
    pugi::xml_node t = def.child(tipo);
    if (!t)
    {
        cout << "  Load: falta a definicao de <" << tipo << ">; ficam as faixas por omissao" << endl;
        return;
    }
    string onde = string("DEFINICOES/") + tipo;
    const char *faixas[] = { "VERDE", "AMARELO", "VERMELHO" };
    Faixa *destino[] = { &lim.verde, &lim.amarelo, &lim.vermelho };
    for (int i = 0; i < 3; i++)
    {
        string texto = Ler_Texto(t, faixas[i], "", onde);
        if (!texto.empty() && !Texto_Para_Par(texto, destino[i]->minimo, destino[i]->maximo))
            cout << "  Load: faixa invalida em <" << faixas[i] << "> de " << onde
                 << ": '" << texto << "'" << endl;
    }
    prob = Ler_Float(t, "PROB_AVARIA", prob, onde);
}

/**
 * @brief Indica se uma etiqueta do XML é um tipo de motor conhecido.
 * @param tipo Etiqueta do XML.
 * @return true para "MCOMBUSTAO", "MELETRICO" ou "MINDUCAO".
 */
static bool Tipo_Motor_Valido(const string &tipo)
{
    return tipo == "MCOMBUSTAO" || tipo == "MELETRICO" || tipo == "MINDUCAO";
}

/**
 * @brief Indica se uma etiqueta do XML é um tipo de sensor conhecido.
 * @param tipo Etiqueta do XML.
 * @return true para "SHUMIDADE", "SLUZ", "SFUMO", "SMISSIL", "STEMPERATURA" ou "SFOGO".
 */
static bool Tipo_Sensor_Valido(const string &tipo)
{
    return tipo == "SHUMIDADE" || tipo == "SLUZ" || tipo == "SFUMO" ||
           tipo == "SMISSIL" || tipo == "STEMPERATURA" || tipo == "SFOGO";
}

/**
 * @brief Converte o texto do XML ("RUN", "START", ...) no enum ESTADO_MOTOR.
 * @param s Texto do XML.
 * @return O estado correspondente (STOP se o texto não for reconhecido).
 */
static ESTADO_MOTOR Texto_Para_Estado(const string &s)
{
    if (s == "RUN")      return RUN;
    if (s == "START")    return START;
    if (s == "AVARIADO") return AVARIADO;
    return STOP;
}

/**
 * @brief Número da linha onde está uma posição do ficheiro (para as mensagens de erro do Load).
 * @param ficheiro Caminho do ficheiro XML.
 * @param offset Posição do erro, em bytes, dada pela pugixml.
 * @return Número da linha (a contar de 1).
 */
static int Linha_Do_Erro(const string &ficheiro, ptrdiff_t offset)
{
    ifstream in(ficheiro.c_str(), ios::binary);
    int linha = 1;
    char c;
    for (ptrdiff_t i = 0; i < offset && in.get(c); i++)
        if (c == '\n')
            linha++;
    return linha;
}

// Carrega a configuração da fábrica a partir de um ficheiro XML.
// Lê as definições (nome, horário, vizinhança, dimensão e faixas de
// temperatura de cada tipo de motor), cria os motores e os sensores
// e adiciona-os à fábrica com Add(). Também serve para carregar um
// estado guardado (Relatorio ou Estado.txt), porque usa as mesmas tags.
// ficheiro: Caminho do ficheiro XML.
// Devolve true se o ficheiro foi lido; false se não abriu ou é inválido.
bool Fabrica::Load(const string &ficheiro)
{
    pugi::xml_document doc;
    pugi::xml_parse_result resultado = doc.load_file(ficheiro.c_str());
    if (!resultado)
    {
        cout << "Erro no Load (" << ficheiro << "): " << resultado.description();
        if (resultado.status != pugi::status_file_not_found && resultado.status != pugi::status_io_error)
            cout << " (linha " << Linha_Do_Erro(ficheiro, resultado.offset) << ")";
        cout << endl;
        return false;
    }

    pugi::xml_node raiz = doc.child("DADOS");
    if (!raiz)
    {
        cout << "Erro no Load (" << ficheiro << "): falta a tag <DADOS>." << endl;
        return false;
    }

    // ---------- 1. Definições ----------
    pugi::xml_node def = raiz.child("DEFINICOES");
    if (!def)
    {
        cout << "  Load: falta <DEFINICOES>; ficam os valores por omissao" << endl;
    }
    else
    {
        Set_Nome(Ler_Texto(def, "NOME_EMPRESA", Nome, "DEFINICOES"));

        Hora abre, fecha;
        abre.horas = Ler_Int(def, "HORA_INICIO", Hora_abertura.horas, "DEFINICOES");
        abre.minutos = 0;
        fecha.horas = Ler_Int(def, "HORA_FECHO", Hora_encerramento.horas, "DEFINICOES");
        fecha.minutos = 0;
        Set_Horas(abre, fecha);

        Set_Vizinhanca(Ler_Int(def, "VIZINHANCA_AVISO", Vizinhanca, "DEFINICOES"));
        Set_Dimensao(Ler_Posicao(def, "DIMENSAO_FABRICA", "DEFINICOES"));

        // Guardadas na fábrica: o Criar_Motor usa-as para cada motor
        Ler_Definicao_Motor(def, "MCOMBUSTAO", limComb, probComb);
        Ler_Definicao_Motor(def, "MELETRICO", limElet, probElet);
        Ler_Definicao_Motor(def, "MINDUCAO", limInd, probInd);
    }

    // ---------- 2. Motores ----------
    int n_motores = 0;
    pugi::xml_node motores = raiz.child("MOTORES");
    if (!motores)
        cout << "  Load: falta <MOTORES>" << endl;
    for (pugi::xml_node n = motores.first_child(); n; n = n.next_sibling())
    {
        if (n.type() != pugi::node_element)
            continue;
        string tipo = n.name();
        if (!Tipo_Motor_Valido(tipo))
        {
            cout << "  Load: tipo de motor desconhecido <" << tipo << ">, ignorado" << endl;
            continue;
        }

        int id = Ler_Int(n, "ID", -1, tipo);
        if (id < 0)
        {
            cout << "  Load: motor <" << tipo << "> sem ID valido, ignorado" << endl;
            continue;
        }
        string onde = tipo + " " + to_string(id);
        string marca = Ler_Texto(n, "MARCA", "Sem marca", onde);
        Posicao p = Ler_Posicao(n, "POSICAO", onde);
        float consumo = Ler_Float(n, "CONSUMO_HORA", 0.0f, onde);

        Motor *m = Criar_Motor(tipo, id, marca, p, consumo);
        if (m == NULL)
        {
            cout << "  Load: tipo de motor desconhecido <" << tipo << ">, ignorado" << endl;
            continue;
        }

        // Estado atual: opcional (num ficheiro de configuração pode não existir)
        m->Set_Temperatura(Ler_Float(n, "VALOR_TEMP_ATUAL", 20.0f, onde, false));
        m->Set_Estado(Texto_Para_Estado(Ler_Texto(n, "ESTADO_ATUAL", "STOP", onde, false)));

        if (Add(m))
        {
            n_motores++;
        }
        else
        {
            cout << "  Load: motor " << id << " nao adicionado (ID repetido ou sem permissao)" << endl;
            delete m;   // Não entrou na fábrica: não pode ficar perdido em memória
        }
    }

    // ---------- 3. Sensores ----------
    int n_sensores = 0;
    pugi::xml_node sensores = raiz.child("SENSORES");
    if (!sensores)
        cout << "  Load: falta <SENSORES>" << endl;
    for (pugi::xml_node n = sensores.first_child(); n; n = n.next_sibling())
    {
        if (n.type() != pugi::node_element)
            continue;
        string tipo = n.name();
        if (!Tipo_Sensor_Valido(tipo))
        {
            cout << "  Load: tipo de sensor desconhecido <" << tipo << ">, ignorado" << endl;
            continue;
        }

        int id = Ler_Int(n, "ID", -1, tipo);
        if (id < 0)
        {
            cout << "  Load: sensor <" << tipo << "> sem ID valido, ignorado" << endl;
            continue;
        }
        string onde = tipo + " " + to_string(id);
        string marca = Ler_Texto(n, "MARCA", "Sem marca", onde);
        Posicao p = Ler_Posicao(n, "POSICAO", onde);
        float prob = Ler_Float(n, "PROB_AVARIA", 0.0f, onde);
        float aviso = Ler_Float(n, "VALOR_AVISO", 0.0f, onde);

        // Um estado guardado pode ter "AVARIA" no valor atual: volta a ser -1
        float atual = 0.0f;
        if (Ler_Texto(n, "VALOR_ATUAL", "", onde, false) == "AVARIA")
            atual = -1.0f;
        else
            atual = Ler_Float(n, "VALOR_ATUAL", 0.0f, onde);

        Sensor *s = Criar_Sensor(tipo, id, marca, p, prob, aviso, atual);
        if (s == NULL)
        {
            cout << "  Load: tipo de sensor desconhecido <" << tipo << ">, ignorado" << endl;
            continue;
        }
        if (Add(s))
        {
            n_sensores++;
        }
        else
        {
            cout << "  Load: sensor " << id << " nao adicionado (ID repetido ou sem permissao)" << endl;
            delete s;
        }
    }

    cout << "Load: " << n_motores << " motor(es) e " << n_sensores
         << " sensor(es) carregados de " << ficheiro << endl;
    return true;
}

/**
 * @brief Escreve o bloco de definições de um tipo de motor no formato esperado pelo simulador.
 * @param out Ficheiro XML aberto.
 * @param tag Etiqueta do tipo de motor (ex.: "MELETRICO").
 * @param lim Faixas de temperatura do tipo.
 * @param prob Probabilidade de avaria do tipo.
 */
static void Escrever_Definicao_Motor(ofstream &out, const string &tag, const LimitesTemp &lim, float prob)
{
    out << "\t\t<" << tag << ">\n";
    out << "\t\t\t<VERDE>" << lim.verde.minimo << ", " << lim.verde.maximo << "</VERDE>\n";
    out << "\t\t\t<AMARELO>" << lim.amarelo.minimo << ", " << lim.amarelo.maximo << "</AMARELO>\n";
    out << "\t\t\t<VERMELHO>" << lim.vermelho.minimo << ", " << lim.vermelho.maximo << "</VERMELHO>\n";
    out << "\t\t\t<PROB_AVARIA>" << prob << "</PROB_AVARIA>\n";
    out << "\t\t</" << tag << ">\n";
}

// Gera um relatorio em formato XML com o estado atual de todos os dispositivos da fabrica.
// Inclui o bloco DEFINICOES exigido pelo simulador grafico e o consumo diario de cada motor.
// fich_xml: O nome ou caminho do ficheiro XML a ser gerado (ex: "Relatorio.xml").
void Fabrica::Relatorio(string fich_xml) {
    ofstream out(fich_xml.c_str());
    if (!out.is_open()) {
        cout << "Erro ao criar o relatorio XML!" << endl;
        return;
    }

    float consumo_total_dia = 0.0f;

    // Inicio do documento XML com a tag raiz exigida pelo simulador
    out << "<DADOS>\n";

    // 1. Definicoes gerais da fabrica (obrigatorias para o simulador grafico)
    out << "\t<DEFINICOES>\n";
    out << "\t\t<NOME_EMPRESA>" << Nome << "</NOME_EMPRESA>\n";
    out << "\t\t<HORA_INICIO>" << Hora_abertura.horas << "</HORA_INICIO>\n";
    out << "\t\t<HORA_FECHO>" << Hora_encerramento.horas << "</HORA_FECHO>\n";
    out << "\t\t<VIZINHANCA_AVISO>" << Vizinhanca << "</VIZINHANCA_AVISO>\n";
    out << "\t\t<DIMENSAO_FABRICA>" << Dimensao.x << "," << Dimensao.y << "</DIMENSAO_FABRICA>\n";
    Escrever_Definicao_Motor(out, "MELETRICO", limElet, probElet);
    Escrever_Definicao_Motor(out, "MCOMBUSTAO", limComb, probComb);
    Escrever_Definicao_Motor(out, "MINDUCAO", limInd, probInd);
    out << "\t</DEFINICOES>\n";

    // 2. Exportacao dos dados referentes aos Motores
    out << "\t<MOTORES>\n";
    for (list<Motor *>::iterator itM = listaMotores.begin(); itM != listaMotores.end(); itM++) {
        Motor *m = *itM;
        out << "\t\t<" << m->Get_Tipo() << ">\n";
        out << "\t\t\t<ID>" << m->Get_Id() << "</ID>\n";
        out << "\t\t\t<MARCA>" << m->Get_Marca() << "</MARCA>\n";

        // Tags especificas e obrigatorias para o correto funcionamento do simulador
        out << "\t\t\t<VALOR_TEMP_ATUAL>" << m->Get_Temperatura() << "</VALOR_TEMP_ATUAL>\n";
        out << "\t\t\t<ESTADO_ATUAL>" << m->GetEstadoString() << "</ESTADO_ATUAL>\n";
        out << "\t\t\t<ESTADO_COR>" << m->GetCorString() << "</ESTADO_COR>\n";

        // O consumo do dia usa so as horas trabalhadas hoje (desde a abertura);
        // as horas totais continuam no relatorio para os rankings
        float consumo_motor_dia = m->Get_Consumo() * m->Get_Horas_Dia();
        out << "\t\t\t<CONSUMO_HORA>" << m->Get_Consumo() << "</CONSUMO_HORA>\n";
        out << "\t\t\t<HORAS_TRABALHADAS>" << m->Get_Horas_Trabalhadas() << "</HORAS_TRABALHADAS>\n";
        out << "\t\t\t<HORAS_DIA>" << m->Get_Horas_Dia() << "</HORAS_DIA>\n";
        out << "\t\t\t<CONSUMO_DIA>" << consumo_motor_dia << "</CONSUMO_DIA>\n";

        Posicao p = m->Get_Pos();
        out << "\t\t\t<POSICAO>" << p.x << "," << p.y << "</POSICAO>\n";
        out << "\t\t</" << m->Get_Tipo() << ">\n";

        // Acumula o consumo diario do motor (consumo por hora * horas trabalhadas hoje)
        consumo_total_dia += consumo_motor_dia;
    }
    out << "\t</MOTORES>\n";

    // 3. Exportacao dos dados referentes aos Sensores
    out << "\t<SENSORES>\n";
    for (list<Sensor *>::iterator itS = listaSensores.begin(); itS != listaSensores.end(); itS++) {
        Sensor *s = *itS;
        string tipo = s->Get_Tipo();   // Etiqueta XML, ex.: "SHUMIDADE"
        out << "\t\t<" << tipo << ">\n";
        out << "\t\t\t<ID>" << s->Get_Id() << "</ID>\n";
        out << "\t\t\t<MARCA>" << s->Get_Marca() << "</MARCA>\n";

        Posicao p = s->Get_Pos();
        out << "\t\t\t<POSICAO>" << p.x << "," << p.y << "</POSICAO>\n";
        out << "\t\t\t<PROB_AVARIA>" << s->Get_Prob() << "</PROB_AVARIA>\n";

        // Valor a partir do qual o sensor dispara o aviso
        out << "\t\t\t<VALOR_AVISO>" << s->Get_Aviso() << "</VALOR_AVISO>\n";

        // Valor lido, ja formatado (a humidade leva '%', avariado da "AVARIA")
        out << "\t\t\t<VALOR_ATUAL>" << s->GetValorAtualString() << "</VALOR_ATUAL>\n";
        out << "\t\t</" << tipo << ">\n";
    }
    out << "\t</SENSORES>\n";

    // 4. Resumo do fecho do dia com o consumo total da fabrica
    out << "\t<RESUMO>\n";
    out << "\t\t<CONSUMO_TOTAL_DIA>" << consumo_total_dia << "</CONSUMO_TOTAL_DIA>\n";
    out << "\t</RESUMO>\n";

    out << "</DADOS>\n";

    out.close();
}

// Gera uma página HTML simples para ver o estado da fábrica no browser.
// Uma tabela para os motores (temperatura, estado e cor) e outra para os
// sensores (valor atual e se estão em alerta).
// fich_html: Nome do ficheiro HTML a gerar.
void Fabrica::Listagem_HTML(string fich_html) {
    ofstream out(fich_html.c_str());
    if (!out.is_open()) {
        cout << "Erro ao criar o ficheiro HTML!" << endl;
        return;
    }

    out << "<!DOCTYPE html>\n<html>\n<head>\n";
    out << "<title>Estado da Fabrica</title>\n";
    out << "<style>table { border-collapse: collapse; width: 60%; margin-bottom: 20px; } th, td { border: 1px solid black; padding: 8px; text-align: center; } th { background-color: #f2f2f2; }</style>\n";
    out << "</head>\n<body>\n";
    out << "<h1>Relatorio Atual da Fabrica</h1>\n";

    out << "<h2>Motores</h2>\n";
    out << "<table>\n<tr><th>ID</th><th>Marca</th><th>Temperatura</th><th>Estado</th><th>Cor</th></tr>\n";
    for (list<Motor *>::iterator itM = listaMotores.begin(); itM != listaMotores.end(); itM++) {
        Motor *m = *itM;
        out << "<tr>"
            << "<td>" << m->Get_Id() << "</td>"
            << "<td>" << m->Get_Marca() << "</td>"
            << "<td>" << m->Get_Temperatura() << "</td>"
            << "<td>" << m->GetEstadoString() << "</td>"
            << "<td>" << m->GetCorString() << "</td>"
            << "</tr>\n";
    }
    out << "</table>\n";

    out << "<h2>Sensores</h2>\n";
    out << "<table>\n<tr><th>ID</th><th>Marca</th><th>Tipo</th><th>Valor Atual</th><th>Em Alerta?</th></tr>\n";
    for (list<Sensor *>::iterator itS = listaSensores.begin(); itS != listaSensores.end(); itS++) {
        Sensor *s = *itS;
        out << "<tr>"
            << "<td>" << s->Get_Id() << "</td>"
            << "<td>" << s->Get_Marca() << "</td>"
            << "<td>" << s->Get_Tipo() << "</td>"
            << "<td>" << s->GetValorAtualString() << "</td>"
            << "<td>" << (s->Em_Alerta() ? "SIM (PERIGO)" : "NAO") << "</td>"
            << "</tr>\n";
    }
    out << "</table>\n";

    out << "</body>\n</html>\n";
    out.close();
    cout << "Listagem HTML gerada com sucesso: " << fich_html << endl;
}

// Manutencao de todos os dispositivos.
// Cada motor volta a uma temperatura aleatoria dentro da sua faixa verde
// e fica em RUN; sensores avariados (-1) sao reparados para 0.
// Devolve true se interveio em pelo menos um dispositivo.
bool Fabrica::Manutencao() {
    if (utilizadorAtual == NULL || !utilizadorAtual->PodeManutencao()) {
        return false;
    }

    bool houve_manutencao = false;

    // 1. Manutencao dos Motores
    for (list<Motor *>::iterator itM = listaMotores.begin(); itM != listaMotores.end(); itM++) {
        Motor *m = *itM;
        Faixa verde = m->Get_Faixa_Verde();

        // Garante amplitude minima de 1 caso os limites nao estejam configurados
        int amplitude = verde.maximo - verde.minimo + 1;
        if (amplitude <= 0) {
            amplitude = 1;
        }

        // Temperatura aleatoria dentro de [minimo, maximo] da faixa verde
        float nova_temp = verde.minimo + (rand() % amplitude);

        m->Set_Temperatura(nova_temp);
        m->Set_Estado(RUN);
        houve_manutencao = true;
    }

    // 2. Manutencao dos Sensores
    for (list<Sensor *>::iterator itS = listaSensores.begin(); itS != listaSensores.end(); itS++) {
        Sensor *s = *itS;
        // Repara sensores avariados (valor -1) repondo um valor normal
        if (s->Get_Valor() == -1) {
            s->Reparar();
            houve_manutencao = true;
        }
    }

    return houve_manutencao;
}

// ==============================================================================
// ESTATISTICAS E RANKINGS
// ==============================================================================

/**
 * @brief Comparador para ordenar marcas por total de avarias (decrescente).
 *
 * Em caso de empate, ordena alfabeticamente pelo nome da marca.
 * @param a Par (marca, total de avarias).
 * @param b Par (marca, total de avarias).
 * @return true se 'a' deve ficar antes de 'b'.
 */
static bool Comparar_Marcas_Avarias(const pair<string, int> &a, const pair<string, int> &b)
{
    if (a.second != b.second)
    {
        return a.second > b.second;
    }
    return a.first < b.first;
}

/**
 * @brief Comparador para ordenar motores por horas trabalhadas (decrescente).
 *
 * Em caso de empate, ordena pelo ID crescente.
 * @param a Primeiro motor.
 * @param b Segundo motor.
 * @return true se 'a' deve ficar antes de 'b'.
 */
static bool Comparar_Mais_Trabalhadores(const Motor *a, const Motor *b)
{
    if (a->Get_Horas_Trabalhadas() != b->Get_Horas_Trabalhadas())
    {
        return a->Get_Horas_Trabalhadas() > b->Get_Horas_Trabalhadas();
    }
    return a->Get_Id() < b->Get_Id();
}

// Devolve uma lista dinamica com as marcas de motores e sensores ordenadas
// da que mais avaria para a mais fiavel.
// Quem chama e responsavel por fazer delete da lista devolvida.
list<string> *Fabrica::Ranking_Dos_Fracos()
{
    map<string, int> avarias_por_marca;

    // Soma as avarias de todos os motores por marca
    for (list<Motor *>::iterator itM = listaMotores.begin(); itM != listaMotores.end(); itM++)
    {
        avarias_por_marca[(*itM)->Get_Marca()] += (*itM)->Get_Avarias();
    }

    // Soma as avarias de todos os sensores por marca
    for (list<Sensor *>::iterator itS = listaSensores.begin(); itS != listaSensores.end(); itS++)
    {
        avarias_por_marca[(*itS)->Get_Marca()] += (*itS)->Get_Avarias();
    }

    // Transfere os pares (marca, total_avarias) para uma lista para ordenar por valor
    list<pair<string, int> > ordenado;
    for (map<string, int>::iterator itMap = avarias_por_marca.begin(); itMap != avarias_por_marca.end(); itMap++)
    {
        ordenado.push_back(make_pair(itMap->first, itMap->second));
    }
    ordenado.sort(Comparar_Marcas_Avarias);

    // Constroi a lista final apenas com os nomes das marcas
    list<string> *ranking = new list<string>();
    for (list<pair<string, int> >::iterator itOrd = ordenado.begin(); itOrd != ordenado.end(); itOrd++)
    {
        ranking->push_back(itOrd->first);
    }

    return ranking;
}

// Devolve uma lista dinamica com os apontadores dos motores ordenados
// pelo numero de horas trabalhadas (do maior para o menor).
// Quem chama faz delete apenas da lista devolvida, nunca dos motores.
list<Motor *> *Fabrica::Ranking_Dos_Mais_Trabalhadores()
{
    list<Motor *> *ranking = new list<Motor *>(listaMotores);
    ranking->sort(Comparar_Mais_Trabalhadores);
    return ranking;
}

// ==============================================================================
// AVISOS AO GESTOR E SIMULACAO
// ==============================================================================

// Escreve o aviso no ecrã e guarda-o no histórico, com o dia e a hora
// da simulação em que aconteceu.
void Fabrica::Registar_Aviso(const string &mensagem)
{
    stringstream quando;
    if (horaAtual < 0)
        quando << "[antes da simulacao]";
    else
        quando << "[Dia " << diaAtual << " " << setw(2) << setfill('0') << horaAtual << ":00]";

    cout << "  [AVISO AO GESTOR] " << mensagem << endl;
    historicoAvisos.push_back(quando.str() + " " + mensagem);
}

void Fabrica::Listar_Avisos(ostream &f)
{
    f << "--- Historico de avisos ao gestor (" << historicoAvisos.size() << ") ---" << endl;
    list<string>::iterator it;
    for (it = historicoAvisos.begin(); it != historicoAvisos.end(); it++)
        f << *it << endl;
}

// Informa o gestor sobre o dispositivo com este ID, explicando o problema
// a partir do estado atual (motor quente, parado, avariado, sensor em alerta...).
void Fabrica::Avisar_gestor(int _id)
{
    stringstream msg;

    Motor *m = Procurar_Motor(_id);
    Sensor *s = (m == NULL) ? Procurar_Sensor(_id) : NULL;

    if (m != NULL)
    {
        msg << "Motor " << _id << " (" << m->Get_Marca() << ", " << m->Get_Tipo() << "): ";
        if (m->Get_Estado() == AVARIADO)
            msg << "AVARIOU, precisa de manutencao";
        else if (m->Get_Classe_Temp() == VERMELHO)
            msg << "temperatura " << m->Get_Temperatura() << " (VERMELHO), motor parado para se proteger";
        else if (m->Get_Classe_Temp() == AMARELO)
            msg << "a aquecer, temperatura " << m->Get_Temperatura() << " (AMARELO)";
        else
            msg << "temperatura " << m->Get_Temperatura() << " (" << m->GetCorString() << ")";
    }
    else if (s != NULL)
    {
        msg << "Sensor " << _id << " (" << s->Get_Marca() << ", " << s->Get_Tipo() << "): ";
        if (s->Get_Valor() == -1)
            msg << "AVARIOU, precisa de manutencao";
        else if (s->Em_Alerta())
            msg << "EM ALERTA, valor " << s->GetValorAtualString() << " (aviso: " << s->Get_Aviso() << ")";
        else
            msg << "valor " << s->GetValorAtualString();
    }
    else
    {
        msg << "Dispositivo " << _id << " nao encontrado";
    }

    Registar_Aviso(msg.str());
}

// A fábrica está aberta entre a hora de abertura (incluída) e a de fecho
// (excluída). Também funciona com horários que passam a meia-noite.
bool Fabrica::Esta_Aberta(int hora) const
{
    int abre = Hora_abertura.horas;
    int fecha = Hora_encerramento.horas;
    if (abre <= fecha)
        return hora >= abre && hora < fecha;
    return hora >= abre || hora < fecha;
}

void Fabrica::Arrancar_Motores()
{
    list<Motor *>::iterator it;
    for (it = listaMotores.begin(); it != listaMotores.end(); it++)
    {
        if ((*it)->Get_Estado() == STOP)
            (*it)->Start();   // Start não mexe nos avariados
    }
}

int Fabrica::Parar_Motores()
{
    int parados = 0;
    list<Motor *>::iterator it;
    for (it = listaMotores.begin(); it != listaMotores.end(); it++)
    {
        ESTADO_MOTOR e = (*it)->Get_Estado();
        if (e == RUN || e == START)
        {
            (*it)->Stop();
            parados++;
        }
    }
    return parados;
}

int Fabrica::Contar_Motores(ESTADO_MOTOR estado) const
{
    int n = 0;
    list<Motor *>::const_iterator it;
    for (it = listaMotores.begin(); it != listaMotores.end(); it++)
    {
        if ((*it)->Get_Estado() == estado)
            n++;
    }
    return n;
}

float Fabrica::Consumo_Atual() const
{
    float total = 0.0f;
    list<Motor *>::const_iterator it;
    for (it = listaMotores.begin(); it != listaMotores.end(); it++)
    {
        if ((*it)->Get_Estado() == RUN)
            total += (*it)->Get_Consumo();
    }
    return total;
}

// Um motor parado ou avariado arrefece 10 graus por hora até à
// temperatura ambiente (20 graus). Assim, um motor que parou no
// VERMELHO volta a uma temperatura segura antes do dia seguinte.
void Fabrica::Arrefecer_Motor(Motor *m)
{
    ESTADO_MOTOR e = m->Get_Estado();
    if (e != STOP && e != AVARIADO)
        return;

    float temp = m->Get_Temperatura() - 10.0f;
    if (temp < 20.0f)
        temp = 20.0f;
    m->Set_Temperatura(temp);
}

// Reage ao estado de um motor depois de uma hora de trabalho:
//  - se acabou de avariar, avisa o gestor;
//  - VERMELHO: pára o motor para o proteger e avisa o gestor;
//  - AMARELO: avisa o gestor (só quando entra no amarelo, não a cada hora).
void Fabrica::Verificar_Motor(Motor *m, ESTADO_MOTOR estado_antes, int &avisos)
{
    int id = m->Get_Id();
    CLASSE_TEMP classe = m->Get_Classe_Temp();

    map<int, CLASSE_TEMP>::iterator it = ultimaClasse.find(id);
    bool mudou_classe = (it == ultimaClasse.end() || it->second != classe);
    ultimaClasse[id] = classe;

    if (m->Get_Estado() == AVARIADO)
    {
        if (estado_antes != AVARIADO)
        {
            Avisar_gestor(id);
            avisos++;
        }
        return;
    }

    bool a_trabalhar = (m->Get_Estado() == RUN || m->Get_Estado() == START);
    if (classe == VERMELHO && a_trabalhar)
    {
        m->Stop();            // Primeiro protege o motor...
        Avisar_gestor(id);    // ...depois avisa (a mensagem já diz que parou)
        avisos++;
    }
    else if (classe == AMARELO && a_trabalhar && mudou_classe)
    {
        Avisar_gestor(id);
        avisos++;
    }
}

// Reage à leitura de um sensor: avisa se avariou ou se entrou em alerta.
// Enquanto o alerta se mantiver não volta a avisar.
void Fabrica::Verificar_Sensor(Sensor *s, float valor_antes, int &avisos)
{
    int id = s->Get_Id();

    if (s->Get_Valor() == -1)
    {
        if (valor_antes != -1)
        {
            Avisar_gestor(id);
            avisos++;
        }
        sensorEmAlerta[id] = false;
        return;
    }

    bool alerta = s->Em_Alerta();
    bool estava = sensorEmAlerta[id];   // false se ainda não existir
    sensorEmAlerta[id] = alerta;

    if (alerta && !estava)
    {
        Tratar_Alerta_Sensor(s);
        avisos++;
    }
}

// Um sensor entrou em alerta: o gestor é sempre informado e cada tipo de
// sensor desencadeia a sua reação. O sensor de fogo é tratado como o de
// fumo (evacuar a fábrica); o de temperatura ambiente só avisa o gestor.
void Fabrica::Tratar_Alerta_Sensor(Sensor *s)
{
    Avisar_gestor(s->Get_Id());

    string tipo = s->Get_Tipo();
    list<Motor *> desligados;   // Só ponteiros: os motores continuam a ser da fábrica

    if (tipo == "SHUMIDADE")
        Aviso_Humidade(desligados);
    else if (tipo == "SFUMO" || tipo == "SFOGO")
        Aviso_Fumo(desligados, videoSaidas);
    else if (tipo == "SLUZ")
        Aviso_Luz(videoBoaNoite);
    else if (tipo == "SMISSIL")
        Aviso_Missel(videoAbrigos);
}

// Muda a leitura de um sensor e verifica-o logo, como se fosse uma hora
// da simulação (avisa se avariou ou se entrou em alerta). Conta sempre
// como uma leitura nova: se o valor estiver em alerta, a fábrica reage,
// mesmo que o sensor já estivesse em alerta antes.
bool Fabrica::Forcar_Valor_Sensor(int id, float valor)
{
    Sensor *s = Procurar_Sensor(id);
    if (s == NULL)
        return false;

    float antes = s->Get_Valor();
    sensorEmAlerta[id] = false;
    s->Set_Valor(valor);
    int avisos = 0;
    Verificar_Sensor(s, antes, avisos);
    return true;
}

// ==============================================================================
// AVISOS DOS SENSORES
// ==============================================================================

/**
 * @brief Distância em linha reta entre duas posições da fábrica.
 * @param a Primeira posição.
 * @param b Segunda posição.
 * @return Distância euclidiana entre 'a' e 'b'.
 */
static double Distancia(Posicao a, Posicao b)
{
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return sqrt(dx * dx + dy * dy);
}

// Abre um vídeo no leitor do sistema sem parar o programa.
// Se o ficheiro não existir, só avisa: a simulação continua.
void Fabrica::Abrir_Video(const string &fich)
{
    ifstream teste(fich.c_str());
    if (!teste)
    {
        cout << "  >> Video " << fich << " nao encontrado (coloque-o na pasta do projeto)" << endl;
        return;
    }
    teste.close();
    cout << "  >> A mostrar o video " << fich << endl;

#ifdef _WIN32
    // O "start" do Windows abre o ficheiro no leitor predefinido sem esperar;
    // o caminho tem de usar barras invertidas em vez de '/'
    string caminho = fich;
    for (size_t i = 0; i < caminho.size(); i++)
        if (caminho[i] == '/')
            caminho[i] = '\\';
    string comando = "start \"\" \"" + caminho + "\"";
#elif defined(__APPLE__)
    string comando = "open \"" + fich + "\"";
#else
    string comando = "xdg-open \"" + fich + "\" > /dev/null 2>&1 &";
#endif
    if (system(comando.c_str()) != 0)
        cout << "  >> Nao foi possivel abrir o video " << fich << endl;
}

int Fabrica::Aviso_Humidade(list<Motor *> &lm)
{
    int desligados = 0;
    stringstream ids;

    list<Sensor *>::iterator itS;
    for (itS = listaSensores.begin(); itS != listaSensores.end(); itS++)
    {
        Sensor *s = *itS;
        if (s->Get_Tipo() != "SHUMIDADE" || !s->Em_Alerta())
            continue;

        list<Motor *>::iterator itM;
        for (itM = listaMotores.begin(); itM != listaMotores.end(); itM++)
        {
            Motor *m = *itM;
            bool a_trabalhar = (m->Get_Estado() == RUN || m->Get_Estado() == START);
            if (a_trabalhar && Distancia(s->Get_Pos(), m->Get_Pos()) <= Vizinhanca)
            {
                m->Stop();   // Já parado não volta a entrar na lista (sem repetidos)
                lm.push_back(m);
                ids << " " << m->Get_Id();
                desligados++;
            }
        }
    }

    stringstream msg;
    msg << "Humidade: " << desligados << " motor(es) desligado(s) num raio de " << Vizinhanca;
    if (desligados > 0)
        msg << " (ID:" << ids.str() << ")";
    Registar_Aviso(msg.str());
    return desligados;
}

int Fabrica::Aviso_Fumo(list<Motor *> &lm, string fich_video)
{
    int desligados = 0;
    list<Motor *>::iterator it;
    for (it = listaMotores.begin(); it != listaMotores.end(); it++)
    {
        ESTADO_MOTOR e = (*it)->Get_Estado();
        if (e == RUN || e == START)
        {
            (*it)->Stop();
            lm.push_back(*it);
            desligados++;
        }
    }

    stringstream msg;
    msg << "FUMO/FOGO: todos os motores desligados (" << desligados
        << "). Sair pelas saidas de emergencia";
    Registar_Aviso(msg.str());
    Abrir_Video(fich_video);
    return desligados;
}

int Fabrica::Aviso_Luz(string fich_video)
{
    int em_alerta = 0;
    list<Sensor *>::iterator it;
    for (it = listaSensores.begin(); it != listaSensores.end(); it++)
    {
        if ((*it)->Get_Tipo() == "SLUZ" && (*it)->Em_Alerta())
            em_alerta++;
    }

    Registar_Aviso("Luz: esta a escurecer, bom regresso a casa!");
    Abrir_Video(fich_video);
    return em_alerta;
}

void Fabrica::Aviso_Missel(string fvideo, string festado)
{
    Abrir_Video(fvideo);
    int parados = Parar_Motores();
    desligada = true;

    // O estado fica no mesmo formato XML do relatório: o Load consegue lê-lo
    Relatorio(festado);

    stringstream msg;
    msg << "MISSIL: fabrica desligada por completo (" << parados
        << " motor(es) parado(s)). Dirijam-se aos abrigos. Estado guardado em " << festado;
    Registar_Aviso(msg.str());
}

// Simula uma hora: à hora de abertura arranca os motores e, com a
// fábrica fechada, mantém-nos parados. Enquanto está aberta os motores trabalham (Run); os
// sensores trabalham sempre, mesmo com a fábrica fechada.
int Fabrica::Executar_Hora(int hora, int dia)
{
    int avisos = 0;
    horaAtual = hora;
    diaAtual = dia;

    // Depois de um alerta de míssil a fábrica fica desligada: nada trabalha
    if (desligada)
        return 0;

    if (hora == Hora_abertura.horas)
    {
        // Começa um novo dia de trabalho: o consumo do dia volta a contar do zero
        list<Motor *>::iterator itDia;
        for (itDia = listaMotores.begin(); itDia != listaMotores.end(); itDia++)
            (*itDia)->Novo_Dia();
        Arrancar_Motores();
        cout << "  >> A fabrica abriu: motores em arranque." << endl;
    }
    // Fora do horário nenhum motor trabalha, mesmo que tenha sido posto
    // em RUN de noite (por exemplo, por uma manutenção)
    bool aberta = Esta_Aberta(hora);
    if (!aberta)
    {
        int n = Parar_Motores();
        if (hora == Hora_encerramento.horas)
            cout << "  >> A fabrica fechou: " << n << " motor(es) desligado(s)." << endl;
    }

    list<Motor *>::iterator itM;
    for (itM = listaMotores.begin(); itM != listaMotores.end(); itM++)
    {
        Motor *m = *itM;
        ESTADO_MOTOR antes = m->Get_Estado();
        if (aberta)
            m->Run();
        Arrefecer_Motor(m);
        Verificar_Motor(m, antes, avisos);
    }

    list<Sensor *>::iterator itS;
    for (itS = listaSensores.begin(); itS != listaSensores.end(); itS++)
    {
        Sensor *s = *itS;
        float antes = s->Get_Valor();
        s->Set_Hora(hora);   // O sensor de luz precisa de saber se e dia ou noite
        s->Run();
        Verificar_Sensor(s, antes, avisos);
    }

    return avisos;
}
