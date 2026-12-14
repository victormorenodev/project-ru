#include "teste.hpp"

namespace ru::motor
{
void testarCamera()
{
    assert(perto(norma({3, 4, 0}), 5));
    assert(perto(escalar({1, 0, 0}, {0, 1, 0}), 0));
    assert(perto(vetorial({1, 0, 0}, {0, 1, 0}), {0, 0, 1}));
    invalido([] { unitario({}); });
    Camera c = frontal();
    const OpcoesRender o{5, 5};
    const CameraPreparada base(c, o);
    assert(perto(base.raio(2, 2).em(2), {0, 0, -2}));
    assert(perto(base.raio(0, 0).direcao, unitario({-.6, .6, -1})));
    assert(perto(base.raio(4, 4).direcao, unitario({.6, -.6, -1})));
    c.xmin = 0;
    assert(perto(CameraPreparada(c, o).raio(2, 2).direcao, unitario({.375, 0, -1})));
    c.projecao = Projecao::Ortografica;
    CameraPreparada orto(c, o);
    assert(perto(orto.raio(0, 0).origem, {.075, .6, 0}));
    assert(perto(orto.raio(4, 4).direcao, orto.raio(0, 0).direcao));
    c.projecao = Projecao::Obliqua;
    assert(perto(CameraPreparada(c, o).raio(0, 0).direcao, unitario({.5, -.5, -1})));
    c.direcaoObliqua.z = 0;
    invalido([&] { CameraPreparada{c, o}; });
    // Rotacionar a câmera em torno da visada e transladar os três pontos.
    c = {{3, 4, 5}, {3, 4, 4}, {4, 4, 5}};
    assert(perto(CameraPreparada(c, o).v, {1, 0, 0}));
    c.d = 2;
    assert(perto(CameraPreparada(c, o).raio(2, 0).direcao, unitario({.48, 0, -2})));
    c = {{8.35, 13, 4.75}, {8.35, .2, 4.75}, {8.35, 13, 3.75}, 1, -8, 8, -6, 6, Projecao::Ortografica};
    const CameraPreparada planta(c, o);
    assert(perto(planta.raio(2, 2).direcao, {0, -1, 0}));
    assert(perto(planta.u, {1, 0, 0}) && perto(planta.v, {0, 0, -1}));
    // Uma família de arestas tem fuga finita se o eixo tem componente em w.
    const Camera vistas[] = {
        {{5.9, 1.8, 8}, {5.9, 1.8, 2}, {5.9, 2.8, 8}},
        {{11.4, 1.8, 7.8}, {6, 1.8, 3.2}, {11.4, 2.8, 7.8}},
        {{11.4, 2.9, 7.8}, {6, .8, 3.2}, {11.4, 3.9, 7.8}}
    };
    for (int i = 0; i < 3; ++i)
    {
        const CameraPreparada vista(vistas[i], o);
        const Vec3 w = vista.w;
        assert(!perto(w.x, 0) + !perto(w.y, 0) + !perto(w.z, 0) == i + 1);
        assert(perto(vista.raio(2, 2).direcao, unitario(vistas[i].at - vistas[i].eye)));
    }
    invalido([&] { CameraPreparada{c, {0, 1}}; });
    for (int caso = 0; caso < 5; ++caso)
    {
        c = frontal();
        if (caso == 0) c.eye = c.at;
        if (caso == 1) c.upPoint = c.at;
        if (caso == 2) c.d = 0;
        if (caso == 3) c.xmin = c.xmax;
        if (caso == 4) c.eye.x = infinito;
        invalido([&] { CameraPreparada{c, o}; });
    }
}
}
