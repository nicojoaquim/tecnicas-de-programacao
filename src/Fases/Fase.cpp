#include "Fase.h"

#include "../Gerenciador/Grafico.h"
#include "../Gerenciador/Tempo.h"
#include "../Tilemap.h"
#include "../Listas/ListaEntidade.h"

#include "../Entidades/Entidade.h"
#include "../Entidades/Personagem/Jogador.h"
#include "../Entidades/Personagem/Inimigo.h"
#include "../Entidades/Personagem/AranhaGigante.h"
#include "../Entidades/Personagem/OlhoVoador.h"
#include "../Entidades/Personagem/Bruxa.h"
#include "../Entidades/Obstaculo/Plataforma.h"
#include "../Entidades/Obstaculo/Abobora.h"
#include "../Entidades/Obstaculo/Cogumelo.h"
#include "../Entidades/Projetil.h"
#include "../Entidades/Chao.h"

#include "../organiza.h"

#include <set>
#include <vector>

namespace {
    bool lerRegistros(const char* caminho, std::vector<std::string>& registros) {
        std::ifstream arquivo(caminho, std::ios::in | std::ios::binary);
        if (!arquivo) {
            std::cerr << "erro ao abrir save para leitura: " << caminho << std::endl;
            return false;
        }

        registros.clear();
        std::string linha;
        while (std::getline(arquivo, linha)) {
            std::istringstream tamanhoStream(linha);
            std::size_t tamanho;
            char extra;
            if (!(tamanhoStream >> tamanho) || (tamanhoStream >> extra)
                || tamanho > 16 * 1024 * 1024) {
                std::cerr << "registro inválido no arquivo " << caminho << std::endl;
                return false;
            }

            std::string registro(tamanho, '\0');
            if (tamanho > 0)
                arquivo.read(&registro[0], static_cast<std::streamsize>(tamanho));
            if (!arquivo) {
                std::cerr << "registro incompleto no arquivo " << caminho << std::endl;
                return false;
            }
            registros.push_back(registro);
        }
        return arquivo.eof();
    }

    bool limparArquivo(const char* caminho) {
        std::ofstream arquivo(caminho, std::ios::out | std::ios::trunc);
        if (!arquivo) {
            std::cerr << "erro ao limpar arquivo de save: " << caminho << std::endl;
            return false;
        }
        return true;
    }

    bool adicionarIds(const std::vector<std::string>& registros,
                      std::set<int>& ids, bool chao = false) {
        for (std::vector<std::string>::const_iterator it = registros.begin();
             it != registros.end(); ++it) {
            std::istringstream dados(*it);
            if (chao) {
                std::string tipo;
                int tile;
                if (!(dados >> tipo >> tile) || tipo != "Chao") {
                    std::cerr << "registro de chão inválido" << std::endl;
                    return false;
                }
            }

            char marcador = '\0';
            int id = 0;
            if (!(dados >> marcador >> id) || marcador != '#' || id <= 0
                || !ids.insert(id).second) {
                std::cerr << "ID ausente ou duplicado no save: " << id
                          << std::endl;
                return false;
            }
        }
        return true;
    }

    template <typename T>
    bool validarRegistros(const std::vector<std::string>& registros) {
        for (std::vector<std::string>::const_iterator it = registros.begin();
             it != registros.end(); ++it) {
            T* entidade = new T;
            const bool valido = entidade->carregarDados(*it);
            delete entidade;
            if (!valido)
                return false;
        }
        return true;
    }

    bool validarJogadores(const std::vector<std::string>& registros) {
        for (std::vector<std::string>::const_iterator it = registros.begin();
             it != registros.end(); ++it) {
            CMD::Entidades::Personagens::Jogador* jogador =
                new CMD::Entidades::Personagens::Jogador;
            jogador->carregarSprite();
            const bool valido = jogador->carregarDados(*it);
            delete jogador;
            if (!valido)
                return false;
        }
        return true;
    }
}

