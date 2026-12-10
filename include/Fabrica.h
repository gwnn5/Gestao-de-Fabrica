/**
 * @file Fabrica.h
 * @brief Declaração da classe Fabrica, que gere utilizadores, motores e sensores.
 */
#ifndef FABRICA_H
#define FABRICA_H
#include "uteis.h"
#include "Motor.h"
#include "Sensor.h"
#include "user.h"
#include <list>
#include <map>
#include <string>

/**
 * @brief Gere a fábrica e todos os seus dispositivos.
 *
 * É dona dos motores, dos sensores e dos utilizadores que recebe com Add:
 * apaga-os no Remover ou no destrutor. O utilizador passado ao construtor
 * pertence a quem criou a fábrica e nunca é apagado por ela.
 * Antes de alterar a fábrica verifica as permissões do utilizador atual.
 */
class Fabrica
{
    public:
        /**
         * @brief Cria a fábrica com valores por omissão (o Load substitui-os pelos do XML).
         * @param ut Utilizador que cria e opera a fábrica (continua a pertencer a quem o criou).
         */
        Fabrica(User *ut);
        /**
         * @brief Liberta a memória de todos os motores, sensores e utilizadores adicionados.
         */
        virtual ~Fabrica();
        /**
         * @brief Avisa o gestor sobre um problema no dispositivo com este ID.
         *
         * Explica o problema a partir do estado atual (motor quente, parado,
         * avariado, sensor em alerta...) e guarda o aviso no histórico.
         * @param _id ID do motor ou sensor.
         */
        void Avisar_gestor(int _id);
        /**
         * @brief Procura um sensor pelo ID.
         * @param id ID do sensor.
         * @return Ponteiro para o sensor, ou NULL se não existir.
         */
        Sensor *Procurar_Sensor(int id);

        /**
         * @brief Procura um motor pelo ID.
         * @param id ID do motor.
         * @return Ponteiro para o motor, ou NULL se não existir.
         */
        Motor *Procurar_Motor(int id);
        /**
         * @brief Carrega a configuração, os motores e os sensores de um ficheiro XML.
         *
         * Usa a biblioteca pugixml. Lê as DEFINICOES (nome, horário, vizinhança,
         * dimensão e faixas de temperatura de cada tipo de motor), cria os motores
         * e os sensores e adiciona-os com Add. Tags em falta ou com valores
         * inválidos são avisadas e ficam com o valor por omissão. Também serve
         * para carregar um estado guardado (Relatorio ou Estado.txt).
         * @param ficheiro Caminho do ficheiro XML.
         * @return true se o ficheiro foi lido; false se não abriu ou não é XML válido.
         */
        bool Load(const string &ficheiro);
        /**
         * @brief Adiciona um utilizador.
         *
         * Só aceita se o utilizador atual tiver permissão para adicionar, se o
         * ID ainda não existir e, para um Admin, se quem adiciona também for Admin.
         * @param ut Utilizador a adicionar.
         * @return true se foi aceite (a fábrica fica dona dele); se devolver
         *         false, quem chamou continua dono do objeto e deve apagá-lo.
         */
        bool Add(User *ut);
        /**
         * @brief Adiciona um motor, se o utilizador atual tiver permissão e o ID for novo.
         * @param m Motor a adicionar.
         * @return true se foi aceite (a fábrica fica dona dele); se devolver
         *         false, quem chamou continua dono do objeto e deve apagá-lo.
         */
        bool Add(Motor *m);
        /**
         * @brief Adiciona um sensor, se o utilizador atual tiver permissão e o ID for novo.
         * @param s Sensor a adicionar.
         * @return true se foi aceite (a fábrica fica dona dele); se devolver
         *         false, quem chamou continua dono do objeto e deve apagá-lo.
         */
        bool Add(Sensor *s);
        /**
         * @brief Tira o sensor da fábrica e liberta a sua memória (só com permissão para remover).
         * @param s Sensor a remover.
         * @return true se foi removido.
         */
        bool Remover(Sensor *s);
        /**
         * @brief Tira o motor da fábrica e liberta a sua memória (só com permissão para remover).
         * @param m Motor a remover.
         * @return true se foi removido.
         */
        bool Remover(Motor *m);
        /**
         * @brief Tira o utilizador da fábrica e liberta a sua memória (só com permissão para remover).
         *
         * Não permite remover o utilizador atual nem o que criou a fábrica,
         * para o sistema nunca ficar sem utilizador.
         * @param ut Utilizador a remover.
         * @return true se foi removido.
         */
        bool Remover(User *ut);
        /**
         * @brief Procura um utilizador pelo ID (incluindo o que criou a fábrica).
         * @param id ID do utilizador.
         * @return Ponteiro para o utilizador, ou NULL se não existir.
         */
        User *Procurar_User(int id);
        /**
         * @brief Passa a operar com o utilizador indicado (as permissões passam a ser as dele).
         * @param id ID do utilizador.
         * @return false se não existir nenhum utilizador com este ID.
         */
        bool Trocar_Utilizador(int id);
        /// @brief Devolve o utilizador que está a operar o sistema.
        /// @return Utilizador atual.
        User *Get_Utilizador_Atual() const { return utilizadorAtual; }
        /**
         * @brief Escreve todos os utilizadores, marcando o atual com '*'.
         * @param f Stream de saída (por omissão, o ecrã).
         */
        void Listar_Utilizadores(ostream &f = std::cout);

