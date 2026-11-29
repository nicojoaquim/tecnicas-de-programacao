#pragma once

#include "Obstaculo.h"
#include <map>
#include <vector>
#include <utility>
namespace CMD{
    namespace Entidades{
        namespace Obstaculos{
            class Cogumelo : public Obstaculo
            {
            private:
                short int densidade;
                sf::Vector2f escalaInicial;
                float fatorEscala;
                const float escalaMaxima;
                const float velocidadeCrescimento;
                bool escalaInicializada;
                bool crescendo;
                std::map<Personagens::Jogador*, float> cooldownDano;//um cooldown para os jogadores
                std::vector<std::pair<int, float> > cooldownsSalvos;

            public:
                Cogumelo();
                ~Cogumelo();
                void executar();
                void obstaculizar(Personagens::Jogador* p);
                void salvar();
                void carregar();
                void acao();
                void reconectarJogadores(Personagens::Jogador* jogador1,
                                         Personagens::Jogador* jogador2);
            protected:
                void salvarDataBuffer();
                void carregarDataBuffer();
            };
        }
    }
}