CMD::Fases::Fase::Fase():
    Ente(),
    GC(),
    lista_ents(),
    tilemap(),
    pJog1(NULL),
    pJog2(NULL),
    faseSolicitada(0),
    carregarAoIniciar(false),
    maxAranhasGigantes(6),
    maxPlataformas(5)
{
    tilemap.calcularTileSize(pGG->getTamanhoJanela());
    ///*
    std::cout << "Fase criada, tamanho_janela: "
              << pGG->getTamanhoJanela().x << " x " << pGG->getTamanhoJanela().y
              << "\ntile_size: " << tilemap.getTileSize()
              << std::endl;
    //*/

    // Necessário limpar relógio, pois
    // usaria o tempo decorrido no Menu
    pGT->reiniciarRelogio();

    // https://en.cppreference.com/cpp/numeric/random/srand
    std::srand(std::time(NULL));
}

CMD::Fases::Fase::~Fase(){
    Listas::Lista<Entidades::Entidade>::Iterador it;
    for(it = lista_ents.inicio(); it != lista_ents.fim(); ++it)
        if((*it)->getDinamico())
            destruirEntidade(*it);
}

int CMD::Fases::Fase::getFaseSolicitada() const {
    return faseSolicitada;
}

void CMD::Fases::Fase::setCarregarAoIniciar(bool carregar) {
    carregarAoIniciar = carregar;
}

void CMD::Fases::Fase::incluirJogador(Entidades::Personagens::Jogador* jogador) {
    if (jogador == NULL)
        return;

    if (pJog1 == NULL)
        pJog1 = jogador;
    else
        pJog2 = jogador;

    lista_ents.incluir(static_cast<Entidades::Entidade*>(static_cast<Entidades::Personagens::Personagem*>(jogador)));
    GC.incluirJogador(jogador);

    atualizarAlvosBruxas();

    const float escala = 2 * tilemap.getTileSize() / (float) jogador->getAltura();
    if(jogador->getFig()->getScale() == sf::Vector2f(1.f, 1.f))
        jogador->getFig()->setScale(escala, escala);
    std::cout << "Fase::incluirJogador() setScale " << escala << std::endl;

    const sf::Vector2u posicao =
        (pJog1 == jogador)
        ? sf::Vector2u{tilemap.getLargura()/3, tilemap.getAltura()/2}
        : sf::Vector2u{tilemap.getLargura()*2/3, tilemap.getAltura()/2};
    jogador->setPosicao(tilemap.getCentroTile(posicao));
}

void CMD::Fases::Fase::executarEntidades() {
    Listas::Lista<Entidades::Entidade>::Iterador it;
    // Entidades::Personagens::Personagem* personagem;
    // for(it = lista_ents.inicio(); it != lista_ents.fim();++it) {
    //     personagem = dynamic_cast<Entidades::Personagens::Personagem*>(*it);
    //     if (personagem != NULL && personagem->getNumVida() <= 0)
    //         continue;
    //     (*it)->executar();
    // }

    for (it = lista_ents.inicio(); it != lista_ents.fim(); ++it) {
        if (*it != NULL)
            (*it)->executar();
    }
}

