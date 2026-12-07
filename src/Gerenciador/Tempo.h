#pragma once

#include <SFML/System.hpp>

// Tempo é uma classe singleton
// conceito apresentado na oficina do peteco
// que é inspirado no livro do Gang of Four
namespace CMD
{
    namespace Gerenciador
    {
        class GTempo
        {
        public:
            static GTempo* getInstancia();
            static void reiniciarRelogio();
            static void descartarTempoDecorrido();
            static const float getSegundos();
            // static const sf::Int64 getMicrosegundos();

        private:
            GTempo();
            ~GTempo();
            static GTempo* pInstancia;
            static sf::Clock relogio;
            static sf::Time tempo;
        };
    }
}
