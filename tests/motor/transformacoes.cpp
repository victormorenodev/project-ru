#include "teste.hpp"

namespace ru::motor
{
void testarTransformacoes()
{
    const double angulo = std::acos(-1.) / 2;
    const Matriz m = compor({Escala{{2, 3, 4}}, Rotacao{Eixo::Y, angulo}, Translacao{{1, 2, 3}}});
    const Vec3 p{1, 2, 3};
    assert(perto(m.ponto(p), {13, 8, 1}));
    assert(perto(inversa(m).ponto(m.ponto(p)), p));
    assert(perto(m.vetor(p), {12, 6, -2}));

    const Vec3 eixo{1, 0, 1};
    const Matriz giro = compor({RotacaoArbitraria{p, eixo, angulo}});
    assert(perto(giro.ponto(p), p));
    assert(perto(giro.vetor(eixo), eixo));
    assert(perto(giro.vetor({0, 1, 0}), unitario({-1, 0, 1})));

    const Matriz espelho = compor({Reflexao{p, eixo}});
    assert(perto(espelho.ponto({0, 2, 4}), {0, 2, 4}));
    assert(perto(espelho.ponto(p + eixo), p - eixo));
    const Matriz cis = compor({Cisalhamento{.1, .2, .3, .4, .5, .6}});
    assert(perto(cis.ponto(p), {1.8, 3.5, 4.7}));
    const Vec3 n = transpostaLinear(inversa(cis)).vetor({0, 0, 1});
    assert(perto(escalar(n, cis.x), 0) && perto(escalar(n, cis.y), 0));
    invalido([] { inversa(compor({Escala{{1, 0, 1}}})); });
    invalido([] { inversa(compor({Cisalhamento{1, 0, 1}})); });

    Malha face{{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}, {}, {{0, 1, 2}}};
    Peca refletida{1, 0, face, {Reflexao{{}, {1, 0, 0}}}};
    PecaPreparada preparada(refletida);
    auto acerto = intersectar(preparada, {{-.2, .3, 1}, {0, 0, -1}}, infinito);
    assert(acerto && perto(acerto->normal, {0, 0, 1}));
    assert(!intersectar(preparada, {{-.2, .3, -1}, {0, 0, 1}}, infinito));
}
}