void CMD::Fases::Fase::salvarEntidades() {
    Listas::Lista<Entidades::Entidade>::Iterador it;
    std::ofstream faseArquivo("save/Fase.txt", std::ios::out | std::ios::trunc);
    if (!faseArquivo) {
        std::cerr << "erro ao salvar identificador da fase" << std::endl;
        return;
    }
    faseArquivo << id << "\n";
    faseArquivo.close();
    if (!faseArquivo) {
        std::cerr << "erro ao gravar identificador da fase" << std::endl;
        return;
    }

    const char* arquivos[] = {
        "save/Jogador.txt", "save/AranhaGigante.txt", "save/OlhoVoador.txt",
        "save/Bruxa.txt", "save/Plataforma.txt", "save/Abobora.txt",
        "save/Cogumelo.txt", "save/Projetil.txt", "save/Chao.txt"
    };
    for (std::size_t i = 0; i < sizeof(arquivos) / sizeof(arquivos[0]); ++i) {
        if (!limparArquivo(arquivos[i]))
            return;
    }
    std::size_t quantidades[] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    std::set<int> idsSalvos;
    for (it = lista_ents.inicio(); it != lista_ents.fim(); ++it) {
        if (*it == NULL || !(*it)->deveSalvar())
            continue;

        if ((*it)->getId() <= 0 || !idsSalvos.insert((*it)->getId()).second) {
            std::cerr << "ID ausente ou duplicado ao salvar entidade: "
                      << (*it)->getId() << std::endl;
            return;
        }

        if (dynamic_cast<Entidades::Personagens::Jogador*>(*it) != NULL)
            ++quantidades[0];
        else if (dynamic_cast<Entidades::Personagens::AranhaGigante*>(*it) != NULL)
            ++quantidades[1];
        else if (dynamic_cast<Entidades::Personagens::OlhoVoador*>(*it) != NULL)
            ++quantidades[2];
        else if (dynamic_cast<Entidades::Personagens::Bruxa*>(*it) != NULL)
            ++quantidades[3];
        else if (dynamic_cast<Entidades::Obstaculos::Plataforma*>(*it) != NULL)
            ++quantidades[4];
        else if (dynamic_cast<Entidades::Obstaculos::Abobora*>(*it) != NULL)
            ++quantidades[5];
        else if (dynamic_cast<Entidades::Obstaculos::Cogumelo*>(*it) != NULL)
            ++quantidades[6];
        else if (dynamic_cast<Entidades::Projetil*>(*it) != NULL)
            ++quantidades[7];
        else if (dynamic_cast<Entidades::Chao*>(*it) != NULL)
            ++quantidades[8];
        (*it)->salvar();
    }

    std::vector<std::string> validacao;
    for (std::size_t i = 0; i < sizeof(arquivos) / sizeof(arquivos[0]); ++i) {
        if (!lerRegistros(arquivos[i], validacao))
            return;
        if (validacao.size() != quantidades[i]) {
            std::cerr << "quantidade de registros inválida em "
                      << arquivos[i] << std::endl;
            return;
        }
    }
    std::cout << "Save por tipo concluído" << std::endl;
}

