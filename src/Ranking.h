#pragma once

#include <string>
#include <vector>

namespace CMD
{
    struct RegistroRanking
    {
        std::string nome;
        int pontos;
    };

    class Ranking
    {
    private:
        std::vector<RegistroRanking> registros;
        std::string caminhoArquivo;

    public:
        explicit Ranking(
            const std::string& caminho = "save/ranking.txt");
        ~Ranking();
        void carregar();
        bool salvarResultado(const std::string& nome, int pontos);
        const std::vector<RegistroRanking>& getRegistros() const;
    };
}
