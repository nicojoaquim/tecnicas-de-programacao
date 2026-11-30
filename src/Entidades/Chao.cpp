#include "Chao.h"

#include "../Tilemap.h"
#include "../Gerenciador/Grafico.h"
#include "../Gerenciador/Tempo.h"
#include "Personagem/Personagem.h"
#include "Obstaculo/Obstaculo.h"
#include "Projetil.h"
#include "../organiza.h"

#include <SFML/Window.hpp>

CMD::Entidades::Chao::Chao(Tile t):
    tipo(t)
{
    deve_salvar = true;

    if (tipo != VAZIO) {
        sf::Sprite* pSprite = new sf::Sprite;
        pSprite->setTexture(getTex());
        atribuirSprite(pSprite);
    }
}

CMD::Entidades::Chao::~Chao() {
    if (tipo != VAZIO && getFig() != NULL)
        delete getFig();
}

void CMD::Entidades::Chao::executar() {

}

void CMD::Entidades::Chao::salvar() {
    salvarEmArquivo("save/Chao.txt");
}

void CMD::Entidades::Chao::carregar() {
}

void CMD::Entidades::Chao::salvarDataBuffer() {
    Entidade::salvarDataBuffer();
    buffer << "Chao\n" << static_cast<int>(tipo) << "\n";
}

void CMD::Entidades::Chao::carregarDataBuffer() {
    std::string identificador;
    int tipoSalvo;

    if (getFig() == NULL)
        setFig(new sf::Sprite);

    Entidade::carregarDataBuffer();
    if (buffer.fail())
        return;

    buffer >> identificador >> tipoSalvo;
    if (identificador != "Chao"
        || tipoSalvo < RAM0 || tipoSalvo > CPU11) {
        std::cerr << "erro: dados inválidos em Chao::carregarDataBuffer()"
                  << std::endl;
        buffer.setstate(std::ios::failbit);
        return;
    }

    tipo = static_cast<Tile>(tipoSalvo);
    getFig()->setTexture(getTex(), true);
    const sf::FloatRect limites = getFig()->getLocalBounds();
    getFig()->setOrigin(limites.width / 2.f, limites.height / 2.f);
}

const sf::Texture& CMD::Entidades::Chao::getTex() const {
    if (tipo >= RAM0 && tipo <= RAM11)
        return pGG->getTexAmbienteRAM(tipo - RAM0);

    if (tipo >= CPU0 && tipo <= CPU11)
        return pGG->getTexAmbienteCPU(tipo - CPU0);

    std::cerr << "Tipo de tile de chão inválido em Chao::getTex(): "
              << tipo << std::endl;
    return pGG->getTexPlataforma();
}

void CMD::Entidades::Chao::impedirQuedaPSG(Personagens::Personagem* pP){
    if(pP == NULL){
        std::cerr << "Entidade nula querendo atravessar o chao" << std::endl;
        return;
    }

    const float dx = pP->getX() - getX();
    const float dy = pP->getY() - getY();
    const float interx =
        (pP->getLargura() + getLargura()) / 2.f - std::abs(dx);
    const float intery =
        (pP->getAltura() + getAltura()) / 2.f - std::abs(dy);
    if (interx <= 0.f)
        return;

    if (intery <= 0.f) {
        const float dt = Gerenciador::GTempo::getSegundos();
        const float velocidadeY = pP->getV().y;
        const float topoChao = getY() - getAltura() / 2.f;
        const float baseAnterior =
            pP->getY() + pP->getAltura() / 2.f - velocidadeY * dt;
        const float baseAtual = pP->getY() + pP->getAltura() / 2.f;
        if (velocidadeY > 0.f && baseAnterior <= topoChao
            && baseAtual >= topoChao) {
            pP->setPosicao({
                pP->getX(),
                topoChao - pP->getAltura() / 2.f
            });
            pP->setVy(0.f);
            pP->setEstaNoChao(true);
        }
        return;
    }

    if (interx < intery) {
        if (dx < 0.f)
            pP->setPosicao({ pP->getX() - interx, pP->getY() });
        else
            pP->setPosicao({ pP->getX() + interx, pP->getY() });
    } else {
        if (dy < 0.f) {
            pP->setPosicao({
                pP->getX(),
                getY() - (getAltura() + pP->getAltura())/2.f
            });
            pP->setVy(0);
            pP->setEstaNoChao(true);
        }
        else {
            pP->setPosicao({
                pP->getX(),
                getY() + (getAltura() + pP->getAltura())/2.f
            });
            pP->setVy(0);
            pP->setEstaNoChao(false);
        }
    }
}

void CMD::Entidades::Chao::impedirQuedaOBS(Obstaculos::Obstaculo* pO){
    if(pO == NULL){
        std::cerr << "Entidade nula querendo atravessar o chao" << std::endl;
        return;
    }

    const float dx = pO->getX() - getX();
    const float dy = pO->getY() - getY();
    const float interx =
        (pO->getLargura() + getLargura()) / 2.f - std::abs(dx);
    const float intery =
        (pO->getAltura() + getAltura()) / 2.f - std::abs(dy);
    if (interx <= 0.f)
        return;

    if (intery <= 0.f) {
        const float dt = Gerenciador::GTempo::getSegundos();
        const float velocidadeY = pO->getV().y;
        const float topoChao = getY() - getAltura() / 2.f;
        const float baseAnterior =
            pO->getY() + pO->getAltura() / 2.f - velocidadeY * dt;
        const float baseAtual = pO->getY() + pO->getAltura() / 2.f;
        if (velocidadeY > 0.f && baseAnterior <= topoChao
            && baseAtual >= topoChao) {
            pO->setPosicao({
                pO->getX(),
                topoChao - pO->getAltura() / 2.f
            });
            pO->setVy(0.f);
        }
        return;
    }

    if (interx < intery) {
        if (dx < 0.f)
            pO->setPosicao({ pO->getX() - interx, pO->getY() });
        else
            pO->setPosicao({ pO->getX() + interx, pO->getY() });
    } else {
        if (dy < 0.f) {
            pO->setPosicao({
                pO->getX(),
                getY() - (getAltura() + pO->getAltura())/2.f
            });
            pO->setVy(0);
        }
        else {
            pO->setPosicao({
                pO->getX(),
                getY() + (getAltura() + pO->getAltura())/2.f
            });
            pO->setVy(0);
        }
    }
}

void CMD::Entidades::Chao::impedirQuedaPJT(Projetil* pPj){
    if(pPj == NULL){
        std::cerr << "Entidade nula querendo atravessar o chao" << std::endl;
        return;
    }

    const float dx = pPj->getX() - getX();
    const float dy = pPj->getY() - getY();
    const float interx =
        (pPj->getLargura() + getLargura()) / 2.f - std::abs(dx);
    const float intery =
        (pPj->getAltura() + getAltura()) / 2.f - std::abs(dy);
    if (interx <= 0.f || intery <= 0.f)
        return;

    if (interx < intery) {
        if (dx < 0.f)
            pPj->setPosicao({ pPj->getX() - interx, pPj->getY() });
        else
            pPj->setPosicao({ pPj->getX() + interx, pPj->getY() });
    } else {
        if (dy < 0.f) {
            pPj->setPosicao({
                pPj->getX(),
                getY() - (getAltura() + pPj->getAltura())/2.f
            });
            pPj->setVy(0);
        }
        else {
            pPj->setPosicao({
                pPj->getX(),
                getY() + (getAltura() + pPj->getAltura())/2.f
            });
            pPj->setVy(0);
        }
    }
}