void CMD::Fases::Fase::carregarEntidades() {
    std::ifstream faseArquivo("save/Fase.txt");
    int idFaseSalva;
    char extra;
    if (!faseArquivo || !(faseArquivo >> idFaseSalva)
        || (faseArquivo >> extra)
        || (idFaseSalva != -1 && idFaseSalva != -2)) {
        std::cerr << "identificador de fase inválido ou ausente no save"
                  << std::endl;
        return;
    }
    if (idFaseSalva != id) {
        faseSolicitada = idFaseSalva;
        return;
    }
    faseSolicitada = 0;

    std::vector<std::string> jogadores;
    std::vector<std::string> aranhas;
    std::vector<std::string> olhos;
    std::vector<std::string> bruxas;
    std::vector<std::string> plataformas;
    std::vector<std::string> aboboras;
    std::vector<std::string> cogumelos;
    std::vector<std::string> projeteis;
    std::vector<std::string> chao;
    if (!lerRegistros("save/Jogador.txt", jogadores)
        || !lerRegistros("save/AranhaGigante.txt", aranhas)
        || !lerRegistros("save/OlhoVoador.txt", olhos)
        || !lerRegistros("save/Bruxa.txt", bruxas)
        || !lerRegistros("save/Plataforma.txt", plataformas)
        || !lerRegistros("save/Abobora.txt", aboboras)
        || !lerRegistros("save/Cogumelo.txt", cogumelos)
        || !lerRegistros("save/Projetil.txt", projeteis)
        || !lerRegistros("save/Chao.txt", chao))
        return;

    const std::size_t quantidadeJogadores =
        (pJog1 != NULL ? 1u : 0u) + (pJog2 != NULL ? 1u : 0u);
    if (jogadores.size() != quantidadeJogadores) {
        std::cerr << "quantidade de jogadores do save não corresponde à fase"
                  << std::endl;
        return;
    }
    if (bruxas.size() != projeteis.size()) {
        std::cerr << "save inconsistente: cada Bruxa precisa de um projétil"
                  << std::endl;
        return;
    }
    std::set<int> ids;
    if (!adicionarIds(jogadores, ids)
        || !adicionarIds(aranhas, ids)
        || !adicionarIds(olhos, ids)
        || !adicionarIds(bruxas, ids)
        || !adicionarIds(plataformas, ids)
        || !adicionarIds(aboboras, ids)
        || !adicionarIds(cogumelos, ids)
        || !adicionarIds(projeteis, ids)
        || !adicionarIds(chao, ids, true))
        return;
    if (!validarJogadores(jogadores)
        || !validarRegistros<Entidades::Personagens::AranhaGigante>(aranhas)
        || !validarRegistros<Entidades::Personagens::OlhoVoador>(olhos)
        || !validarRegistros<Entidades::Personagens::Bruxa>(bruxas)
        || !validarRegistros<Entidades::Obstaculos::Plataforma>(plataformas)
        || !validarRegistros<Entidades::Obstaculos::Abobora>(aboboras)
        || !validarRegistros<Entidades::Obstaculos::Cogumelo>(cogumelos)
        || !validarRegistros<Entidades::Projetil>(projeteis)
        || !validarRegistros<Entidades::Chao>(chao))
        return;

    std::size_t indiceJogador = 0;
    if (pJog1 != NULL && !pJog1->carregarDados(jogadores[indiceJogador++]))
        return;
    if (pJog2 != NULL && !pJog2->carregarDados(jogadores[indiceJogador++]))
        return;

    GC.limparEntidadesDaFase();
    std::vector<Entidades::Entidade*> antigas;
    Listas::Lista<Entidades::Entidade>::Iterador it;
    for (it = lista_ents.inicio(); it != lista_ents.fim(); ++it) {
        if (*it != NULL && (*it)->getDinamico()
            && dynamic_cast<Entidades::Personagens::Jogador*>(*it) == NULL)
            antigas.push_back(*it);
    }
    for (std::vector<Entidades::Entidade*>::iterator antigo = antigas.begin();
         antigo != antigas.end(); ++antigo) {
        lista_ents.remover(*antigo);
        destruirEntidade(*antigo);
    }

    std::vector<Entidades::Personagens::AranhaGigante*> aranhasCarregadas;
    std::vector<Entidades::Personagens::Bruxa*> bruxasCarregadas;
    std::vector<Entidades::Projetil*> projeteisCarregados;
    std::vector<Entidades::Obstaculos::Plataforma*> plataformasCarregadas;

    for (std::size_t i = 0; i < aranhas.size(); ++i) {
        Entidades::Personagens::AranhaGigante* entidade =
            new Entidades::Personagens::AranhaGigante;
        if (!entidade->carregarDados(aranhas[i])) {
            delete entidade;
            return;
        }
        incluirEntidadeCarregada(entidade);
        aranhasCarregadas.push_back(entidade);
    }
    for (std::size_t i = 0; i < olhos.size(); ++i) {
        Entidades::Personagens::OlhoVoador* entidade =
            new Entidades::Personagens::OlhoVoador;
        if (!entidade->carregarDados(olhos[i])) {
            delete entidade;
            return;
        }
        incluirEntidadeCarregada(entidade);
    }
    for (std::size_t i = 0; i < bruxas.size(); ++i) {
        Entidades::Personagens::Bruxa* entidade =
            new Entidades::Personagens::Bruxa;
        if (!entidade->carregarDados(bruxas[i])) {
            delete entidade;
            return;
        }
        incluirEntidadeCarregada(entidade);
        entidade->setAlvos(pJog1, pJog2);
        bruxasCarregadas.push_back(entidade);
    }
    for (std::size_t i = 0; i < plataformas.size(); ++i) {
        Entidades::Obstaculos::Plataforma* entidade =
            new Entidades::Obstaculos::Plataforma;
        if (!entidade->carregarDados(plataformas[i])) {
            delete entidade;
            return;
        }
        incluirEntidadeCarregada(entidade);
        entidade->reconectarJogadores(pJog1, pJog2);
        plataformasCarregadas.push_back(entidade);
    }
    for (std::size_t i = 0; i < aboboras.size(); ++i) {
        Entidades::Obstaculos::Abobora* entidade =
            new Entidades::Obstaculos::Abobora;
        if (!entidade->carregarDados(aboboras[i])) {
            delete entidade;
            return;
        }
        incluirEntidadeCarregada(entidade);
    }
    for (std::size_t i = 0; i < cogumelos.size(); ++i) {
        Entidades::Obstaculos::Cogumelo* entidade =
            new Entidades::Obstaculos::Cogumelo;
        if (!entidade->carregarDados(cogumelos[i])) {
            delete entidade;
            return;
        }
        incluirEntidadeCarregada(entidade);
        entidade->reconectarJogadores(pJog1, pJog2);
    }
    for (std::size_t i = 0; i < projeteis.size(); ++i) {
        Entidades::Projetil* entidade = new Entidades::Projetil;
        if (!entidade->carregarDados(projeteis[i])) {
            delete entidade;
            return;
        }
        incluirEntidadeCarregada(entidade);
        projeteisCarregados.push_back(entidade);
    }
    for (std::size_t i = 0; i < chao.size(); ++i) {
        Entidades::Chao* entidade = new Entidades::Chao;
        if (!entidade->carregarDados(chao[i])) {
            delete entidade;
            return;
        }
        incluirEntidadeCarregada(entidade);
    }

    for (std::vector<Entidades::Personagens::Bruxa*>::iterator bruxa =
             bruxasCarregadas.begin();
         bruxa != bruxasCarregadas.end(); ++bruxa) {
        bool encontrouProjetil = false;
        for (std::vector<Entidades::Projetil*>::iterator projetil =
                 projeteisCarregados.begin();
             projetil != projeteisCarregados.end(); ++projetil) {
            if ((*projetil)->getId() == (*bruxa)->getIdProjetilSalvo()) {
                (*bruxa)->setProjetil(*projetil);
                encontrouProjetil = true;
                break;
            }
        }
        if (!encontrouProjetil) {
            std::cerr << "save inconsistente: projétil referenciado pela Bruxa "
                      << (*bruxa)->getIdProjetilSalvo() << " não encontrado"
                      << std::endl;
            return;
        }
    }

    for (std::vector<Entidades::Personagens::AranhaGigante*>::iterator aranha =
             aranhasCarregadas.begin();
         aranha != aranhasCarregadas.end(); ++aranha) {
        for (std::vector<Entidades::Obstaculos::Plataforma*>::iterator plataforma =
                 plataformasCarregadas.begin();
             plataforma != plataformasCarregadas.end(); ++plataforma)
            (*aranha)->reconectarPlataforma(*plataforma);
    }
    std::cout << "Save carregado" << std::endl;
}

