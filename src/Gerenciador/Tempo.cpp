#include "Tempo.h"

using namespace CMD::Gerenciador;

GTempo* GTempo::pInstancia(NULL);
sf::Clock GTempo::relogio;
sf::Time GTempo::tempo(sf::Time::Zero);

GTempo* GTempo::getInstancia() {
    if (pInstancia == NULL)
        pInstancia = new GTempo;
    return pInstancia;
}

GTempo::GTempo() {
}

GTempo::~GTempo() {
}

void GTempo::reiniciarRelogio() {
    tempo = relogio.restart();
}

void GTempo::descartarTempoDecorrido() {
    relogio.restart();
    tempo = sf::Time::Zero;
}

const float GTempo::getSegundos() {
    return tempo.asSeconds();
}

// const sf::Int64 Tempo::getMicrosegundos() {
//     return tempo.asMicroseconds();
// }
