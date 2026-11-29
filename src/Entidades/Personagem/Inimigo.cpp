#include "Inimigo.h"
#include "Jogador.h"
CMD::Entidades::Personagens::Inimigo::Inimigo():
    Personagem(),
    agresividade(1),
    recompenca(1)
{
}

CMD::Entidades::Personagens::Inimigo::~Inimigo()
{
}

void CMD::Entidades::Personagens::Inimigo::salvarDataBuffer() {
    Personagem::salvarDataBuffer();
    buffer << "Inimigo\n"
           << agresividade << "\n";
}

void CMD::Entidades::Personagens::Inimigo::carregarDataBuffer() {
    Personagem::carregarDataBuffer();

    std::string str;
    buffer >> str;
    if (str != std::string("Inimigo")) {
        std::cerr << "erro: dados inválidos em Inimigo::carregarDataBuffer()" << std::endl;
        buffer.setstate(std::ios::failbit);
        return;
    }

    buffer >> agresividade;
}

void CMD::Entidades::Personagens::Inimigo::pontuacaoRecebida(Jogador*pJog){
    if(pJog!=NULL)
        for(int i=0;i<recompenca;i++)
            ++(*pJog);
}
