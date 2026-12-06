#ifndef SIMULADOR_H
#define SIMULADOR_H

#include "uteis.h"
#include "Fabrica.h"

// Corre a simulacao da fabrica hora a hora ate o utilizador sair.
// A simulacao corre sempre, seja qual for o utilizador; as permissoes
// controlam o que cada um pode fazer no menu (ex.: so quem tem RUN
// pode ligar e desligar motores).
// A cada hora o ecra e redesenhado com um painel: motores e sensores em
// tabela (com cores, se a consola as suportar) e os avisos dessa hora.
// A qualquer momento, a tecla M para a simulacao e abre o menu; a
// simulacao so continua depois de uma opcao ser escolhida e executada.
// O simulador usa a fabrica mas nao e dono dela: quem a criou apaga-a.
class Simulador
{
    public:
        // pausa_ms: tempo real, em milissegundos, entre duas horas simuladas
        // com a fabrica aberta (de noite passa 4 vezes mais depressa).
        Simulador(Fabrica *f, int pausa_ms = 2000);
        virtual ~Simulador();

        // Ciclo principal: corre ate ser escolhida a opcao Sair no menu.
        void Executar();

    private:
        Fabrica *fab;
        int dia;
        int hora;
        int pausa_ms;
        bool terminar;
        bool cores;               // true se a consola aceita cores e limpar o ecra
        string fich_simulador;    // XML atualizado a cada hora para o simulador grafico
        string fich_relatorio;    // Relatorio XML gravado ao fecho de cada dia

        void Executar_Hora_Atual();
        void Avancar_Relogio();
        // Espera ms milissegundos. Devolve true se entretanto foi carregada a tecla M.
        bool Esperar_Tecla_M(int ms);

        // Painel redesenhado a cada hora. 'eventos' e o texto que a fabrica
        // escreveu durante a hora (avisos ao gestor, abertura, fecho...).
        void Mostrar_Painel(const string &eventos, int avisos);
        void Limpar_Ecra();
        // Devolve o codigo de cor, ou "" se a consola nao tiver cores.
        string Cor(const char *codigo) const;

        // Menu e as suas opcoes
        void Menu();
        void Executar_Opcao(int opcao);
        void Op_Listar_Tipo();
        void Op_Estado_Motor();
        void Op_Desligar_Motor();
        void Op_Ligar_Motor();
        void Op_Adicionar_Motor();
        void Op_Adicionar_Sensor();
        void Op_Adicionar_Utilizador();
        void Op_Remover();
        void Op_Manutencao();
        void Op_Rankings();
        void Op_Relatorio();
        void Op_HTML();
        void Op_Utilizadores();
        void Op_Velocidade();
        void Op_Testar_Aviso();

        // Verifica uma permissao e explica ao utilizador quando nao a tem.
        bool Tem_Permissao(bool permitido, const string &acao);

        // Leitura de dados do teclado (repetem a pergunta se a resposta for invalida)
        int Ler_Inteiro(const string &pergunta);
        float Ler_Real(const string &pergunta);
        string Ler_Texto(const string &pergunta, const string &omissao = "");
        Posicao Ler_Posicao();
};

#endif // SIMULADOR_H