        /**
         * @brief Cria um motor do tipo indicado, com as faixas e a probabilidade de avaria desse tipo.
         *
         * Não o adiciona: quem chama faz Add, ou delete se o Add falhar.
         * @param tipo Etiqueta do XML: "MCOMBUSTAO", "MELETRICO" ou "MINDUCAO".
         * @param id ID do motor.
         * @param marca Marca do motor.
         * @param p Posição (x, y) na fábrica.
         * @param consumo Consumo por hora.
         * @return O motor criado, ou NULL se o tipo não existir.
         */
        Motor *Criar_Motor(string tipo, int id, string marca, Posicao p, float consumo);
        /**
         * @brief Cria um sensor do tipo indicado.
         *
         * Não o adiciona: quem chama faz Add, ou delete se o Add falhar.
         * @param tipo Etiqueta do XML: "SHUMIDADE", "SLUZ", "SFUMO", "SMISSIL", "STEMPERATURA" ou "SFOGO".
         * @param id ID do sensor.
         * @param marca Marca do sensor.
         * @param p Posição (x, y) na fábrica.
         * @param prob Probabilidade de avaria, em %.
         * @param valor_aviso Valor a partir do qual o sensor entra em alerta.
         * @param valor_atual Leitura inicial.
         * @return O sensor criado, ou NULL se o tipo não existir.
         */
        Sensor *Criar_Sensor(string tipo, int id, string marca, Posicao p,
                             float prob, float valor_aviso, float valor_atual);
        /**
         * @brief Escreve o nome, o horário e todos os motores e sensores em tabela.
         * @param f Stream de saída (por omissão, o ecrã).
         * @param cores true só para escrever numa consola que aceite cores.
         */
        void Listar(ostream &f = std::cout, bool cores = false);
        /**
         * @brief Escreve só as tabelas de motores e de sensores.
         *
         * O painel do simulador usa-as por baixo do seu próprio cabeçalho.
         * @param f Stream de saída (por omissão, o ecrã).
         * @param cores true só para escrever numa consola que aceite cores.
         */
        void Listar_Tabela(ostream &f = std::cout, bool cores = false);
        /**
         * @brief Põe em STOP o motor com este ID (não faz nada se não existir).
         * @param id_motor ID do motor.
         */
        void Desligar(int id_motor);
        /**
         * @brief Estado do motor com este ID.
         * @param id_motor ID do motor.
         * @return Estado do motor, ou STOP se não existir.
         */
        ESTADO_MOTOR Get_Estado(int id_motor);
        /**
         * @brief Lista os motores de um tipo e devolve-os numa lista nova.
         *
         * Aceita a etiqueta do XML ("MCOMBUSTAO") ou só o nome ("combustao").
         * @param Tipo Tipo de motor.
         * @param f Stream onde a lista é escrita (por omissão, o ecrã).
         * @return Lista nova com os motores do tipo pedido. Quem chama apaga
         *         a lista, mas nunca os motores, que continuam a ser da fábrica.
         */
        list<Motor *> *Listar_Tipo(string Tipo, ostream &f = std::cout);
        /**
         * @brief Manutenção de todos os dispositivos.
         *
         * Cada motor volta a uma temperatura aleatória dentro da sua faixa
         * VERDE e fica em RUN; os sensores avariados são reparados.
         * Só funciona se o utilizador atual tiver permissão de manutenção.
         * @return true se interveio em algum dispositivo.
         */
        bool Manutencao();

