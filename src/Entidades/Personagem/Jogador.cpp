#include "Jogador.h"

#include "Inimigo.h"
#include "../../Gerenciador/Tempo.h"
#include "../../Gerenciador/Grafico.h"
#include "../../Tilemap.h"

#include <SFML/Window/Keyboard.hpp>
#include "../../organiza.h"

using sf::Keyboard;
using sf::Vector2f;

CMD::Entidades::Personagens::Jogador::Jogador():
    Jogador(1, sf::String("Sem nome"))
{
}

CMD::Entidades::Personagens::Jogador::Jogador(int jogadorX, sf::String texto):
    Personagem(),
    pontos(0),
    jogador(jogadorX),
    nome(),
    recuando(false),
    pegajoso(false),
    tempoInvulneravel(0.f)
{
    num_vida = VIDA_INICIAL;
    nome.setString(texto);
    if (pGG != NULL)
        nome.setFont(pGG->getFonte());
}

CMD::Entidades::Personagens::Jogador::Jogador(int jogadorX,
                                              const sf::Font& fonte,
                                              sf::String texto):
    Personagem(),
    pontos(0),
    jogador(jogadorX),
    nome(texto, fonte, 20),
    recuando(false),
    pegajoso(false),
    tempoInvulneravel(0.f)
{
    num_vida = VIDA_INICIAL;
}

CMD::Entidades::Personagens::Jogador::~Jogador()
{
    if (getFig() != NULL)
        delete getFig();
}

void CMD::Entidades::Personagens::Jogador::carregarSprite() {
    sf::Sprite* pSprite = new sf::Sprite;

    if (jogador == 1)
        pSprite->setTexture(pGG->getTexJogador1());
    else
        pSprite->setTexture(pGG->getTexJogador2());

    atribuirSprite(pSprite);
}

//baseado na colisão de Hilze Vonck
bool CMD::Entidades::Personagens::Jogador::colidir(Personagens::Inimigo* pIn) {
    if (pIn == NULL) {
        std::cerr << "Inimigo nulo" << std::endl;
        return false;
    }

    const float dx = pIn->getX() - getX();
    const float dy = pIn->getY() - getY();
    const float interx =
        (getLargura() + pIn->getLargura()) / 2.f - std::abs(dx);
    const float intery =
        (getAltura() + pIn->getAltura()) / 2.f - std::abs(dy);

    if (interx > 0.f && intery > 0.f) {
        if (interx < intery) {
            if (dx > 0.f) {
                setPosicao({ getX() - interx, getY() });
                if (tempoInvulneravel <= 0.f)
                    velocidade.x = 0.f;
                pIn->danificar(this);
            } else {
                setPosicao({ getX() + interx, getY() });
                if (tempoInvulneravel <= 0.f)
                    velocidade.x = 0.f;
                pIn->danificar(this);
            }
        }
        else {
            if (dy > 0.f) {
                setPosicao({ getX(), getY() - intery });
                esta_no_chao = true; // fazer que nem no mário
                esmagar(pIn);
            } else {
                setPosicao({ getX(), getY() + intery });
                if (tempoInvulneravel <= 0.f)
                    velocidade.y = 0.f;
                pIn->danificar(this);
            }
        }
        return true;
    }
    return false;
}

void CMD::Entidades::Personagens::Jogador::executar() {
    gravitar();
    mover();
}

void CMD::Entidades::Personagens::Jogador::salvarDataBuffer() {
    Personagem::salvarDataBuffer();

    buffer << "Jogador\n"
           << pontos << "\n"
           << jogador << "\n"
           //<< nome.getString().getSize() << "\n"
           << nome.getString().toAnsiString() << "\n"
           << recuando << "\n"
           << pegajoso << "\n"
           << tempoInvulneravel << "\n";
}

void CMD::Entidades::Personagens::Jogador::carregarDataBuffer() {
    Personagem::carregarDataBuffer();
    std::cout << "Leitura do jogador\n";

    std::string str;
    buffer >> str;
    if (str != std::string("Jogador")) {
        std::cerr << "erro: dados inválidos em Jogador::carregarDataBuffer()" << std::endl;
        buffer.setstate(std::ios::failbit);
        return;
    }

    buffer >> pontos;
    buffer >> jogador;

    //int size_nome;
    //buffer >> size_nome;
    str.clear();
    std::getline(buffer, str);
    std::getline(buffer, str);
    nome.setString(sf::String(str));

    buffer >> recuando;
    buffer >> pegajoso;
    buffer >> tempoInvulneravel;
}

void CMD::Entidades::Personagens::Jogador::salvar() {
    salvarEmArquivo("save/Jogador.txt");
}

void CMD::Entidades::Personagens::Jogador::carregar() {}
void CMD::Entidades::Personagens::Jogador::carregar(std::ifstream& arquivo) {
    std::string linha;
    std::istringstream tamanhoStream;
    std::size_t tamanho;
    char extra;
    if (!std::getline(arquivo, linha)) {
        std::cerr << "erro: não há registro para carregar em Jogador::carregar()"
                  << std::endl;
        return;
    }

    tamanhoStream.str(linha);
    if (!(tamanhoStream >> tamanho) || (tamanhoStream >> extra)
        || tamanho > 16 * 1024 * 1024) {
        std::cerr << "erro: tamanho inválido em Jogador::carregar()" << std::endl;
        return;
    }

    std::string dados(tamanho, '\0');
    if (tamanho > 0)
        arquivo.read(&dados[0], static_cast<std::streamsize>(tamanho));
    if (!arquivo) {
        std::cerr << "erro: registro incompleto em Jogador::carregar()" << std::endl;
        return;
    }

    carregarDados(dados);
}

