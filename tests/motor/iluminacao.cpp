#include "teste.hpp"
#include <algorithm>

namespace ru::motor
{
namespace
{
void testarVisibilidade()
{
    Cena c;
    c.ambiente = {1, 1, 1};
    c.materiais = {{"Cor de teste", {1, .5, 0}, {}, {}, 1, std::nullopt}};
    c.pecas = {{7, 0, Esfera{}, {Translacao{{0, 0, -3}}}}};
    auto camera = frontal();
    const auto q = renderizar(c, camera, {5, 5});
    for (int j = 0; j < 5; ++j)
    {
        for (int i = 0; i < 5; ++i)
        {
            const bool cruz = std::abs(i - 2) + std::abs(j - 2) <= 1;
            assert(q.ids[5 * j + i] == (cruz ? 7u : fundo));
            assert(igual(q.pixels[5 * j + i], cruz ? RGB8{255, 128, 0} : c.corFundo));
        }
    }
    camera.xmin = camera.ymin = -.375;
    camera.xmax = camera.ymax = .375;
    const auto zoom = renderizar(c, camera, {5, 5});
    assert(std::count(zoom.ids.begin(), zoom.ids.end(), 7) > 5);
    // Esfera maior, mas sua superfície está a 3 m. A menor começa em 2 m.
    c.pecas.push_back({8, 0, Esfera{}, {Escala{{1, 1, 4}}, Translacao{{0, 0, -7}}}});
    assert(renderizar(c, camera, {1, 1}).ids[0] == 7);
    std::reverse(c.pecas.begin(), c.pecas.end());
    assert(renderizar(c, camera, {1, 1}).ids[0] == 7);
    c.pecas.push_back({9, 0, Esfera{.25}, {Translacao{{0, 0, -1}}}});
    assert(renderizar(c, camera, {1, 1}).ids[0] == 9);
}

void testarTextura()
{
    Textura t{2, 2, {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 255}}};
    assert(perto(amostrar(t, {1, 0}), {1, 0, 0}));
    assert(perto(amostrar(t, {-.2, .1}), {0, 1, 0}));
    assert(perto(amostrar(t, {.1, 1.5}), {0, 0, 1}));
    assert(perto(amostrar(t, {-.2, -.4}), {1, 1, 1}));

    Cena c;
    c.texturas = {t};
    c.ambiente = {1, 1, 1};
    c.materiais = {{"Tecido", {.2, .2, .2}, {.3, .3, .3}, {.1, .1, .1}, 8, 0}};
    c.luzes = {{Pontual{{0, 0, 0}}, {1, 1, 1}}};
    Malha m{{{-1, -1, -2}, {1, -1, -2}, {0, 1, -2}}, {{0, 0}, {1, 0}, {0, 1}}, {{0, 1, 2}}, true};
    c.pecas = {{3, 0, m, {}}};
    // UV (0.25,0.5) azul. O brilho branco continua presente nos três canais.
    assert(igual(renderizar(c, frontal(), {1, 1}).pixels[0], {26, 26, 153}));
    c.texturas[0].pixels.clear();
    invalido([&] { renderizar(c, frontal(), {1, 1}); });
}
} // namespace

void testarLuzes()
{
    testarVisibilidade();
    testarTextura();
    Cena c;
    c.ambiente = {1, 1, 1};
    c.materiais = {{"Phong", {.2, 0, 0}, {0, .4, 0}, {0, 0, .6}, 4, std::nullopt}};
    c.pecas = {{7, 0, Esfera{}, {Translacao{{0, 0, -3}}}}};
    c.luzes = {{Pontual{{0, 0, 0}}, {1, 1, 1}}};
    OpcoesRender o{1, 1};
    const RGB8 ambiente{51, 0, 0}, completa{51, 102, 153};
    auto conferir = [&](RGB8 esperado) {
        const auto q = renderizar(c, frontal(), o);
        assert(q.ids[0] == 7 && igual(q.pixels[0], esperado));
    };
    conferir(completa);
    o.ambiente = false;
    conferir({0, 102, 153});
    o.pontual = false;
    conferir({});
    o = {1, 1};
    c.luzes[0].fonte = Pontual{{0, 0, -5}};
    conferir(ambiente);
    c.luzes[0].fonte = Spot{{0, 0, 0}, {0, 0, -3}, .4};
    conferir(completa);
    o.spot = false;
    conferir(ambiente);
    o.spot = true;
    c.luzes[0].fonte = Spot{{0, 0, 0}, {1, 0, -1}, .4};
    conferir(ambiente);
    c.luzes[0].fonte = Direcional{{0, 0, -4}};
    conferir(completa);
    o.direcional = false;
    conferir(ambiente);
    o.direcional = true;
    c.luzes.push_back(c.luzes[0]);
    conferir({51, 204, 255});
    c.luzes.pop_back();

    // O anteparo não cruza o raio do olho. A luz fica em (2,0,0).
    for (const Luz& luz :
         {Luz{Pontual{{2, 0, 0}}, {1, 1, 1}}, Luz{Spot{{2, 0, 0}, {-1, 0, -1}, .4}, {1, 1, 1}}})
    {
        c.luzes[0] = luz;
        c.pecas.resize(1);
        const auto livre = renderizar(c, frontal(), o).pixels[0];
        assert(livre.g > 0);
        c.pecas.push_back({8, 0, Esfera{.2}, {Translacao{{1, 0, -1}}}});
        conferir(ambiente);
        c.pecas.back().operacoes = {Translacao{{3, 0, 1}}};
        conferir(livre);
        c.luzes[0].fonte = Direcional{{-1, 0, -1}};
        conferir(ambiente);
    }
}
}