        /// @brief Muda o nome da fábrica (usado pelo Load).
        /// @param n Nome da empresa.
        void Set_Nome(string n);
        /// @brief Muda o horário da fábrica (usado pelo Load).
        /// @param abertura Hora de abertura.
        /// @param encerramento Hora de fecho.
        void Set_Horas(Hora abertura, Hora encerramento);
        /// @brief Muda o raio usado no aviso de humidade (usado pelo Load).
        /// @param v Raio da vizinhança.
        void Set_Vizinhanca(int v);
        /// @brief Muda a dimensão da fábrica (usado pelo Load).
        /// @param d Dimensão (x, y).
        void Set_Dimensao(Posicao d);
        /// @brief Devolve o nome da fábrica.
        /// @return Nome da empresa.
        string Get_Nome() const;

        /**
         * @brief Marcas de motores e sensores ordenadas da que mais avaria para a mais fiável.
         *
         * Em caso de empate, ordena alfabeticamente.
         * @return Lista nova com os nomes das marcas; quem chama faz delete da lista.
         */
        list<string> *Ranking_Dos_Fracos();
        /**
         * @brief Motores ordenados pelas horas trabalhadas (do maior para o menor).
         *
         * Em caso de empate, ordena pelo ID.
         * @return Lista nova de ponteiros; quem chama apaga a lista, nunca os motores.
         */
        list<Motor *> *Ranking_Dos_Mais_Trabalhadores();
        /**
         * @brief Grava em XML o estado de todos os dispositivos e o consumo do dia.
         *
         * Usa as mesmas tags do XML de configuração (com DEFINICOES), para o
         * simulador gráfico e o Load conseguirem ler o ficheiro. Acrescenta, para
         * cada motor, as horas trabalhadas no total e no dia (HORAS_DIA) e o
         * consumo do dia (consumo por hora x horas do dia), e no fim o
         * CONSUMO_TOTAL_DIA da fábrica.
         * @param fich_xml Nome do ficheiro XML a gerar (ex.: "Relatorio.xml").
         */
        void Relatorio(string fich_xml);
        /**
         * @brief Grava uma página HTML com o estado atual da fábrica, para ver no browser.
         * @param fich_html Nome do ficheiro HTML a gerar (ex.: "Fabrica.html").
         */
        void Listagem_HTML(string fich_html);

