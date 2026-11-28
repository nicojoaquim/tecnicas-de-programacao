#include "Projetil.h"
#include "Personagem/Jogador.h"
#include "../Gerenciador/Grafico.h"
#include "../Gerenciador/Tempo.h"
#include "../organiza.h"

CMD::Entidades::Projetil::Projetil():
    Entidade(),
    ativo(false)
{
    sf::Sprite* pSprite = new sf::Sprite;
    pSprite->setTexture(pGG->getTexProjetil());
    atribuirSprite(pSprite);
}

CMD::Entidades::Projetil::~Projetil() {
    if (getFig() != NULL)
        delete getFig();
}

void CMD::Entidades::Projetil::executar() {
    if (!ativo)
        return;

    gravitar();
    mover();
}

void CMD::Entidades::Projetil::salvarDataBuffer() {
    Entidade::salvarDataBuffer();

    buffer << "Projetil\n"
           << ativo << "\n";
}

void CMD::Entidades::Projetil::carregarDataBuffer() {
    Entidade::carregarDataBuffer();

    std::string str;
    buffer >> str;
    if (str != std::string("Projetil")) {
        std::cerr << "erro: dados inválidos em Projetil::carregarDataBuffer()" << std::endl;
        return;
    }

    buffer >> ativo;
}

void CMD::Entidades::Projetil::salvar() {
    std::ofstream arquivo("save/Projetil.txt", std::ios::out | std::ios::app);
    if (!arquivo) {
        std::cerr << "erro ao salvar arquivo em Projetil::salvar()" << std::endl;
    }

    buffer.clear();
    Projetil::salvarDataBuffer();
    arquivo << buffer.str();
    arquivo.close();
}

void CMD::Entidades::Projetil::carregar() {
}

void CMD::Entidades::Projetil::mover() {
    if (!ativo)
        return;

    const float dt = Gerenciador::Tempo::getSegundos();
    Entidade::mover({ velocidade.x * dt, 0.f });

    if (pGG != NULL && pFig != NULL) {
        const sf::FloatRect limites = pFig->getGlobalBounds();
        const sf::Vector2u tamanhoJanela = pGG->getTamanhoJanela();
        if (limites.left > tamanhoJanela.x
            || limites.left + limites.width < 0.f
            || limites.top > tamanhoJanela.y
            || limites.top + limites.height < 0.f) {
            desativar();
        }
    }
}
//meio alto explicativo, mas ele vai até o alvo
void CMD::Entidades::Projetil::disparar(const sf::Vector2f origem,
    const sf::Vector2f alvo) {
    if (pFig == NULL) {
        std::cerr << "Sprite inexistente ao disparar projetil" << std::endl;
        return;
    }

    sf::Vector2f direcao = alvo - origem;
    const float distancia = std::sqrt(
        direcao.x * direcao.x + direcao.y * direcao.y
    );
    if (distancia > 0.f)
        direcao /= distancia;
    else
        direcao = sf::Vector2f(1.f, 0.f);

    const float velocidadeProjetil = 450.f;
    setPosicao(origem);
    setV(direcao * velocidadeProjetil);
    pFig->setRotation(std::atan2(direcao.y, direcao.x) * 180.f / 3.14159265f + 90.f);
    ativo = true;
}

void CMD::Entidades::Projetil::desativar() {
    ativo = false;
    setV(sf::Vector2f(0.f, 0.f));
}

const bool CMD::Entidades::Projetil::estaAtivo() const {
    return ativo;
}

void CMD::Entidades::Projetil::perfurar(Personagens::Jogador* pJ){
    if (!ativo || pJ == NULL || pJ->getNumVida() <= 0)
        return;

    pJ->operator--();
    desativar();
}
