#pragma once

#include <SFML/System.hpp>

// Tempo é uma classe singleton

namespace CMD
{
    namespace Gerenciador
    {
        class Tempo
        {
        public:
            static Tempo* getInstancia();
            static void reiniciarRelogio();
            static void descartarTempoDecorrido();
            static const float getSegundos();
            // static const sf::Int64 getMicrosegundos();

        private:
            Tempo();
            ~Tempo();
            static Tempo* pInstancia;
            static sf::Clock relogio;
            static sf::Time tempo;
        };
    }
}