        /** @name Simulação
         *  @{
         */
        /**
         * @brief Simula uma hora de funcionamento.
         *
         * À hora de abertura começa um novo dia (as horas do dia de cada motor
         * voltam a zero) e arranca os motores; fora do horário pára-os.
         * Faz Run de motores e sensores e reage às classes de temperatura e
         * aos alertas. Depois de um alerta de míssil não faz nada.
         * @param hora Hora do dia (0 a 23).
         * @param dia Dia da simulação (só serve para o histórico de avisos).
         * @return Número de avisos enviados ao gestor nesta hora.
         */
        int Executar_Hora(int hora, int dia = 1);
        /**
         * @brief Indica se a fábrica está aberta a uma dada hora.
         *
         * Aberta entre a hora de abertura (incluída) e a de fecho (excluída);
         * também funciona com horários que passam a meia-noite.
         * @param hora Hora do dia (0 a 23).
         * @return true se a fábrica estiver aberta.
         */
        bool Esta_Aberta(int hora) const;
        /// @brief Devolve a hora de abertura.
        /// @return Hora de abertura (0 a 23).
        int Get_Hora_Abertura() const { return Hora_abertura.horas; }
        /// @brief Devolve a hora de fecho.
        /// @return Hora de fecho (0 a 23).
        int Get_Hora_Fecho() const { return Hora_encerramento.horas; }
        /// @brief Põe em START todos os motores parados (os avariados ficam como estão).
        void Arrancar_Motores();
        /// @brief Põe em STOP todos os motores que estão a trabalhar.
        /// @return Quantos motores estavam a trabalhar.
        int Parar_Motores();
        /**
         * @brief Conta os motores num dado estado (para o resumo da simulação).
         * @param estado Estado a contar.
         * @return Número de motores nesse estado.
         */
        int Contar_Motores(ESTADO_MOTOR estado) const;
        /// @brief Soma do consumo por hora dos motores que estão em RUN.
        /// @return Consumo atual da fábrica por hora.
        float Consumo_Atual() const;
        /** @} */

        /** @name Reações aos avisos dos sensores
         *  @{
         */
        /**
         * @brief Aviso de humidade: desliga os motores próximos de cada sensor de humidade em alerta.
         *
         * Um motor é desligado se estiver a trabalhar e a uma distância do
         * sensor menor ou igual à vizinhança definida no XML.
         * @param lm Lista onde são acrescentados os motores desligados.
         * @return Número de motores desligados.
         */
        int Aviso_Humidade(list<Motor *> &lm);
        /**
         * @brief Aviso de fumo (ou fogo): desliga todos os motores e mostra o vídeo das saídas.
         * @param lm Lista onde são acrescentados os motores desligados.
         * @param fich_video Vídeo com as zonas de saída da fábrica.
         * @return Número de motores desligados.
         */
        int Aviso_Fumo(list<Motor *> &lm, string fich_video);
        /**
         * @brief Aviso de luz: mostra o vídeo de bom regresso a casa.
         * @param fich_video Vídeo a mostrar.
         * @return Número de sensores de luz em alerta.
         */
        int Aviso_Luz(string fich_video);
        /**
         * @brief Aviso de míssil: mostra o vídeo dos abrigos e desliga a fábrica por completo.
         *
         * Pára todos os motores e guarda o estado atual em XML, para poder
         * ser retomado pelo Load ao reabrir o programa.
         * @param fvideo Vídeo com os abrigos.
         * @param festado Ficheiro onde o estado é guardado.
         */
        void Aviso_Missel(string fvideo, string festado = "Estado.txt");
        /// @brief Indica se a fábrica foi desligada por um alerta de míssil.
        /// @return true depois de um alerta de míssil: a fábrica não volta a trabalhar.
        bool Esta_Desligada() const { return desligada; }
        /** @} */

        /**
         * @brief Escreve o histórico de todos os avisos enviados ao gestor.
         * @param f Stream de saída (por omissão, o ecrã).
         */
        void Listar_Avisos(ostream &f = std::cout);
        /**
         * @brief Muda a leitura de um sensor e reage logo se ele entrar em alerta.
         *
         * Serve para testar os avisos no menu sem esperar pelo acaso.
         * @param id ID do sensor.
         * @param valor Nova leitura.
         * @return false se não existir nenhum sensor com este ID.
         */
        bool Forcar_Valor_Sensor(int id, float valor);

    private:
        string Nome;                 ///< Nome da empresa.
        Hora Hora_abertura;          ///< Hora a que a fábrica abre.
        Hora Hora_encerramento;      ///< Hora a que a fábrica fecha.

        int Vizinhanca;              ///< Raio usado no aviso de humidade.
        Posicao Dimensao;            ///< Dimensão da fábrica (x, y).

        User* utilizadorAtual;       ///< Quem está a operar o sistema.
        list<User*> listaUsers;      ///< Utilizadores adicionados com Add (apagados no destrutor).
        list<Motor*> listaMotores;   ///< Motores da fábrica (apagados no destrutor).
        list<Sensor*> listaSensores; ///< Sensores da fábrica (apagados no destrutor).
        User* utilizadorInicial;     ///< Quem criou a fábrica (não é apagado por ela).