int & CMD::Entidades::Personagens::Jogador::operator++(){
    return ++pontos;
}

int CMD::Entidades::Personagens::Jogador::getPontos() const {
    return pontos;
}

void CMD::Entidades::Personagens::Jogador::setPegajoso(bool estado) {
    pegajoso = estado;
}

int CMD::Entidades::Personagens::Jogador::getJogador() const {
    return jogador;
}

void CMD::Entidades::Personagens::Jogador::receberDanoDeInimigo(
    int dano,
    const sf::Vector2f posicaoInimigo)
{
    if (num_vida <= 0 || tempoInvulneravel > 0.f || dano <= 0)
        return;

    num_vida = std::max(0, num_vida - dano);
    tempoInvulneravel = 1.f;

    const float diferencaX = getX() - posicaoInimigo.x;
    const float direcaoEmpurrao = diferencaX == 0.f
        ? (recuando ? 1.f : -1.f)
        : (diferencaX > 0.f ? 1.f : -1.f);
    velocidade.x = direcaoEmpurrao * 350.f;
    velocidade.y = -300.f;
    esta_no_chao = false;
}

void CMD::Entidades::Personagens::Jogador::reiniciar() {
    num_vida = VIDA_INICIAL;// VIDA_INICIAL/2;
    pontos = 0;
    velocidade = sf::Vector2f(0.f, 0.f);
    esta_no_chao = false;
    pegajoso = false;
    recuando = false;
    tempoInvulneravel = 0.f;
}

void CMD::Entidades::Personagens::Jogador::setJogador(int jogadorX) {
    jogador = jogadorX;
}

void CMD::Entidades::Personagens::Jogador::mover() {
    sf::Vector2f dv(0, 0);
    float dt = Gerenciador::GTempo::getSegundos();
    const float velocidadeVerticalAntes = velocidade.y;
    float ts = Tilemap::getTileSize();
    tempoInvulneravel = std::max(0.f, tempoInvulneravel - dt);
    const bool movimentoLento = pegajoso;
    pegajoso = false;

    const float aceleracaoHorizontal = movimentoLento ? 4*ts : 16*ts;
    const float velocidadeMaximaChao = movimentoLento ? 2*ts : 8*ts;
    const float velocidadeMaximaAr = movimentoLento ? 3.6*ts : 10*ts;

    const Keyboard::Key teclaPular = (jogador == 1) ? Keyboard::Up : Keyboard::W;
    const Keyboard::Key teclaEsquerda = (jogador == 1) ? Keyboard::Left : Keyboard::A;
    const Keyboard::Key teclaDireita = (jogador == 1) ? Keyboard::Right : Keyboard::D;

    if (esta_no_chao && Keyboard::isKeyPressed(teclaPular)) {
            //velocidade.y -= 900.;
            velocidade.y -= 18*Tilemap::getTileSize();
            esta_no_chao = false;
    }

    if (Keyboard::isKeyPressed(teclaEsquerda)){
        dv.x -= aceleracaoHorizontal;
        if(!recuando){
            recuando = true;
            getFig()->scale(-1,1);
        }
    }

    if (Keyboard::isKeyPressed(teclaDireita)){
        dv.x += aceleracaoHorizontal;
        if(recuando){
            recuando = false;
            getFig()->scale(-1,1);
        }
    }

    velocidade += dv;

    if(esta_no_chao)
    {
        velocidade.x *= 0.85f; // Desaceleração no chão, atrito

        if (std::abs(velocidade.x) < 1.f)
                velocidade.x = 0.f;

        if (std::abs(velocidade.x) > velocidadeMaximaChao) {

            if(velocidade.x > 0)
                velocidade.x = velocidadeMaximaChao;
            else
                velocidade.x = -velocidadeMaximaChao;
        }
    }
    else
    {
        velocidade.x *= 0.99f; // Desaceleração no ar, arrasto

        if (std::abs(velocidade.x) < 1.f)
                velocidade.x = 0.f;

        if (std::abs(velocidade.x) > velocidadeMaximaAr) {
            if(velocidade.x > 0)
                    velocidade.x = velocidadeMaximaAr;
            else
                velocidade.x = -velocidadeMaximaAr;
        }
    }

    Entidade::mover({
        velocidade.x * dt,
        (velocidade.y - velocidadeVerticalAntes) * dt
    });
    //std::cout << velocidade.x << "\t" << velocidade.y << "\t"<< std::endl;
}

void CMD::Entidades::Personagens::Jogador::esmagar(Personagens::Inimigo* pIn) {
    const int danoDoJog = 3;
    for (int i = 0; i < danoDoJog; ++i) {
        pIn->operator--();
        pIn->pontuacaoRecebida(this);
    }
}
