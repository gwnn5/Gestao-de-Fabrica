/**
 * @file Simulador.h
 * @brief Declaração da classe Simulador (ciclo da simulação e menu da tecla M).
 */
#ifndef SIMULADOR_H
#define SIMULADOR_H

#include "uteis.h"
#include "Fabrica.h"

/**
 * @brief Corre a simulação da fábrica hora a hora até o utilizador sair.
 *
 * A simulação corre sempre, seja qual for o utilizador; as permissões
 * controlam o que cada um pode fazer no menu (ex.: só quem tem RUN
 * pode ligar e desligar motores).
 *
 * A cada hora o ecrã é redesenhado com um painel: motores e sensores em
 * tabela (com cores, se a consola as suportar) e os avisos dessa hora.
 * A qualquer momento, a tecla M pára a simulação e abre o menu; a
 * simulação só continua depois de uma opção ser escolhida e executada.
 *
 * O simulador usa a fábrica mas não é dono dela: quem a criou apaga-a.
 */
class Simulador
{
    public:
        /**
         * @brief Prepara a simulação para começar à hora de abertura do dia 1.
         * @param f Fábrica a simular (já carregada).
         * @param pausa_ms Tempo real, em milissegundos, entre duas horas simuladas
         *                 com a fábrica aberta (de noite passa 4 vezes mais depressa).
         */
        Simulador(Fabrica *f, int pausa_ms = 2000);
        /// @brief Repõe o terminal no modo normal, se o programa sair a meio da simulação.
        virtual ~Simulador();

        /**
         * @brief Ciclo principal: corre até ser escolhida a opção Sair no menu.
         *
         * Em cada volta simula uma hora, mostra o painel e espera pela hora
         * seguinte, abrindo o menu se for carregada a tecla M. Termina também
         * se a fábrica for desligada por um alerta de míssil.
         */
        void Executar();

    private:
        Fabrica *fab;             ///< Fábrica simulada (não pertence ao simulador).
        int dia;                  ///< Dia atual da simulação (começa em 1).
        int hora;                 ///< Hora atual da simulação (0 a 23).
        int pausa_ms;             ///< Milissegundos reais entre duas horas simuladas.
        bool terminar;            ///< Fica true quando o utilizador escolhe Sair.
        bool cores;               ///< true se a consola aceita cores e limpar o ecrã.
        string fich_simulador;    ///< XML atualizado a cada hora para o simulador gráfico.
        string fich_relatorio;    ///< Relatório XML gravado ao fecho de cada dia.

        /**
         * @brief Simula a hora atual e mostra o painel dessa hora.
         *
         * Desvia o cout para guardar os avisos da fábrica, grava o XML do
         * simulador gráfico e, à hora de fecho, o relatório do dia.
         */
        void Executar_Hora_Atual();
        /// @brief Passa à hora seguinte (depois das 23h começa um novo dia).
        void Avancar_Relogio();
        /**
         * @brief Espera um tempo, em pequenos intervalos, a ver se é carregada a tecla M.
         * @param ms Milissegundos a esperar.
         * @return true se entretanto foi carregada a tecla M.
         */
        bool Esperar_Tecla_M(int ms);

        /**
         * @brief Desenha o painel da hora: cabeçalho, tabelas e avisos.
         * @param eventos Texto que a fábrica escreveu durante a hora (avisos ao gestor, abertura, fecho...).
         * @param avisos Número de avisos enviados ao gestor nesta hora.
         */
        void Mostrar_Painel(const string &eventos, int avisos);
        /// @brief Limpa o ecrã (ou só muda de linha, se a saída não for uma consola).
        void Limpar_Ecra();
        /**
         * @brief Código de cor ANSI, se a consola tiver cores.
         * @param codigo Código da cor (ex.: COR_VERDE).
         * @return O próprio código, ou "" se a consola não tiver cores.
         */
        string Cor(const char *codigo) const;

        /**
         * @brief Mostra o menu e executa uma opção (a simulação fica parada entretanto).
         */
        void Menu();
        /**
         * @brief Executa a opção escolhida no menu.
         * @param opcao Número da opção.
         */
        void Executar_Opcao(int opcao);
        /// @brief Opção 2: lista os motores de um tipo.
        void Op_Listar_Tipo();
        /// @brief Opção 3: mostra o estado, a temperatura, as horas e as avarias de um motor.
        void Op_Estado_Motor();
        /// @brief Opção 4: desliga um motor (precisa de permissão RUN).
        void Op_Desligar_Motor();
        /// @brief Opção 5: liga um motor (precisa de permissão RUN e da fábrica aberta).
        void Op_Ligar_Motor();
        /// @brief Opção 6: adiciona um motor pedido ao utilizador.
        void Op_Adicionar_Motor();
        /// @brief Opção 7: adiciona um sensor pedido ao utilizador.
        void Op_Adicionar_Sensor();
        /// @brief Opção 8: adiciona um utilizador (só um Admin pode criar outro Admin).
        void Op_Adicionar_Utilizador();
        /// @brief Opção 9: remove um motor, um sensor ou um utilizador.
        void Op_Remover();
        /// @brief Opção 10: faz a manutenção de todos os dispositivos.
        void Op_Manutencao();
        /// @brief Opção 11: mostra as marcas que mais avariam e os motores que mais trabalharam.
        void Op_Rankings();
        /// @brief Opção 12: grava o relatório XML.
        void Op_Relatorio();
        /// @brief Opção 13: grava a listagem HTML.
        void Op_HTML();
        /// @brief Opção 14: lista os utilizadores e permite trocar de utilizador.
        void Op_Utilizadores();
        /// @brief Opção 15: muda a velocidade da simulação.
        void Op_Velocidade();
        /// @brief Opção 17: muda a leitura de um sensor para testar a reação da fábrica.
        void Op_Testar_Aviso();

        /**
         * @brief Verifica uma permissão e explica ao utilizador quando não a tem.
         * @param permitido Resultado da pergunta de permissão (ex.: PodeRun()).
         * @param acao Descrição da ação, para a mensagem de erro.
         * @return O próprio valor de permitido.
         */
        bool Tem_Permissao(bool permitido, const string &acao);

        /**
         * @brief Lê um número inteiro do teclado (repete a pergunta se a resposta for inválida).
         * @param pergunta Texto mostrado ao utilizador.
         * @return Número lido (0 se a entrada acabar).
         */
        int Ler_Inteiro(const string &pergunta);
        /**
         * @brief Lê um número real do teclado; aceita a vírgula decimal ("0,5").
         * @param pergunta Texto mostrado ao utilizador.
         * @return Número lido (0 se a entrada acabar).
         */
        float Ler_Real(const string &pergunta);
        /**
         * @brief Lê uma linha de texto do teclado.
         * @param pergunta Texto mostrado ao utilizador.
         * @param omissao Valor devolvido se a resposta ficar vazia; sem omissão, volta a perguntar.
         * @return Texto lido.
         */
        string Ler_Texto(const string &pergunta, const string &omissao = "");
        /// @brief Lê as coordenadas X e Y de uma posição.
        /// @return Posição lida.
        Posicao Ler_Posicao();
};

#endif // SIMULADOR_H
