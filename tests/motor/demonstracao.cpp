#include "teste.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace ru::motor
{
namespace
{
Malha caixa()
{
    Malha m;
    auto face = [&](Vec3 p, Vec3 u, Vec3 v) {
        const auto i = m.vertices.size();
        m.vertices.insert(m.vertices.end(), {p, p + u, p + u + v, p + v});
        m.uvs.insert(m.uvs.end(), {{0, 0}, {1, 0}, {1, 1}, {0, 1}});
        m.faces.push_back({i, i + 1, i + 2});
        m.faces.push_back({i, i + 2, i + 3});
    };
    const Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    const Vec3 a{-.5, -.5, -.5}, b{.5, .5, .5};
    face(a, z, y);
    face(a, x, z);
    face(a, y, x);
    face(b, -y, -z);
    face(b, -z, -x);
    face(b, -x, -y);
    return m;
}

// Cena independente da modelagem do RU. As peças da mesa compartilham o ID 1.
Cena demonstracao()
{
    Cena c;
    c.corFundo = {42, 58, 74};
    c.ambiente = {.36, .38, .44};
    c.objetos = {{1, "Mesa"}, {2, "Piso"}, {3, "Bola"}, {4, "Árvore"}, {5, "Tecido"}};
    c.materiais = {{"Mel", {.7, .37, .15}, {.8, .4, .15}, {.14, .12, .1}, 24, {}},
                   {"Ladrilhos", {.7, .7, .7}, {.8, .8, .8}, {}, 1, 0},
                   {"Vermelho", {.55, .025, .035}, {.94, .035, .04}, {.9, .8, .7}, 48, {}},
                   {"Folhas", {.04, .33, .22}, {.04, .48, .23}, {.07, .14, .09}, 16, {}},
                   {"Dourado", {.66, .38, .06}, {.95, .54, .08}, {1, .9, .7}, 24, {}},
                   {"Tecido", {.14, .23, .37}, {.2, .32, .56}, {}, 1, {}}};
    const RGB8 claro{233, 219, 193}, escuro{165, 175, 174};
    c.texturas = {{2, 2, {claro, escuro, escuro, claro}}};
    c.luzes = {{Pontual{{-2, 4, 2}}, {.8, .71, .58}},
               {Direcional{{-1, -1, -.5}}, {.32, .39, .5}},
               {Spot{{3, 3, 2}, {-2, -2, -2}, .47}, {.54, .43, .25}}};
    Malha piso{{{-6, 0, -6}, {-6, 0, 6}, {6, 0, 6}, {6, 0, -6}},
               {{0, 0}, {0, 8}, {8, 8}, {8, 0}},
               {{0, 1, 2}, {0, 2, 3}}};
    c.pecas.push_back({2, 1, piso, {}});
    Malha tecido{
        {{-10, 0, -2}, {10, 0, -2}, {10, 6, -2}, {-10, 6, -2}}, {}, {{0, 1, 2}, {0, 2, 3}}, true};
    c.pecas.push_back({5, 5, tecido, {}});
    c.pecas.push_back({1, 0, caixa(), {Escala{{1.7, .11, 1.1}}, Translacao{{-.7, .85, .1}}}});
    for (double x : {-1.42, .02})
        for (double z : {-.32, .52})
            c.pecas.push_back({1, 0, Cilindro{.065, .8}, {Translacao{{x, 0, z}}}});
    c.pecas.push_back({3, 2, Esfera{.38}, {Translacao{{-.67, 1.285, .1}}}});
    c.pecas.push_back({3, 4, Cilindro{.075, .08}, {Translacao{{-.67, 1.65, .1}}}});
    c.pecas.push_back({4, 0, Cilindro{.145, .65}, {Translacao{{1, 0, -.35}}}});
    for (int i = 0; i < 3; ++i)
        c.pecas.push_back({4, 3, Cone{.72 - .13 * i, .86}, {Translacao{{1, .4 + .46 * i, -.35}}}});
    c.pecas.push_back({4, 4, Esfera{.105}, {Translacao{{1, 2.2, -.35}}}});
    return c;
}

void salvar(const Quadro& q, const std::string& nome)
{
    std::filesystem::create_directories("saidas");
    std::ofstream f("saidas/" + nome + ".ppm", std::ios::binary);
    f.exceptions(std::ios::failbit | std::ios::badbit);
    f << "P6\n" << q.largura << ' ' << q.altura << "\n255\n";
    for (const auto cor : q.pixels)
        f.put(cor.r).put(cor.g).put(cor.b);
    f.close();
}

void comparar(const Quadro& a, const Quadro& b)
{
    assert(a.ids == b.ids);
    assert(std::equal(a.pixels.begin(), a.pixels.end(), b.pixels.begin(), b.pixels.end(), igual));
}
} // namespace

void testarDesempenho()
{
    const auto cena = demonstracao();
    Camera camera{{3, 2.4, 5}, {0, 1, 0}, {3, 3.4, 5}, 1, -.48, .48, -.36, .36};
    const bool gerar = std::getenv("RU_DEMO_MOTOR") != nullptr;
    const OpcoesRender opcoes = gerar ? OpcoesRender{} : OpcoesRender{101, 77};
    auto medir = [&](const char* nome, auto executar) {
        const auto inicio = std::chrono::steady_clock::now();
        auto q = executar();
        const auto duracao = std::chrono::steady_clock::now() - inicio;
        if (gerar)
            std::cout << nome << " em " << std::chrono::duration<double, std::milli>(duracao).count()
                      << " ms\n";
        return q;
    };
    const auto direto =
        medir("Sequencial", [&] { return renderizarCom(cena, camera, opcoes, false, 1); });
    const auto caixas =
        medir("Com caixas", [&] { return renderizarCom(cena, camera, opcoes, true, 1); });
    const auto paralelo =
        medir("Com caixas e threads", [&] { return renderizar(cena, camera, opcoes); });
    comparar(direto, caixas);
    comparar(direto, paralelo);
    for (const auto& objeto : cena.objetos)
        assert(std::find(direto.ids.begin(), direto.ids.end(), objeto.id) != direto.ids.end());
    if (gerar) salvar(paralelo, "perspectiva");

    camera.xmin = -2.5;
    camera.xmax = 2.5;
    camera.ymin = -1.875;
    camera.ymax = 1.875;
    camera.projecao = Projecao::Ortografica;
    const auto orto = renderizar(cena, camera, opcoes);
    camera.projecao = Projecao::Obliqua;
    camera.direcaoObliqua = {.25, -.25, -1};
    // Compensar na origem o deslocamento até o alvo para mantê-lo no quadro.
    const CameraPreparada vista(camera, opcoes);
    const double distancia = norma(camera.eye - camera.at);
    const Vec3 ajuste = (vista.v - vista.u) * (.25 * distancia);
    camera.eye = camera.eye + ajuste;
    camera.at = camera.at + ajuste;
    camera.upPoint = camera.upPoint + ajuste;
    const auto obliqua = renderizar(cena, camera, opcoes);
    assert(orto.ids != obliqua.ids && orto.ids != paralelo.ids);
    if (gerar)
    {
        salvar(orto, "ortografica");
        salvar(obliqua, "obliqua");
    }
}
}
