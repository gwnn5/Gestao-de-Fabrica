/**
 * @file Motor.h
 * @brief Declaração da classe abstrata Motor, dos estados e das faixas de temperatura.
 */
#ifndef MOTOR_H
#define MOTOR_H
#include "uteis.h"
#include "Dispositivo.h"

/**
 * @brief Estados possíveis de um motor.
 */
enum ESTADO_MOTOR {
    STOP,       ///< Parado.
    START,      ///< Em arranque; passa a RUN na próxima hora de trabalho.
    RUN,        ///< A funcionar.
    AVARIADO    ///< Avariado; só volta a funcionar depois da manutenção.
};
/**
 * @brief Classe (cor) de temperatura de um motor.
 */
enum CLASSE_TEMP  {
    VERDE,      ///< O motor está a funcionar bem.
    AMARELO,    ///< O motor está a aquecer: o gestor é avisado.
    VERMELHO    ///< O motor está muito quente: o gestor é avisado e o motor pára.
};

class Fabrica;

/**
 * @brief Intervalo de temperaturas [minimo, maximo], lido do XML como "0, 80".
 */
struct Faixa {
    int minimo;   ///< Temperatura mínima da faixa.
    int maximo;   ///< Temperatura máxima da faixa.
};

/**
 * @brief As três faixas de temperatura de um tipo de motor.
 */
struct LimitesTemp {
    /** @var LimitesTemp::verde
     *  @brief Faixa VERDE: o motor está a funcionar bem. */
    /** @var LimitesTemp::amarelo
     *  @brief Faixa AMARELO: o motor está a aquecer. */
    /** @var LimitesTemp::vermelho
     *  @brief Faixa VERMELHO: o motor deve parar. */
    Faixa verde, amarelo, vermelho;

    /**
     * @brief Devolve a cor correspondente a uma temperatura.
     *
     * Compara do mais quente para o mais frio: basta passar o início
     * de uma faixa para pertencer a ela.
     * @param temp Temperatura a classificar.
     * @return VERDE, AMARELO ou VERMELHO.
     */
    CLASSE_TEMP Classificar(float temp) const
    {
        if (temp >= vermelho.minimo) return VERMELHO;
        if (temp >= amarelo.minimo)  return AMARELO;
        return VERDE;
    }
};

/**
 * @brief Classe abstrata de todos os motores.
 *
 * Não se cria um Motor genérico: só MotorCombustao, MotorEletrico e
 * MotorInducao, que implementam os métodos virtuais puros.
 */
class Motor : public Dispositivo
{
    public:
        /**
         * @brief Cria um motor parado e a 20°.
         *
         * As faixas de temperatura são calculadas a partir de t_aviso e
         * t_paragem até ao Set_Limites, que o Load chama com as faixas do XML.
         * @param id Identificador único do motor.
         * @param marca Marca do motor.
         * @param p Posição (x, y) na fábrica.
         * @param consumo Consumo por hora de funcionamento.
         * @param t_aviso Temperatura de aviso (início do AMARELO).
         * @param t_paragem Temperatura de paragem (início do VERMELHO).
         * @param prob Probabilidade de avaria em cada hora, em %.
         */
        Motor(int id, string marca, Posicao p, float consumo, int t_aviso, int t_paragem, float prob);
        /// @brief Destrutor virtual.
        virtual ~Motor();
        /**
         * @brief Escreve os dados do motor (estado, temperatura, cor e consumo).
         * @param f Stream de saída.
         */
        void Mostrar(ostream &f) const override;

        /**
         * @brief Etiqueta XML do tipo de motor.
         * @return "MCOMBUSTAO", "MELETRICO" ou "MINDUCAO".
         */
        virtual string Get_Tipo() const = 0;
        /// @brief Devolve o estado atual do motor.
        /// @return STOP, START, RUN ou AVARIADO.
        ESTADO_MOTOR Get_Estado() const { return Estado; }

