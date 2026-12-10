/**
 * @file user.h
 * @brief Utilizadores da fábrica: User (abstrata), Admin, Normal e Visitante.
 *
 * Cada tipo de utilizador tem permissões diferentes:
 * | Tipo      | Adicionar | Remover | Listar | Run | Manutenção |
 * |-----------|:---------:|:-------:|:------:|:---:|:----------:|
 * | Admin     | sim       | sim     | sim    | sim | sim        |
 * | Normal    | sim       | não     | sim    | sim | sim        |
 * | Visitante | não       | não     | sim    | não | não        |
 */
#ifndef USER_H
#define USER_H
#include <string>
using namespace std;

/**
 * @brief Classe abstrata de utilizador.
 *
 * Cada tipo de utilizador responde de forma diferente às perguntas de
 * permissão. A fábrica consulta-as antes de cada operação (ex.: Add).
 */
class User {
    protected:
        int Id;        ///< Identificador único do utilizador.
        string Nome;   ///< Nome do utilizador.
    public:
        /**
         * @brief Cria um utilizador.
         * @param id Identificador único do utilizador.
         * @param nome Nome do utilizador.
         */
        User(int id, string nome) : Id(id), Nome(nome) {}
        /// @brief Destrutor virtual, para apagar as subclasses através de um User*.
        virtual ~User() {}

        /// @brief Devolve o identificador do utilizador.
        /// @return ID do utilizador.
        int Get_Id() const { return Id; }
        /// @brief Devolve o nome do utilizador.
        /// @return Nome do utilizador.
        string Get_Nome() const { return Nome; }
        /// @brief Tipo de utilizador em texto.
        /// @return "ADMIN", "NORMAL" ou "VISITANTE".
        virtual string Get_Tipo() const = 0;

        /// @brief Indica se o utilizador pode adicionar utilizadores, motores e sensores.
        /// @return true se tem permissão.
        virtual bool PodeAdicionar() const = 0;
        /// @brief Indica se o utilizador pode remover utilizadores, motores e sensores.
        /// @return true se tem permissão.
        virtual bool PodeRemover() const = 0;
        /// @brief Indica se o utilizador pode listar e consultar a fábrica.
        /// @return true se tem permissão.
        virtual bool PodeListar() const = 0;
        /// @brief Indica se o utilizador pode ligar e desligar motores.
        /// @return true se tem permissão.
        virtual bool PodeRun() const = 0;
        /// @brief Indica se o utilizador pode fazer a manutenção dos dispositivos.
        /// @return true se tem permissão.
        virtual bool PodeManutencao() const = 0;
};

/**
 * @brief Administrador: pode fazer tudo.
 */
class Admin : public User {
    public:
        /**
         * @brief Cria um administrador.
         * @param id Identificador único do utilizador.
         * @param nome Nome do utilizador.
         */
        Admin(int id, string nome) : User(id, nome) {}
        /// @brief Tipo de utilizador em texto.
        /// @return "ADMIN".
        string Get_Tipo() const override { return "ADMIN"; }
        /// @brief O administrador pode adicionar.
        /// @return true.
        bool PodeAdicionar() const override { return true; }
        /// @brief O administrador pode remover.
        /// @return true.
        bool PodeRemover() const override { return true; }
        /// @brief O administrador pode listar.
        /// @return true.
        bool PodeListar() const override { return true; }
        /// @brief O administrador pode ligar e desligar motores.
        /// @return true.
        bool PodeRun() const override { return true; }
        /// @brief O administrador pode fazer manutenção.
        /// @return true.
        bool PodeManutencao() const override { return true; }
};

/**
 * @brief Utilizador normal: pode fazer tudo exceto remover.
 */
class Normal : public User {
    public:
        /**
         * @brief Cria um utilizador normal.
         * @param id Identificador único do utilizador.
         * @param nome Nome do utilizador.
         */
        Normal(int id, string nome) : User(id, nome) {}
        /// @brief Tipo de utilizador em texto.
        /// @return "NORMAL".
        string Get_Tipo() const override { return "NORMAL"; }
        /// @brief O utilizador normal pode adicionar.
        /// @return true.
        bool PodeAdicionar() const override { return true; }
        /// @brief O utilizador normal não pode remover.
        /// @return false.
        bool PodeRemover() const override { return false; }
        /// @brief O utilizador normal pode listar.
        /// @return true.
        bool PodeListar() const override { return true; }
        /// @brief O utilizador normal pode ligar e desligar motores.
        /// @return true.
        bool PodeRun() const override { return true; }
        /// @brief O utilizador normal pode fazer manutenção.
        /// @return true.
        bool PodeManutencao() const override { return true; }
};

/**
 * @brief Visitante: só pode listar.
 */
class Visitante : public User {
    public:
        /**
         * @brief Cria um visitante.
         * @param id Identificador único do utilizador.
         * @param nome Nome do utilizador.
         */
        Visitante(int id, string nome) : User(id, nome) {}
        /// @brief Tipo de utilizador em texto.
        /// @return "VISITANTE".
        string Get_Tipo() const override { return "VISITANTE"; }
        /// @brief O visitante não pode adicionar.
        /// @return false.
        bool PodeAdicionar() const override { return false; }
        /// @brief O visitante não pode remover.
        /// @return false.
        bool PodeRemover() const override { return false; }
        /// @brief O visitante pode listar.
        /// @return true.
        bool PodeListar() const override { return true; }
        /// @brief O visitante não pode ligar nem desligar motores.
        /// @return false.
        bool PodeRun() const override { return false; }
        /// @brief O visitante não pode fazer manutenção.
        /// @return false.
        bool PodeManutencao() const override { return false; }
};
#endif // USER_H