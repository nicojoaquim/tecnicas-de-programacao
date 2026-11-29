#pragma once

#include "Entidade.h"

namespace CMD{
    namespace Entidades{
        namespace Personagens{
            class Jogador;}
        class Projetil : public Entidade
        {
        protected:
            bool ativo;// se foi disparado

        public:
            Projetil();
            ~Projetil();
            void mover();
            void executar();
            void salvar();
            void carregar();
            void disparar(const sf::Vector2f origem, const sf::Vector2f alvo);
            void desativar();
            const bool estaAtivo() const;
            void perfurar(Personagens::Jogador* pJ);
        protected:
            void salvarDataBuffer();
            void carregarDataBuffer();
        };
    }
}
