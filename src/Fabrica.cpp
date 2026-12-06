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
#include "XML.h"
#include <fstream>
#include <iostream>
#include <cstdlib>   // rand(), usado na Manutenção
#include <cctype>    // toupper
#include <map>
#include <utility>

using namespace std;

// ==============================================================================
// FUNÇÕES AUXILIARES (enums para texto)
// ==============================================================================

// Converte o enumerador ESTADO_MOTOR para uma string reconhecida pelo simulador XML.
// e: O estado atual do motor (STOP, START, RUN, AVARIADO).
// Devolve string com o texto exato exigido pelas tags do simulador gráfico.
string EstadoParaString(ESTADO_MOTOR e) {
    switch(e) {
        case STOP: return "STOP";
        case START: return "START";
        case RUN: return "RUN";
        case AVARIADO: return "AVARIADO";
        default: return "STOP";
    }
}

// Converte o enumerador CLASSE_TEMP para uma string de cor reconhecida pelo simulador XML.
// c: A classe de temperatura atual do motor (VERDE, AMARELO, VERMELHO).
// Devolve string com a cor correspondente para visualização no simulador.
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
void Fabrica::Listar(ostream &f)
{
    f << "=== Fabrica: " << Nome << " ===" << endl;
    f << "Horario: " << Hora_abertura.horas << "h - "
      << Hora_encerramento.horas << "h" << endl;

    f << "--- Motores (" << listaMotores.size() << ") ---" << endl;
    list<Motor *>::iterator itM;
    for (itM = listaMotores.begin(); itM != listaMotores.end(); itM++)
        (*itM)->Mostrar(f);

    f << "--- Sensores (" << listaSensores.size() << ") ---" << endl;
    list<Sensor *>::iterator itS;
    for (itS = listaSensores.begin(); itS != listaSensores.end(); itS++)
        (*itS)->Mostrar(f);
}

// Converte um texto para maiúsculas (para comparar tipos sem ligar a maiúsculas).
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
// LOAD DO XML
// ==============================================================================

// Lê um par "x,y" de uma tag filha e devolve-o como Posicao.
// no: Nó pai (ex.: um motor).
// tag: Nome da tag (ex.: "POSICAO").
// Devolve a posição lida, ou (0,0) se a tag não existir ou estiver mal escrita.
static Posicao Ler_Posicao(const XMLNode *no, const string &tag)
{
    Posicao p;
    p.x = 0;
    p.y = 0;
    XmlParaPar(no->Texto_De(tag), p.x, p.y);
    return p;
}

// Lê um número inteiro de uma tag filha (aceita "85%").
// Devolve o valor lido, ou 'omissao' se não existir ou for inválido.
static int Ler_Int(const XMLNode *no, const string &tag, int omissao = 0)
{
    int v;
    if (XmlParaInt(no->Texto_De(tag), v))
        return v;
    return omissao;
}

// Lê um número decimal de uma tag filha (aceita "0,5" e "85%").
// Devolve o valor lido, ou 'omissao' se não existir ou for inválido.
static float Ler_Float(const XMLNode *no, const string &tag, float omissao = 0.0f)
{
    float v;
    if (XmlParaFloat(no->Texto_De(tag), v))
        return v;
    return omissao;
}

// Lê as faixas VERDE, AMARELO e VERMELHO de um tipo de motor.
// def: Nó DEFINICOES.
// tipo: Tag do tipo (MCOMBUSTAO, MELETRICO ou MINDUCAO).
// lim: Recebe as três faixas.
// prob: Recebe a probabilidade de avaria desse tipo.
// Devolve false se o tipo não estiver definido no XML.
static bool Ler_Definicao_Motor(const XMLNode *def, const string &tipo, LimitesTemp &lim, float &prob)
{
    const XMLNode *t = def->Procurar(tipo);
    if (t == NULL)
        return false;
    XmlParaPar(t->Texto_De("VERDE"), lim.verde.minimo, lim.verde.maximo);
    XmlParaPar(t->Texto_De("AMARELO"), lim.amarelo.minimo, lim.amarelo.maximo);
    XmlParaPar(t->Texto_De("VERMELHO"), lim.vermelho.minimo, lim.vermelho.maximo);
    prob = Ler_Float(t, "PROB_AVARIA");
    return true;
}

// Converte o texto do XML ("RUN", "START", ...) no enum ESTADO_MOTOR.
static ESTADO_MOTOR Texto_Para_Estado(const string &s)
{
    if (s == "RUN")      return RUN;
    if (s == "START")    return START;
    if (s == "AVARIADO") return AVARIADO;
    return STOP;
}

