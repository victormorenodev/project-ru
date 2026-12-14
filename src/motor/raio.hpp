#pragma once

#include "matematica.hpp"
#include <limits>

namespace ru::motor
{

constexpr double infinito = std::numeric_limits<double>::infinity();

struct Raio
{
    Vec3 origem, direcao;
    Vec3 em(double t) const { return origem + direcao * t; }
};

struct CameraPreparada
{
    Camera camera;
    Vec3 u, v, w, paralela;
    double dx, dy;
    CameraPreparada(const Camera& camera, const OpcoesRender& opcoes);
    Raio raio(int coluna, int linha) const;
};

struct Caixa
{
    Vec3 minimo, maximo;
    bool atingida(const Raio& raio, double limite) const;
};

struct Triangulo
{
    Vec3 origem, lado1, lado2, normal;
    std::size_t face;
};

struct PecaPreparada
{
    const Peca& peca;
    Matriz paraLocal, paraNormal;
    Caixa caixa;
    std::vector<Triangulo> triangulos;
    explicit PecaPreparada(const Peca& p);
};

struct Acerto
{
    double t;
    Vec3 normal;
    Vec2 uv{};
    std::size_t face{};
};

std::optional<Acerto> intersectar(const PecaPreparada& p, const Raio& raio, double limite);

struct Mundo
{
    const Cena& cena;
    std::vector<PecaPreparada> pecas;
    bool usarCaixas;
    bool obstruido(const Raio& raio, double limite) const;
};

Vec3 amostrar(const Textura& textura, Vec2 uv);
RGB8 iluminar(const Mundo& mundo, const OpcoesRender& opcoes, const Material& material,
              const Raio& raio, const Acerto& acerto);

// Entrada privada para comparar a implementação direta com a acelerada.
Quadro renderizarCom(const Cena&, const Camera&, const OpcoesRender&, bool caixas, unsigned threads);

} // namespace ru::motor
