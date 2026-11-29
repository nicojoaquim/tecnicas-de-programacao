#pragma once

#include "Inimigo.h"


namespace CMD {
    namespace Entidades {
        namespace Obstaculos {
            class Plataforma;
        }
        namespace Personagens {
            class AranhaGigante: public Inimigo
            {
            private:
                float raio;
                bool indoParaFrente;
                bool mudou_direcao;
                bool naPlatforma;
                Obstaculos::Plataforma* plataformaSuporte;//ponteiro para plataforma de suporte da aranha, a aranha é o inimigo que pode ficar em cima, já que os outros dois voam
                int idPlataformaSuporteSalva;
                bool tinhaPlataformaSuporte;
            public:
                AranhaGigante();
                ~AranhaGigante();
                void executar();
                void salvar();
                void carregar();
                void mover();
                void danificar(Jogador*pJog);
                const bool getNaPlataforma() const;
                void setNaPlataforma(bool estado);
                bool colidirPlataforma(Obstaculos::Plataforma* plataforma);
                void perderPlataforma();
                void reconectarPlataforma(Obstaculos::Plataforma* plataforma);
            protected:
                void salvarDataBuffer();
                void carregarDataBuffer();
            private:
                void morder(Jogador* pJog);
            };
        }
    }
}