void CMD::Fases::Fase::incluirEntidadeCarregada(
    Entidades::Entidade* entidade) {
    if (entidade == NULL)
        return;

    entidade->setDinamico(true);
    lista_ents.incluir(entidade);

    Entidades::Personagens::Inimigo* inimigo =
        dynamic_cast<Entidades::Personagens::Inimigo*>(entidade);
    Entidades::Obstaculos::Obstaculo* obstaculo =
        dynamic_cast<Entidades::Obstaculos::Obstaculo*>(entidade);
    Entidades::Projetil* projetil =
        dynamic_cast<Entidades::Projetil*>(entidade);
    Entidades::Chao* chao =
        dynamic_cast<Entidades::Chao*>(entidade);
    if (inimigo != NULL)
        GC.incluirInimigo(inimigo);
    else if (obstaculo != NULL)
        GC.incluirObstaculo(obstaculo);
    else if (projetil != NULL)
        GC.incluirProjetil(projetil);
    else if (chao != NULL)
        GC.incluirChao(chao);
}

// void CMD::Fases::Fase::atualizarAlvosBruxas() {
//     Listas::Lista<Entidades::Entidade>::Iterador it;
//     // Entidades::Personagens::Personagem* personagem;
//     // for(it = lista_ents.inicio(); it != lista_ents.fim();++it) {
//     //     personagem = dynamic_cast<Entidades::Personagens::Personagem*>(*it);
//     //     if (personagem != NULL && personagem->getNumVida() <= 0)
//     //         continue;
//     //     (*it)->executar();
//     // }