// Carrega a configuração da fábrica a partir de um ficheiro XML.
// Lê as definições (nome, horário, vizinhança, dimensão e faixas de
// temperatura de cada tipo de motor), cria os motores e os sensores
// e adiciona-os à fábrica com Add().
// ficheiro: Caminho do ficheiro XML.
// Devolve true se o ficheiro foi lido; false se não abriu ou é inválido.
bool Fabrica::Load(const string &ficheiro)
{
    string erro;
    XMLNode *raiz = XMLNode::Carregar(ficheiro, erro);
    if (raiz == NULL)
    {
        cout << "Erro no Load: " << erro << endl;
        return false;
    }

    const XMLNode *def = raiz->Procurar("DEFINICOES");
    if (def != NULL)
    {
        Set_Nome(def->Texto_De("NOME_EMPRESA"));

        Hora abre, fecha;
        abre.horas = Ler_Int(def, "HORA_INICIO", 8);
        abre.minutos = 0;
        fecha.horas = Ler_Int(def, "HORA_FECHO", 18);
        fecha.minutos = 0;
        Set_Horas(abre, fecha);

        Set_Vizinhanca(Ler_Int(def, "VIZINHANCA_AVISO"));
        Set_Dimensao(Ler_Posicao(def, "DIMENSAO_FABRICA"));

        Ler_Definicao_Motor(def, "MCOMBUSTAO", limComb, probComb);
        Ler_Definicao_Motor(def, "MELETRICO", limElet, probElet);
        Ler_Definicao_Motor(def, "MINDUCAO", limInd, probInd);
    }

    // ---------- 2. Motores ----------
    const XMLNode *mot = raiz->Procurar("MOTORES");
    if (mot != NULL)
    {
        const vector<XMLNode *> &lista = mot->Get_Filhos();
        for (size_t i = 0; i < lista.size(); i++)
        {
            const XMLNode *n = lista[i];
            string tipo = XmlNormaliza(n->Get_Nome());

            int id = Ler_Int(n, "ID");
            string marca = n->Texto_De("MARCA");
            Posicao p = Ler_Posicao(n, "POSICAO");
            float consumo = Ler_Float(n, "CONSUMO_HORA");

            // Temp_Aviso = início da faixa amarela; Temp_Paragem = início da vermelha
            Motor *m = NULL;
            LimitesTemp lim;
            if (tipo == "mcombustao")
            {
                lim = limComb;
                m = new MotorCombustao(id, marca, p, consumo, lim.amarelo.minimo, lim.vermelho.minimo, probComb);
            }
            else if (tipo == "meletrico")
            {
                lim = limElet;
                m = new MotorEletrico(id, marca, p, consumo, lim.amarelo.minimo, lim.vermelho.minimo, probElet);
            }
            else if (tipo == "minducao")
            {
                lim = limInd;
                m = new MotorInducao(id, marca, p, consumo, lim.amarelo.minimo, lim.vermelho.minimo, probInd);
            }
            else
            {
                cout << "Load: tipo de motor desconhecido '" << n->Get_Nome() << "'" << endl;
                continue;
            }

            m->Set_Limites(lim);
            m->Set_Temperatura(Ler_Float(n, "VALOR_TEMP_ATUAL", 20.0f));
            m->Set_Estado(Texto_Para_Estado(n->Texto_De("ESTADO_ATUAL")));

            if (!Add(m))
                delete m;   // sem permissão: não pode ficar perdido em memória
        }
    }

    // ---------- 3. Sensores ----------
    const XMLNode *sen = raiz->Procurar("SENSORES");
    if (sen != NULL)
    {
        const vector<XMLNode *> &lista = sen->Get_Filhos();
        for (size_t i = 0; i < lista.size(); i++)
        {
            const XMLNode *n = lista[i];
            string tipo = XmlNormaliza(n->Get_Nome());

            int id = Ler_Int(n, "ID");
            string marca = n->Texto_De("MARCA");
            Posicao p = Ler_Posicao(n, "POSICAO");
            float prob = Ler_Float(n, "PROB_AVARIA");
            float aviso = Ler_Float(n, "VALOR_AVISO");
            float atual = Ler_Float(n, "VALOR_ATUAL");

            Sensor *s = NULL;
            if (tipo == "shumidade")         s = new SensorHumidade(id, marca, p, prob, aviso, atual);
            else if (tipo == "sluz")         s = new SensorLuz(id, marca, p, prob, aviso, atual);
            else if (tipo == "sfumo")        s = new SensorFumo(id, marca, p, prob, aviso, atual);
            else if (tipo == "smissil")      s = new SensorMissil(id, marca, p, prob, aviso, atual);
            else if (tipo == "stemperatura") s = new SensorTemperatura(id, marca, p, prob, aviso, atual);
            else if (tipo == "sfogo")        s = new SensorFogo(id, marca, p, prob, aviso, atual);
            else
            {
                cout << "Load: tipo de sensor desconhecido '" << n->Get_Nome() << "'" << endl;
                continue;
            }

            if (!Add(s))
                delete s;
        }
    }

    delete raiz;   // apaga a árvore do XML; os motores e sensores ficam na fábrica
    return true;
}


