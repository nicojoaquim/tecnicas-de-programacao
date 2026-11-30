#include "Cogumelo.h"
#include "../Personagem/Jogador.h"
#include "../../Gerenciador/Grafico.h"
#include "../../Gerenciador/Tempo.h"
#include "../../organiza.h"

CMD::Entidades::Obstaculos::Cogumelo::Cogumelo():
    Obstaculo(),
    densidade(-1),
    escalaInicial(1.f, 1.f),
    fatorEscala(1.f),
    escalaMaxima(1.8f),
    velocidadeCrescimento(0.4f),
    escalaInicializada(false),
    crescendo(true),
    cooldownDano()
{
    danoso = true;

    sf::Sprite* pSprite = new sf::Sprite;
    pSprite->setTexture(pGG->getTexCogumelo());
    atribuirSprite(pSprite);
}

CMD::Entidades::Obstaculos::Cogumelo::~Cogumelo() {
    if (getFig() != NULL)
        delete getFig();
}

void CMD::Entidades::Obstaculos::Cogumelo::executar()
{
    gravitar();
    const float dt = Gerenciador::GTempo::getSegundos();
    for (std::map<Personagens::Jogador*, float>::iterator it = cooldownDano.begin();
         it != cooldownDano.end(); ++it) {
        it->second = std::max(0.f, it->second - dt);
    }

    acao();
}

void CMD::Entidades::Obstaculos::Cogumelo::obstaculizar(Personagens::Jogador *p)
{
    if (p== NULL) {
        std::cerr << "Jogador  nulo" << std::endl;
        return;
    }

    const float dx = p->getX() - getX();
    const float dy = p->getY() - getY();
    const float interx =
        (p->getLargura() + getLargura()) / 2.f - std::abs(dx);
    const float intery =
        (p->getAltura() + getAltura()) / 2.f - std::abs(dy);

    if (interx > 0.f && intery > 0.f) {
        std::map<Personagens::Jogador*, float>::iterator cooldown =
            cooldownDano.find(p);
        if (danoso
            && (cooldown == cooldownDano.end() || cooldown->second <= 0.f)) {
            p->operator--();
            cooldownDano[p] = 1.f;
        }

        if (interx < intery) {
            if (dx < 0.f) {
                p->setPosicao({ p->getX() - interx, p->getY() });
            } else {
                p->setPosicao({ p->getX() + interx, p->getY() });
            }
            velocidade.x = 0.f;
        }
        else {
            if (dy < 0.f) {
                p->setPosicao({ p->getX(), p->getY() - intery });
            } else {
                p->setPosicao({ p->getX(), p->getY() + intery });
            }
            velocidade.y = 0.f;
        }
    }
}

void CMD::Entidades::Obstaculos::Cogumelo::salvarDataBuffer() {
    Entidades::Obstaculos::Obstaculo::salvarDataBuffer();
    buffer << "Cogumelo\n"
           << densidade << "\n"
           << escalaInicial.x << " " << escalaInicial.y << "\n"
           << fatorEscala << "\n"
           << escalaInicializada << "\n"
           << crescendo << "\n"
           << cooldownDano.size() << "\n";
    for (std::map<Personagens::Jogador*, float>::const_iterator it = cooldownDano.begin();
         it != cooldownDano.end(); ++it)
        buffer << it->first->getId() << " " << it->second << "\n";
}

void CMD::Entidades::Obstaculos::Cogumelo::carregarDataBuffer() {
    Entidades::Obstaculos::Obstaculo::carregarDataBuffer();
    std::string str;
    buffer >> str;
    if (str != std::string("Cogumelo")) {
        std::cerr << "erro: dados inválidos em Cogumelo::carregarDataBuffer()" << std::endl;
        buffer.setstate(std::ios::failbit);
        return;
    }

    buffer >> densidade;
    buffer >> escalaInicial.x >> escalaInicial.y;
    buffer >> fatorEscala;
    buffer >> escalaInicializada;
    buffer >> crescendo;
    std::size_t quantidade;
    buffer >> quantidade;
    cooldownsSalvos.clear();
    for (std::size_t i = 0; i < quantidade; ++i) {
        int jogador;
        float tempo;
        buffer >> jogador >> tempo;
        cooldownsSalvos.push_back(std::make_pair(jogador, tempo));
    }
}

void CMD::Entidades::Obstaculos::Cogumelo::salvar() {
    salvarEmArquivo("save/Cogumelo.txt");
}

void CMD::Entidades::Obstaculos::Cogumelo::carregar() {

}

void CMD::Entidades::Obstaculos::Cogumelo::reconectarJogadores(
    Personagens::Jogador* jogador1, Personagens::Jogador* jogador2) {
    cooldownDano.clear();
    for (std::vector<std::pair<int, float> >::const_iterator it = cooldownsSalvos.begin();
         it != cooldownsSalvos.end(); ++it) {
        Personagens::Jogador* jogador =
            jogador1 != NULL && jogador1->getId() == it->first
            ? jogador1 : jogador2;
        if (jogador != NULL && jogador->getId() == it->first)
            cooldownDano[jogador] = it->second;
    }
}

void CMD::Entidades::Obstaculos::Cogumelo::acao(){
    if (getFig() == NULL)
        return;

    if (!escalaInicializada) {
        escalaInicial = getFig()->getScale();
        escalaInicializada = true;
    }

    const float posicaoBaseY = getY() + getAltura() / 2.f;
    const float dt = Gerenciador::GTempo::getSegundos();
    const float variacao = velocidadeCrescimento * dt;
    if (crescendo) {
        fatorEscala += variacao;
        if (fatorEscala >= escalaMaxima) {
            fatorEscala = escalaMaxima;
            crescendo = false;
        }
    } else {
        fatorEscala -= variacao;
        if (fatorEscala <= 1.f) {
            fatorEscala = 1.f;
            crescendo = true;
        }
    }

    getFig()->setScale(
        escalaInicial.x * fatorEscala,
        escalaInicial.y * fatorEscala
    );
    setPosicao({ getX(), posicaoBaseY - getAltura() / 2.f });

}