        /**
         * @brief Trabalha uma hora: pode avariar, aquece e soma uma hora trabalhada.
         *
         * Cada tipo de motor aquece a um ritmo diferente.
         */
        virtual void Run() = 0;
        /// @brief Põe o motor em arranque (START). Um motor avariado não arranca.
        virtual void Start() = 0;
        /// @brief Reinicia o motor. Um motor avariado não reinicia.
        virtual void Restart() = 0;
        /// @brief Pára o motor (STOP). Um motor avariado mantém-se AVARIADO.
        virtual void Stop() = 0;
        /**
         * @brief Indica se a temperatura atual já atingiu a temperatura de aviso.
         * @return true se o motor está quente.
         */
        virtual bool Estou_Quente() = 0;

        /// @brief Devolve a temperatura atual do motor.
        /// @return Temperatura em graus.
        float Get_Temperatura() const { return Valor_Temp_Atual; }
        /// @brief Devolve o consumo por hora do motor.
        /// @return Consumo por hora de funcionamento.
        float Get_Consumo() const { return Consumo_Hora; }
        /// @brief Devolve as horas que o motor trabalhou no dia atual.
        /// @return Horas em funcionamento desde a última abertura da fábrica.
        int Get_Horas_Dia() const { return Horas_Dia; }
        /// @brief Começa um novo dia de trabalho: põe a zero as horas do dia.
        ///
        /// Chamado pela fábrica à hora de abertura. As horas totais
        /// (Horas_Trabalhadas, usadas no ranking) não mudam.
        void Novo_Dia() { Horas_Dia = 0; }
        /**
         * @brief Cor atual, calculada a partir da temperatura e das faixas do tipo.
         * @return VERDE, AMARELO ou VERMELHO.
         */
        CLASSE_TEMP Get_Classe_Temp() const { return Limites.Classificar(Valor_Temp_Atual); }

        /**
         * @brief Devolve a faixa VERDE do motor.
         *
         * Usado na manutenção para repor uma temperatura normal.
         * @return Faixa de temperaturas VERDE.
         */
        Faixa Get_Faixa_Verde() const { return Limites.verde; }

        /// @brief Estado do motor em texto.
        /// @return "STOP", "START", "RUN" ou "AVARIADO".
        string GetEstadoString() const;
        /// @brief Classe de temperatura em texto.
        /// @return "VERDE", "AMARELO" ou "VERMELHO".
        string GetCorString() const;

        /**
         * @brief Muda a temperatura do motor (usado pelo Load e pela manutenção).
         * @param temp Nova temperatura.
         */
        void Set_Temperatura(float temp);
        /**
         * @brief Muda o estado do motor (usado pelo Load e pela manutenção).
         * @param novo_estado Novo estado.
         */
        void Set_Estado(ESTADO_MOTOR novo_estado);
        /**
         * @brief Define as faixas de temperatura do motor (lidas do XML).
         * @param novos_limites Faixas VERDE, AMARELO e VERMELHO do tipo do motor.
         */
        void Set_Limites(LimitesTemp novos_limites);

    protected:
        float Consumo_Hora;       ///< Consumo por hora de funcionamento.
        int Temp_Aviso;           ///< A partir daqui o motor está quente (início do AMARELO).
        int Temp_Paragem;         ///< A partir daqui o motor deve parar (início do VERMELHO).
        ESTADO_MOTOR Estado;      ///< Estado atual do motor.
        LimitesTemp Limites;      ///< Faixas de temperatura do tipo deste motor.
        float Valor_Temp_Atual;   ///< Temperatura atual, em graus.
        int Horas_Dia;            ///< Horas em funcionamento no dia atual (para o consumo do dia).
        /// @brief Estado em texto, usado pelo Mostrar.
        /// @return "STOP", "START", "RUN" ou "AVARIADO".
        string Estado_Para_Texto() const;
        /// @brief Classe de temperatura em texto, usado pelo Mostrar.
        /// @return "VERDE", "AMARELO" ou "VERMELHO".
        string Classe_Para_Texto() const;
        /**
         * @brief Executa um ciclo horário de funcionamento.
         *
         * Verifica se o motor avaria, aquece-o dentro do intervalo indicado
         * e incrementa as horas trabalhadas (no total e no dia). Motores parados ou avariados
         * não fazem nada; um motor em START passa a RUN.
         * @param aquecimento_min Graus mínimos que o motor aquece nesta hora.
         * @param aquecimento_max Graus máximos que o motor aquece nesta hora.
         */
        void Executar_Ciclo(int aquecimento_min, int aquecimento_max);
};

#endif // MOTOR_H