//     for (it = lista_ents.inicio(); it != lista_ents.fim(); ++it) {
//         if (*it != NULL)
//             (*it)->executar();
//     }
// }

void CMD::Fases::Fase::atualizarAlvosBruxas() {
    Listas::Lista<Entidades::Entidade>::Iterador it;
    for (it = lista_ents.inicio(); it != lista_ents.fim(); ++it) {
        Entidades::Personagens::Bruxa* bruxa =
            dynamic_cast<Entidades::Personagens::Bruxa*>(*it);
        if (bruxa != NULL)
            bruxa->setAlvos(pJog1, pJog2);
    }
}

void CMD::Fases::Fase::desenhar() {
    Listas::Lista<Entidades::Entidade>::Iterador it;
    for(it = lista_ents.inicio(); it != lista_ents.fim();++it) {
        Entidades::Projetil* projetil =
            dynamic_cast<Entidades::Projetil*>(*it);
        if (projetil != NULL && !projetil->estaAtivo())
            continue;
        Entidades::Personagens::Personagem* personagem =
            dynamic_cast<Entidades::Personagens::Personagem*>(*it);
        if (personagem != NULL && personagem->getNumVida() <= 0)
            continue;
        (*it)->desenhar();
    }
}

void CMD::Fases::Fase::desenharVidas() {
    if (pJog1 == NULL)
        return;

    sf::Text vidas;
    vidas.setFont(pGG->getFonte());
    vidas.setCharacterSize(36);
    vidas.setFillColor(sf::Color::White);
    vidas.setOutlineColor(sf::Color::Black);
    vidas.setOutlineThickness(2.f);
    vidas.setPosition(20.f, 20.f);

    std::string texto =
        "Jogador 1: Vidas: " + std::to_string(pJog1->getNumVida());
    if (pJog2 != NULL)
        texto += "   Jogador 2: Vidas: " + std::to_string(pJog2->getNumVida());

    vidas.setString(texto);
    pGG->desenharTexto(vidas);
}


void CMD::Fases::Fase::removerInimigosMortos() {
    bool removeuInimigo;
    do {
        removeuInimigo = false;
        Listas::Lista<Entidades::Entidade>::Iterador it;
        for (it = lista_ents.inicio(); it != lista_ents.fim(); ++it) {
            Entidades::Personagens::Inimigo* inimigo =
                dynamic_cast<Entidades::Personagens::Inimigo*>(*it);
            if (inimigo != NULL && inimigo->getNumVida() <= 0) {
                GC.removerInimigo(inimigo);
                lista_ents.remover(*it);
                destruirEntidade(inimigo);
                removeuInimigo = true;
                break;
            }
        }
    } while (removeuInimigo);
}

void CMD::Fases::Fase::destruirEntidade(Entidades::Entidade *pE) {
    if (pE == NULL) {
        std::cerr << "Nulidade em Fase::destruirEntidade" << std::endl;
        return;
    }
    delete pE; // Entidade
}

