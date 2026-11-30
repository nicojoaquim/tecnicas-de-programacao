#pragma once

#include <SFML/Graphics.hpp>
#include "organiza.h"

namespace CMD
{
    namespace Gerenciador
    {
        class GGrafico;
        class GTempo;
    }

    class Ente
    {
    private:
        static int proximoId;

    protected:
        int id;
        static Gerenciador::GGrafico* pGG;
        Gerenciador::GTempo* pGT;
        sf::Sprite* pFig;
        // sf::Sprite possui coordenadas

    public:
        Ente();
        virtual ~Ente();
        virtual void executar() = 0;

        static void setGG(Gerenciador::GGrafico* pG);

        void desenhar();

        void setId(int idO);
        int getId();

        void setFig(sf::Sprite * Fig);
        sf::Sprite* getFig();
    };
}
