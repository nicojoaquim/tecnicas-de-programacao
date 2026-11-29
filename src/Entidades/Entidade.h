#pragma once

#include "../Ente.h"
#include "../Coordenadas.h"
#include <SFML/System/Vector2.hpp>
#include "../organiza.h"

// Usado para testar se é um vetor válido
#define INEXISTENTE (Vector2f(-99999999.f,-99999999.f))

namespace CMD
{
    namespace Entidades {
        class Entidade: public Ente
        {
        protected:
            //std::ostream & buffer;
            //std::ostringstream buffer;
            std::stringstream buffer;
            sf::Vector2f velocidade;
            bool dinamico;
            bool deve_salvar;

        public:
            Entidade();
            virtual ~Entidade();

            virtual void executar() = 0;
            virtual void salvar() = 0;
            virtual void carregar() = 0;
            bool carregarDados(const std::string& dados);

            void atribuirSprite(sf::Sprite* Fig);

            const sf::Vector2f getPosicao() const;
            void setPosicao(const sf::Vector2f posicao);
            const float getX() const;
            const float getY() const;

            void setVy(float y);
            void setVx(float x);
            const sf::Vector2f getV() const;
            void setV(const sf::Vector2f v);
            void gravitar();
            const sf::Vector2f getTamanho() const;
            const float getLargura() const;
            const float getAltura() const;

            void setDinamico(bool dim);
            const bool getDinamico() const;
            const bool deveSalvar() const;

            //sf::Vector2f& operator+=(sf::Vector2f& movimento);
            void mover(sf::Vector2f movimento);

        protected:
            virtual void salvarDataBuffer();
            virtual void carregarDataBuffer();
            void salvarEmArquivo(const char* caminho);
        };
    }
}