void CMD::Fases::Fase::criarAranhaGigante(sf::Vector2u pos) {
    Entidades::Personagens::AranhaGigante* pAranha;
    pAranha = new Entidades::Personagens::AranhaGigante;
    pAranha->setDinamico(true);

    lista_ents.incluir(static_cast<Entidades::Entidade*>(pAranha));
    GC.incluirInimigo(static_cast<Entidades::Personagens::Inimigo*>(pAranha));

    // tile_size/escala = tamanho_atual/1
    float escala = 2 * tilemap.getTileSize() / pAranha->getLargura();
    pAranha->getFig()->setScale(escala, escala);

    pAranha->setPosicao(tilemap.getCentroTile(pos));
}

void CMD::Fases::Fase::criarOlhoVoador(sf::Vector2u pos) {
    Entidades::Personagens::OlhoVoador* pOlho;
    pOlho = new Entidades::Personagens::OlhoVoador;
    pOlho->setDinamico(true);

    lista_ents.incluir(static_cast<Entidades::Entidade*>(pOlho));
    GC.incluirInimigo(static_cast<Entidades::Personagens::Inimigo*>(pOlho));

    // tile_size/escala = tamanho_atual/1
    float escala = 3 * tilemap.getTileSize() / pOlho->getLargura();
    pOlho->getFig()->setScale(escala, escala);

    /*
    const sf::Vector2u tamanhoJanela = pGG->getTamanhoJanela();
    pOlho->getFig()->setPosition(
        tamanhoJanela.x / 2.f,
        tamanhoJanela.y / 3.f
    );
    */

    pOlho->setPosicao(tilemap.getCentroTile(pos));
}

void CMD::Fases::Fase::criarBruxa(sf::Vector2u pos) {
    Entidades::Personagens::Bruxa* pBruxa;
    pBruxa = new Entidades::Personagens::Bruxa;
    pBruxa->setDinamico(true);

    lista_ents.incluir(static_cast<Entidades::Entidade*>(pBruxa));
    GC.incluirInimigo(static_cast<Entidades::Personagens::Inimigo*>(pBruxa));

    // tile_size/escala = tamanho_atual/1
    float escala = 3 * tilemap.getTileSize() / pBruxa->getLargura();
    pBruxa->getFig()->setScale(escala, escala);

    pBruxa->setPosicao(tilemap.getCentroTile(pos));
    criarProjetil(pos, pBruxa);
}

void CMD::Fases::Fase::criarProjetil(sf::Vector2u pos,
                                     Entidades::Personagens::Bruxa* pBruxa)
{
    Entidades::Projetil* pProjetil;
    pProjetil = new Entidades::Projetil;
    pProjetil->setDinamico(true);

    float escala = tilemap.getTileSize() / 16.f;
    pProjetil->getFig()->setScale(escala, escala);
    pProjetil->setPosicao(tilemap.getCentroTile(pos));

    lista_ents.incluir(static_cast<Entidades::Entidade*>(pProjetil));
    GC.incluirProjetil(pProjetil);

    pBruxa->setProjetil(pProjetil);
}

void CMD::Fases::Fase::criarPlataforma(sf::Vector2u pos) {
    Entidades::Obstaculos::Plataforma* pPlataforma;
    pPlataforma = new Entidades::Obstaculos::Plataforma;
    pPlataforma->setDinamico(true);

    lista_ents.incluir(static_cast<Entidades::Entidade*>(pPlataforma));
    GC.incluirObstaculo(static_cast<Entidades::Obstaculos::Obstaculo*>(pPlataforma));

    // tile_size/escala = tamanho_atual/1
    float escala = 2 * tilemap.getTileSize() / pPlataforma->getLargura();
    pPlataforma->getFig()->setScale(escala, escala);

    pPlataforma->setPosicao(tilemap.getCentroTile(pos));

    Listas::Lista<Entidades::Entidade>::Iterador it;
    Entidades::Personagens::AranhaGigante* aranha;
    for (it = lista_ents.inicio(); it != lista_ents.fim(); ++it) {
        aranha = dynamic_cast<Entidades::Personagens::AranhaGigante*>(*it);
        if (aranha != NULL) {
            aranha->setPosicao({
                pPlataforma->getX(),
                pPlataforma->getY()
                    - (pPlataforma->getAltura() + aranha->getAltura()) / 2.f
            });
        }
    }
}

