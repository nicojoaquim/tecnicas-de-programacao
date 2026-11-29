#include "Ranking.h"

#include <cerrno>
#include <fstream>
#include <sstream>
#include "organiza.h"

CMD::Ranking::Ranking(const std::string& caminho):
    registros(),
    caminhoArquivo(caminho)
{
}

CMD::Ranking::~Ranking()
{
}

void CMD::Ranking::carregar()
{
    registros.clear();
    errno = 0;
    std::ifstream arquivo(caminhoArquivo.c_str());
    if (!arquivo) {
        if (errno != ENOENT)
            std::cerr << "Erro ao abrir " << caminhoArquivo << std::endl;
        return;
    }

    std::string linha;
    while (std::getline(arquivo, linha)) {
        if (linha.empty() || linha[0] == '#')
            continue;

        const std::string::size_type separador = linha.find('|');
        if (separador == std::string::npos || separador + 1 >= linha.size()) {
            std::cerr << "Registro inválido no ranking: " << linha << std::endl;
            continue;
        }

        std::istringstream conversor(linha.substr(0, separador));
        RegistroRanking registro;
        conversor >> registro.pontos;
        if (!conversor || conversor.peek() != std::char_traits<char>::eof()) {
            std::cerr << "Pontuação inválida no ranking: " << linha << std::endl;
            continue;
        }

        registro.nome = linha.substr(separador + 1);
        registros.push_back(registro);
    }

    if (arquivo.bad())
        std::cerr << "Erro ao ler " << caminhoArquivo << std::endl;

    std::stable_sort(
        registros.begin(),
        registros.end(),
        [](const RegistroRanking& primeiro, const RegistroRanking& segundo) {
            return primeiro.pontos > segundo.pontos;
        });
}

bool CMD::Ranking::salvarResultado(const std::string& nome, int pontos)
{
    if (nome.empty() || nome.find_first_of("|\r\n") != std::string::npos) {
        std::cerr << "Nome inválido para registrar no ranking" << std::endl;
        return false;
    }

    std::ofstream arquivo(caminhoArquivo.c_str(), std::ios::app);
    if (!arquivo) {
        std::cerr << "Erro ao abrir " << caminhoArquivo
                  << " para escrita" << std::endl;
        return false;
    }

    arquivo << pontos << '|' << nome << '\n';
    if (!arquivo) {
        std::cerr << "Erro ao gravar em " << caminhoArquivo << std::endl;
        return false;
    }

    RegistroRanking registro;
    registro.nome = nome;
    registro.pontos = pontos;
    registros.push_back(registro);
    std::stable_sort(
        registros.begin(),
        registros.end(),
        [](const RegistroRanking& primeiro, const RegistroRanking& segundo) {
            return primeiro.pontos > segundo.pontos;
        });
    return true;
}

const std::vector<CMD::RegistroRanking>& CMD::Ranking::getRegistros() const
{
    return registros;
}