        /// Última classe de temperatura de cada motor (por ID): o gestor só é
        /// avisado quando a classe muda, e não a cada hora.
        map<int, CLASSE_TEMP> ultimaClasse;
        /// Se cada sensor (por ID) já estava em alerta: o gestor só é avisado
        /// quando o alerta começa.
        map<int, bool> sensorEmAlerta;

        list<string> historicoAvisos;   ///< Histórico de avisos, com o dia e a hora de cada um.
        int diaAtual;                ///< Dia atual da simulação.
        int horaAtual;               ///< Hora atual da simulação (-1 antes de a simulação começar).
        bool desligada;              ///< Fica true depois de um alerta de míssil.

        string videoSaidas;          ///< Vídeo do aviso de fumo (pasta "videos" do projeto).
        string videoBoaNoite;        ///< Vídeo do aviso de luz (pasta "videos" do projeto).
        string videoAbrigos;         ///< Vídeo do aviso de míssil (pasta "videos" do projeto).

        /**
         * @brief Indica se já existe um motor ou sensor com este ID.
         *
         * Motores e sensores partilham a mesma numeração no XML.
         * @param id ID a procurar.
         * @return true se o ID já estiver ocupado.
         */
        bool Id_Existe(int id);
        /**
         * @brief Escreve o aviso no ecrã e guarda-o no histórico, com o dia e a hora.
         * @param mensagem Texto do aviso.
         */
        void Registar_Aviso(const string &mensagem);
        /**
         * @brief Abre um vídeo no leitor do sistema sem parar o programa.
         *
         * Se o ficheiro não existir, só avisa: a simulação continua.
         * @param fich Caminho do vídeo.
         */
        void Abrir_Video(const string &fich);
        /**
         * @brief Reage ao estado de um motor depois de uma hora de trabalho.
         *
         * Se acabou de avariar, avisa o gestor; no VERMELHO pára o motor e
         * avisa; no AMARELO avisa só quando entra nessa classe.
         * @param m Motor a verificar.
         * @param estado_antes Estado do motor antes do Run desta hora.
         * @param avisos Contador de avisos desta hora (é incrementado).
         */
        void Verificar_Motor(Motor *m, ESTADO_MOTOR estado_antes, int &avisos);
        /**
         * @brief Reage à leitura de um sensor: avisa se avariou ou se entrou em alerta.
         *
         * Enquanto o alerta se mantiver não volta a avisar.
         * @param s Sensor a verificar.
         * @param valor_antes Leitura antes do Run desta hora.
         * @param avisos Contador de avisos desta hora (é incrementado).
         */
        void Verificar_Sensor(Sensor *s, float valor_antes, int &avisos);
        /**
         * @brief Um sensor entrou em alerta: avisa o gestor e chama a reação do tipo de sensor.
         *
         * Humidade, fumo/fogo, luz e míssil têm reação própria; o de
         * temperatura ambiente só avisa o gestor.
         * @param s Sensor em alerta.
         */
        void Tratar_Alerta_Sensor(Sensor *s);
        /**
         * @brief Um motor parado ou avariado arrefece 10 graus por hora (até aos 20°).
         * @param m Motor a arrefecer.
         */
        void Arrefecer_Motor(Motor *m);
        LimitesTemp limElet;   ///< Faixas de temperatura dos motores elétricos (lidas do XML).
        LimitesTemp limComb;   ///< Faixas de temperatura dos motores de combustão (lidas do XML).
        LimitesTemp limInd;    ///< Faixas de temperatura dos motores de indução (lidas do XML).
        float probElet;        ///< Probabilidade de avaria dos motores elétricos, em %.
        float probComb;        ///< Probabilidade de avaria dos motores de combustão, em %.
        float probInd;         ///< Probabilidade de avaria dos motores de indução, em %.
};
#endif // FABRICA_H
