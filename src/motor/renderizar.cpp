#include "raio.hpp"
#include <algorithm>
#include <future>
#include <thread>

namespace ru::motor
{

bool Mundo::obstruido(const Raio& raio, double limite) const
{
    for (const auto& p : pecas)
    {
        if (usarCaixas && !p.caixa.atingida(raio, limite)) continue;
        if (intersectar(p, raio, limite)) return true;
    }
    return false;
}

static void pintarPixel(const Mundo& mundo, const OpcoesRender& opcoes, const Raio& raio,
                        Quadro& quadro, std::size_t indice)
{
    const Peca* visivel = nullptr;
    Acerto melhor{infinito, {}};
    for (const auto& p : mundo.pecas)
    {
        if (mundo.usarCaixas && !p.caixa.atingida(raio, melhor.t)) continue;
        if (auto acerto = intersectar(p, raio, melhor.t))
        {
            melhor = *acerto;
            visivel = &p.peca;
        }
    }
    if (!visivel) return; // O quadro começa preenchido com o fundo.
    const auto& material = mundo.cena.materiais[visivel->material];
    quadro.pixels[indice] = iluminar(mundo, opcoes, material, raio, melhor);
    quadro.ids[indice] = visivel->objeto;
}

Quadro renderizarCom(const Cena& cena, const Camera& camera, const OpcoesRender& opcoes, bool caixas,
                     unsigned threads)
{
    const CameraPreparada vista(camera, opcoes);
    const auto largura = static_cast<std::size_t>(opcoes.largura);
    const auto altura = static_cast<std::size_t>(opcoes.altura);
    if (largura > std::numeric_limits<std::size_t>::max() / altura)
        throw std::length_error("Resolução fora dos limites.");

    Mundo mundo{cena, {}, caixas};
    mundo.pecas.reserve(cena.pecas.size());
    for (const auto& p : cena.pecas)
    {
        const auto& material = cena.materiais.at(p.material);
        if (material.textura)
        {
            const auto& t = cena.texturas.at(*material.textura);
            if (t.largura <= 0 || t.altura <= 0 ||
                t.pixels.size() != static_cast<std::size_t>(t.largura) * t.altura)
                throw std::invalid_argument("Dimensões da textura inválidas.");
        }
        mundo.pecas.emplace_back(p);
    }

    const auto tamanho = largura * altura;
    Quadro quadro{opcoes.largura, opcoes.altura, std::vector<RGB8>(tamanho, cena.corFundo),
                  std::vector<IdObjeto>(tamanho, fundo)};
    if (mundo.pecas.empty()) return quadro;

    // Cada tarefa escreve exclusivamente no intervalo [inicio,fim) de linhas.
    auto pintar = [&](std::size_t inicio, std::size_t fim) {
        for (std::size_t j = inicio; j < fim; ++j)
            for (int i = 0; i < opcoes.largura; ++i)
                pintarPixel(mundo, opcoes, vista.raio(i, j), quadro, j * largura + i);
    };
    const auto blocos = std::clamp<std::size_t>(threads, 1, altura);
    std::vector<std::future<void>> tarefas;
    for (std::size_t b = 1; b < blocos; ++b)
        tarefas.push_back(
            std::async(std::launch::async, pintar, b * altura / blocos, (b + 1) * altura / blocos));
    pintar(0, altura / blocos);
    for (auto& tarefa : tarefas)
        tarefa.get();
    return quadro;
}
} // namespace ru::motor

namespace ru
{
Quadro renderizar(const Cena& cena, const Camera& camera, const OpcoesRender& opcoes)
{
    const auto threads = opcoes.altura < 64 ? 1u : std::thread::hardware_concurrency();
    return motor::renderizarCom(cena, camera, opcoes, true, threads);
}
} // namespace ru
