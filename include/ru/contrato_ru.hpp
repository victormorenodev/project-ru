#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace ru {

struct Vec2 { double x{}, y{}; };
struct Vec3 { double x{}, y{}, z{}; };
struct RGB8 { std::uint8_t r{}, g{}, b{}; };
using IdObjeto = std::uint32_t;
constexpr IdObjeto fundo = 0;

// Primitivas locais: esfera centrada em (0,0,0); cilindro e cone têm base
// na origem e eixo +Y. O raio se refere à base. Ambos incluem as tampas.
struct Esfera { double raio{1}; };
struct Cilindro { double raio{1}, altura{1}; };
struct Cone { double raio{1}, altura{1}; };
struct Malha {
    std::vector<Vec3> vertices;
    std::vector<Vec2> uvs;  // vazio ou uma entrada por vértice
    std::vector<std::array<std::size_t, 3>> faces;  // anti-horárias vistas de fora
    bool duplaFace{false};
};
using Geometria = std::variant<Esfera, Cilindro, Cone, Malha>;

struct Translacao { Vec3 delta; };
struct Escala { Vec3 fatores{1, 1, 1}; };
enum class Eixo { X, Y, Z };
struct Rotacao { Eixo eixo; double radianos; };
struct RotacaoArbitraria { Vec3 pivo, eixo; double radianos; };
struct Cisalhamento { double xy{}, xz{}, yx{}, yz{}, zx{}, zy{}; };
struct Reflexao { Vec3 ponto, normal; };
using Transformacao = std::variant<Translacao, Escala, Rotacao, RotacaoArbitraria,
                                   Cisalhamento, Reflexao>;

struct Textura {
    int largura{}, altura{};
    std::vector<RGB8> pixels;  // topo primeiro, em linhas contíguas
};
struct Material {
    std::string nome;
    Vec3 ka{}, kd{}, ke{};  // coeficientes RGB de Phong
    double brilho{1};
    std::optional<std::size_t> textura;  // índice na cena
};
struct Objeto { IdObjeto id; std::string nome; };
struct Peca {
    IdObjeto objeto;
    std::size_t material;
    Geometria geometria;
    std::vector<Transformacao> operacoes;  // primeira aplicada primeiro
};

struct Pontual { Vec3 posicao; };
struct Direcional { Vec3 direcao; };  // sentido de propagação da luz
struct Spot { Vec3 posicao, direcao; double semiangulo; };  // radianos
struct Luz {
    std::variant<Pontual, Direcional, Spot> fonte;
    Vec3 intensidade;
};
struct Cena {
    RGB8 corFundo{30, 35, 43};
    Vec3 ambiente;
    std::vector<Luz> luzes;
    std::vector<Textura> texturas;
    std::vector<Material> materiais;
    std::vector<Objeto> objetos;
    std::vector<Peca> pecas;
};

enum class Projecao { Perspectiva, Ortografica, Obliqua };
struct Camera {
    Vec3 eye{10.6, 2.0, 7.4}, at{5.0, 1.3, 3.2}, upPoint{10.6, 3.0, 7.4};
    double d{1}, xmin{-0.8}, xmax{0.8}, ymin{-0.6}, ymax{0.6};
    Projecao projecao{Projecao::Perspectiva};
    Vec3 direcaoObliqua{0.5, -0.5, -1};  // em coordenadas de câmera
};
struct OpcoesRender {
    int largura{800}, altura{600};
    bool ambiente{true}, pontual{true}, direcional{true}, spot{true};
};
struct Quadro {
    int largura{}, altura{};
    std::vector<RGB8> pixels;
    std::vector<IdObjeto> ids;  // mesmo índice da cor: linha * largura + coluna
};

Cena criarRestaurante();
Quadro renderizar(const Cena& cena, const Camera& camera, const OpcoesRender& opcoes);

} // namespace ru
