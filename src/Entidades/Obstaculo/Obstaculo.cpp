#include "Obstaculo.h"

CMD::Entidades::Obstaculos::Obstaculo::Obstaculo():
    Entidade(),
    danoso(false)
{
}

CMD::Entidades::Obstaculos::Obstaculo::~Obstaculo()
{
}

void CMD::Entidades::Obstaculos::Obstaculo::salvarDataBuffer() {
    Entidade::salvarDataBuffer();
    buffer << "Obstaculo\n"
           << danoso << "\n";
}

void CMD::Entidades::Obstaculos::Obstaculo::carregarDataBuffer() {
    Entidade::carregarDataBuffer();

    std::string str;
    buffer >> str;
    if (str != std::string("Obstaculo")) {
        std::cerr << "erro: dados inválidos em Obstaculo::carregarDataBuffer()" << std::endl;
        buffer.setstate(std::ios::failbit);
        return;
    }

    buffer >> danoso;
}
