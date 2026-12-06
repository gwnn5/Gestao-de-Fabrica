#ifndef FABRICA_H
#define FABRICA_H
#include "uteis.h"
#include "Motor.h"
#include "Sensor.h"
#include "User.h"
#include <list>
#include <map>
#include <string>

// Gere a fábrica e todos os seus dispositivos.
// É dona dos motores, dos sensores e dos utilizadores que recebe com Add:
// apaga-os no Remover ou no destrutor. O utilizador passado ao construtor
// pertence a quem criou a fábrica e nunca é apagado por ela.
// Antes de alterar a fábrica verifica as permissões do utilizador atual.
class Fabrica
{
    public:
        Fabrica(User *ut);
        virtual ~Fabrica();
        // Avisa o gestor sobre um problema no dispositivo com este ID.
        void Avisar_gestor(int _id);
        // Sensor com este ID, ou NULL se nao existir.
        Sensor *Procurar_Sensor(int id);

        // Motor com este ID, ou NULL se não existir.
        Motor *Procurar_Motor(int id);
        // Carrega a configuração, os motores e os sensores de um ficheiro XML.
        bool Load(const string &ficheiro);
        // Os Add só aceitam se o utilizador atual tiver permissão para adicionar
        // e se o ID ainda não existir. Se devolverem false, quem chamou
        // continua dono do objeto e deve apagá-lo.
        // Regra extra nos utilizadores: só um Admin pode criar outro Admin.
        bool Add(User *ut);
        bool Add(Motor *m);
        bool Add(Sensor *s);
        // Os Remover tiram o objeto da fábrica e libertam a memória
        // (apenas se o utilizador atual tiver permissão para remover).
        bool Remover(Sensor *s);
        bool Remover(Motor *m);
        // Não permite remover o utilizador atual nem o que criou a fábrica.
        bool Remover(User *ut);
        // Utilizador com este ID (incluindo o que criou a fábrica), ou NULL.
        User *Procurar_User(int id);
        // Passa a operar com o utilizador indicado. Devolve false se não existir.
        bool Trocar_Utilizador(int id);
        User *Get_Utilizador_Atual() const { return utilizadorAtual; }
        void Listar_Utilizadores(ostream &f = std::cout);

        // Criam um motor ou sensor do tipo indicado (etiqueta do XML, ex.:
        // "MCOMBUSTAO", "SHUMIDADE"), com as faixas e a probabilidade de
        // avaria desse tipo. Não o adicionam: quem chama faz Add, ou delete
        // se o Add falhar. Devolvem NULL se o tipo não existir.
        Motor *Criar_Motor(string tipo, int id, string marca, Posicao p, float consumo);
        Sensor *Criar_Sensor(string tipo, int id, string marca, Posicao p,
                             float prob, float valor_aviso, float valor_atual);
        // Escreve o nome, o horário e todos os motores e sensores em tabela.
        // cores: true só para escrever numa consola que aceite cores.
        void Listar(ostream &f = std::cout, bool cores = false);
        // Só as tabelas de motores e de sensores (o painel do simulador
        // usa-as por baixo do seu próprio cabeçalho).
        void Listar_Tabela(ostream &f = std::cout, bool cores = false);
        // Põe em STOP o motor com este ID (não faz nada se não existir).
        void Desligar(int id_motor);
        // Estado do motor com este ID (STOP se não existir).
        ESTADO_MOTOR Get_Estado(int id_motor);
        // Lista nova com os motores do tipo pedido; quem chama apaga a lista, não os motores.
        list<Motor *> *Listar_Tipo(string Tipo, ostream &f = std::cout);
        // Repoe os motores na faixa verde e repara sensores avariados.
        // Devolve true se interveio em algum dispositivo.
        bool Manutencao();

        // Setters e getters usados pelo Load
        void Set_Nome(string n);
        void Set_Horas(Hora abertura, Hora encerramento);
        void Set_Vizinhanca(int v);
        void Set_Dimensao(Posicao d);
        string Get_Nome() const;

        // Marcas que mais avariam.
        list<string> *Ranking_Dos_Fracos();
        // Motores que mais horas trabalharam.
        list<Motor *> *Ranking_Dos_Mais_Trabalhadores();
        // Grava em XML o estado de todos os dispositivos e o consumo do dia.
        void Relatorio(string fich_xml);
        // Grava uma página HTML com o estado atual da fábrica.
        void Listagem_HTML(string fich_html);