// Escreve o bloco de definicoes de um tipo de motor no formato esperado pelo simulador.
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

        float consumo_motor_dia = m->Get_Consumo() * m->Get_Horas_Trabalhadas();
        out << "\t\t\t<CONSUMO_HORA>" << m->Get_Consumo() << "</CONSUMO_HORA>\n";
        out << "\t\t\t<HORAS_TRABALHADAS>" << m->Get_Horas_Trabalhadas() << "</HORAS_TRABALHADAS>\n";
        out << "\t\t\t<CONSUMO_DIA>" << consumo_motor_dia << "</CONSUMO_DIA>\n";

        Posicao p = m->Get_Pos();
        out << "\t\t\t<POSICAO>" << p.x << "," << p.y << "</POSICAO>\n";
        out << "\t\t</" << m->Get_Tipo() << ">\n";

        // Acumula o consumo diario do motor (consumo por hora * horas trabalhadas)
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

// Comparador auxiliar para ordenar marcas por total de avarias (decrescente).
// Em caso de empate, ordena alfabeticamente pelo nome da marca.
static bool Comparar_Marcas_Avarias(const pair<string, int> &a, const pair<string, int> &b)
{
    if (a.second != b.second)
    {
        return a.second > b.second;
    }
    return a.first < b.first;
}

// Comparador auxiliar para ordenar motores por horas trabalhadas (decrescente).
// Em caso de empate, ordena pelo ID crescente.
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

// Informa o gestor sobre o dispositivo com este ID, explicando o problema
// a partir do estado atual (motor quente, parado, avariado, sensor em alerta...).
void Fabrica::Avisar_gestor(int _id)
{
    Motor *m = Procurar_Motor(_id);
    if (m != NULL)
    {
        cout << "  [AVISO AO GESTOR] Motor " << _id << " (" << m->Get_Marca()
             << ", " << m->Get_Tipo() << "): ";
        if (m->Get_Estado() == AVARIADO)
            cout << "AVARIOU, precisa de manutencao";
        else if (m->Get_Classe_Temp() == VERMELHO)
            cout << "temperatura " << m->Get_Temperatura() << " (VERMELHO), motor parado para se proteger";
        else if (m->Get_Classe_Temp() == AMARELO)
            cout << "a aquecer, temperatura " << m->Get_Temperatura() << " (AMARELO)";
        else
            cout << "temperatura " << m->Get_Temperatura() << " (" << m->GetCorString() << ")";
        cout << endl;
        return;
    }

    Sensor *s = Procurar_Sensor(_id);
    if (s != NULL)
    {
        cout << "  [AVISO AO GESTOR] Sensor " << _id << " (" << s->Get_Marca()
             << ", " << s->Get_Tipo() << "): ";
        if (s->Get_Valor() == -1)
            cout << "AVARIOU, precisa de manutencao";
        else if (s->Em_Alerta())
            cout << "EM ALERTA, valor " << s->GetValorAtualString() << " (aviso: " << s->Get_Aviso() << ")";
        else
            cout << "valor " << s->GetValorAtualString();
        cout << endl;
        return;
    }

    cout << "  [AVISO AO GESTOR] Dispositivo " << _id << " nao encontrado." << endl;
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

// Um sensor entrou em alerta: o gestor é sempre informado.
// É também aqui que cada tipo de sensor desencadeia a sua reação
// (Aviso_Humidade, Aviso_Fumo, Aviso_Luz, Aviso_Missel).
void Fabrica::Tratar_Alerta_Sensor(Sensor *s)
{
    Avisar_gestor(s->Get_Id());
}

// Simula uma hora: à hora de abertura arranca os motores e, com a
// fábrica fechada, mantém-nos parados. Enquanto está aberta os motores trabalham (Run); os
// sensores trabalham sempre, mesmo com a fábrica fechada.
int Fabrica::Executar_Hora(int hora)
{
    int avisos = 0;

    if (hora == Hora_abertura.horas)
    {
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
        s->Run();
        Verificar_Sensor(s, antes, avisos);
    }

    return avisos;
}