void CMD::Fases::Fase::criarAbobora(sf::Vector2u pos) {
    Entidades::Obstaculos::Abobora* pAbobora;
    pAbobora = new Entidades::Obstaculos::Abobora;
    pAbobora->setDinamico(true);

    lista_ents.incluir(static_cast<Entidades::Entidade*>(pAbobora));
    GC.incluirObstaculo(static_cast<Entidades::Obstaculos::Obstaculo*>(pAbobora));

    // tile_size/escala = tamanho_atual/1
    float escala = 3 * tilemap.getTileSize() / pAbobora->getLargura();
    pAbobora->getFig()->setScale(escala, escala);

    pAbobora->setPosicao(tilemap.getCentroTile(pos));
}

void CMD::Fases::Fase::criarCogumelo(sf::Vector2u pos) {
    Entidades::Obstaculos::Cogumelo* pCogumelo;
    pCogumelo = new Entidades::Obstaculos::Cogumelo;
    pCogumelo->setDinamico(true);

    lista_ents.incluir(static_cast<Entidades::Entidade*>(pCogumelo));
    GC.incluirObstaculo(static_cast<Entidades::Obstaculos::Obstaculo*>(pCogumelo));

    // tile_size/escala = tamanho_atual/1
    float escala = 3 * tilemap.getTileSize() / pCogumelo->getLargura();
    pCogumelo->getFig()->setScale(escala, escala);

    pCogumelo->setPosicao(tilemap.getCentroTile(pos));
}

void CMD::Fases::Fase::criarCenario() {
    const float tam_tile = tilemap.getTileSize();
    const float escala = 1 * tam_tile / 16;
    sf::Vector2u pos;
    Tile tipo;
    Entidades::Chao* pChao;

    for (pos.x = 0; pos.x < tilemap.getLargura(); pos.x++) {
        for (pos.y = 0; pos.y < tilemap.getAltura(); pos.y++) {
            tipo = tilemap.getTile(pos);
            if (tipo == VAZIO)
                continue;
            else if (tipo == JOG1) {
                if (pJog1 != NULL)
                    pJog1->setPosicao(tilemap.getCentroTile(pos));
                else
                    std::cerr << "Jogador 1 nulo em Fase::criarCenario" << std::endl;
            }
            else if (tipo == JOG2) {
                if (pJog2 != NULL)
                    pJog2->setPosicao(tilemap.getCentroTile(pos));
            }
            else if (tipo >= RAM0 && tipo <= CPU11) {
                // Criar chão a partir da posição no tilemap
                pChao = new Entidades::Chao(tipo);
                pChao->getFig()->setScale(escala, escala);
                pChao->setPosicao(tilemap.getCentroTile(pos));
                pChao->setDinamico(true);
                // Incluir chão na lista de entidades
                lista_ents.incluir(static_cast<Entidades::Entidade*>(pChao));
                GC.incluirChao(pChao);
            }
            // Usado para teste
            /*
            else if (tipo == INVALIDO) {
                pChao = new Entidades::Chao(CPU2);
                sf::Texture* pT = new sf::Texture;
                pT->loadFromFile("assets/imagens/retro-lines.png", sf::IntRect(96, 64, 16, 16));
                pChao->getFig()->setTexture(*pT, true);
                pChao->getFig()->setScale(escala, escala);
                pChao->setPosicao(tilemap.getCentroTile(pos));
                lista_ents.incluir(static_cast<Entidades::Entidade*>(pChao));
                GC.incluirChao(pChao);
            }
            */
            else {
                std::cerr << "Tipo não implementado em Fase::criarCenario"
                          << ": " << tipo
                          << std::endl;
            }
        }
    }
}