        // ---------- Simulação ----------
        // Simula uma hora de funcionamento: abre ou fecha a fábrica, faz
        // Run de motores e sensores e reage às classes de temperatura e
        // aos alertas. Devolve o número de avisos enviados ao gestor.
        // O dia só serve para o histórico de avisos.
        int Executar_Hora(int hora, int dia = 1);
        bool Esta_Aberta(int hora) const;
        int Get_Hora_Abertura() const { return Hora_abertura.horas; }
        int Get_Hora_Fecho() const { return Hora_encerramento.horas; }
        // Põe em START todos os motores parados (os avariados ficam como estão).
        void Arrancar_Motores();
        // Põe em STOP todos os motores. Devolve quantos estavam a trabalhar.
        int Parar_Motores();
        // Número de motores num dado estado (para o resumo da simulação).
        int Contar_Motores(ESTADO_MOTOR estado) const;
        // Soma do consumo por hora dos motores que estão em RUN.
        float Consumo_Atual() const;

        // ---------- Reações aos avisos dos sensores ----------
        // Humidade: desliga os motores a trabalhar dentro da vizinhança de cada
        // sensor de humidade em alerta. Acrescenta-os a 'lm' e devolve quantos foram.
        int Aviso_Humidade(list<Motor *> &lm);
        // Fumo: desliga todos os motores (acrescentados a 'lm') e mostra o vídeo
        // com as saídas da fábrica. Devolve quantos motores foram desligados.
        int Aviso_Fumo(list<Motor *> &lm, string fich_video);
        // Luz: mostra o vídeo de bom regresso a casa. Devolve quantos sensores
        // de luz estão em alerta.
        int Aviso_Luz(string fich_video);
        // Míssil: mostra o vídeo dos abrigos, desliga a fábrica por completo e
        // guarda o estado atual em 'festado' (em XML, para poder ser lido pelo Load).
        void Aviso_Missel(string fvideo, string festado = "Estado.txt");
        // true depois de um alerta de míssil: a fábrica não volta a trabalhar.
        bool Esta_Desligada() const { return desligada; }

        // Histórico de todos os avisos enviados ao gestor.
        void Listar_Avisos(ostream &f = std::cout);
        // Muda a leitura de um sensor e reage logo se ele entrar em alerta
        // (serve para testar os avisos no menu). Devolve false se não existir.
        bool Forcar_Valor_Sensor(int id, float valor);

    private:
        string Nome;
        Hora Hora_abertura;
        Hora Hora_encerramento;

        int Vizinhanca;              // Raio usado no aviso de humidade
        Posicao Dimensao;            // Dimensão da fábrica (x, y)

        User* utilizadorAtual;       // Quem está a operar o sistema
        list<User*> listaUsers;      // Utilizadores adicionados com Add (apagados no destrutor)
        list<Motor*> listaMotores;   // Apagados no destrutor
        list<Sensor*> listaSensores; // Apagados no destrutor
        User* utilizadorInicial;     // Quem criou a fábrica (não é apagado por ela)

        // Última classe de temperatura de cada motor e se cada sensor já
        // estava em alerta: assim o gestor é avisado só quando algo muda,
        // e não a cada hora.
        map<int, CLASSE_TEMP> ultimaClasse;
        map<int, bool> sensorEmAlerta;

        // Histórico de avisos, com o dia e a hora de cada um
        list<string> historicoAvisos;
        int diaAtual;
        int horaAtual;               // -1 antes de a simulação começar
        bool desligada;              // Fica true depois de um alerta de míssil

        // Vídeos mostrados pelos avisos (na pasta "videos" do projeto)
        string videoSaidas;
        string videoBoaNoite;
        string videoAbrigos;

        bool Id_Existe(int id);
        // Escreve o aviso no ecrã e guarda-o no histórico
        void Registar_Aviso(const string &mensagem);
        void Abrir_Video(const string &fich);
        void Verificar_Motor(Motor *m, ESTADO_MOTOR estado_antes, int &avisos);
        void Verificar_Sensor(Sensor *s, float valor_antes, int &avisos);
        void Tratar_Alerta_Sensor(Sensor *s);
        void Arrefecer_Motor(Motor *m);
        // Definicoes globais dos tipos de motor (lidas do XML e gravadas no Relatorio)
        LimitesTemp limElet;
        LimitesTemp limComb;
        LimitesTemp limInd;
        float probElet;
        float probComb;
        float probInd;
};
#endif // FABRICA_H
