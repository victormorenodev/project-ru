#include "teste.hpp"

namespace ru::motor
{
void testarGeometria()
{
    auto atingir = [](Geometria g, Vec3 o, Vec3 d) {
        Peca p{1, 0, g, {}};
        return intersectar(PecaPreparada(p), {o, unitario(d)}, infinito);
    };
    const Vec3 frente{0, 0, -1}, cima{0, 1, 0};
    assert(perto(atingir(Esfera{}, {0, 0, 3}, frente).value().t, 2));
    assert(perto(atingir(Esfera{}, {1, 0, 3}, frente).value().t, 3));
    assert(perto(atingir(Esfera{}, {}, frente).value().t, 1));
    assert(!atingir(Esfera{}, {0, 0, -3}, frente));

    assert(perto(atingir(Cilindro{}, {0, .5, 3}, frente).value().t, 2));
    assert(perto(atingir(Cilindro{}, {0, .5, 0}, frente).value().t, 1));
    assert(perto(atingir(Cilindro{}, {0, 2, 0}, -cima).value().normal, cima));
    assert(perto(atingir(Cilindro{}, {0, -2, 0}, cima).value().normal, -cima));
    assert(!atingir(Cilindro{}, {2, -1, 0}, cima));
    assert(!atingir(Cilindro{}, {0, 2, 3}, frente));

    assert(perto(atingir(Cone{}, {0, .5, 3}, frente).value().t, 2.5));
    assert(perto(atingir(Cone{}, {0, .5, 0}, frente).value().t, .5));
    assert(perto(atingir(Cone{}, {0, -1, 0}, cima).value().normal, -cima));
    assert(perto(atingir(Cone{}, {0, 2, 0}, -cima).value().normal, cima));
    assert(perto(atingir(Cone{}, {0, 0, 0}, {1, 1, 0}).value().t, std::sqrt(.5)));
    assert(!atingir(Cone{}, {0, 2, 3}, frente));

    invalido([&] { atingir(Cone{1, 0}, {}, frente); });
    invalido([&] { atingir(Esfera{-1}, {}, frente); });

    Malha m{{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}, {{0, 0}, {1, 0}, {0, 1}}, {{0, 0, 0}, {0, 1, 2}}};
    auto a = atingir(m, {.2, .3, 1}, frente);
    assert(a && a->face == 1 && perto(a->uv.x, .2) && perto(a->uv.y, .3));
    assert(atingir(m, {0, 0, 1}, frente) && atingir(m, {.5, .5, 1}, frente));
    assert(!atingir(m, {.8, .8, 1}, frente));
    assert(!atingir(m, {.2, .3, -1}, -frente));
    m.duplaFace = true;
    assert(perto(atingir(m, {.2, .3, -1}, -frente).value().normal, frente));
}
}
