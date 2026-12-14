#include "raio.hpp"
#include <algorithm>

namespace ru::motor
{
namespace
{
void incluir(Caixa& caixa, Vec3 v)
{
    auto& a = caixa.minimo;
    auto& b = caixa.maximo;
    a = {std::min(a.x, v.x), std::min(a.y, v.y), std::min(a.z, v.z)};
    b = {std::max(b.x, v.x), std::max(b.y, v.y), std::max(b.z, v.z)};
}

void validarMedida(double valor)
{
    if (!(valor > 0) || !std::isfinite(valor))
        throw std::invalid_argument("Raio e altura precisam ser positivos e finitos.");
}

Caixa limites(Esfera e)
{
    validarMedida(e.raio);
    const Vec3 r{e.raio, e.raio, e.raio};
    return {-r, r};
}
Caixa limites(Cilindro c)
{
    validarMedida(c.raio);
    validarMedida(c.altura);
    return {{-c.raio, 0, -c.raio}, {c.raio, c.altura, c.raio}};
}
Caixa limites(Cone c)
{
    return limites(Cilindro{c.raio, c.altura});
}
Caixa limites(const Malha& m)
{
    if (m.vertices.empty()) return {};
    Caixa caixa{m.vertices.front(), m.vertices.front()};
    for (Vec3 v : m.vertices)
    {
        if (!finito(v)) throw std::invalid_argument("Vértice não finito.");
        incluir(caixa, v);
    }
    return caixa;
}
} // namespace

PecaPreparada::PecaPreparada(const Peca& p) : peca(p)
{
    const Matriz mundo = compor(p.operacoes);
    paraLocal = inversa(mundo);
    paraNormal = transpostaLinear(paraLocal);
    const Caixa local = std::visit([](const auto& g) { return limites(g); }, p.geometria);
    const Vec3 a = local.minimo, b = local.maximo;
    caixa = {mundo.ponto(a), mundo.ponto(a)};
    for (double x : {a.x, b.x})
        for (double y : {a.y, b.y})
            for (double z : {a.z, b.z})
                incluir(caixa, mundo.ponto({x, y, z}));
    // Margem conservadora para tangências e triângulos coplanares.
    const Vec3 margem{1e-9, 1e-9, 1e-9};
    caixa.minimo = caixa.minimo - margem;
    caixa.maximo = caixa.maximo + margem;

    if (const auto* m = std::get_if<Malha>(&p.geometria))
    {
        if (!m->uvs.empty() && m->uvs.size() != m->vertices.size())
            throw std::invalid_argument("UVs incompletas.");
        for (auto uv : m->uvs)
            if (!std::isfinite(uv.x) || !std::isfinite(uv.y))
                throw std::invalid_argument("UV não finita.");
        for (std::size_t i = 0; i < m->faces.size(); ++i)
        {
            const auto f = m->faces[i];
            const Vec3 v = m->vertices.at(f[0]);
            const Vec3 e1 = m->vertices.at(f[1]) - v, e2 = m->vertices.at(f[2]) - v;
            const Vec3 n = vetorial(e1, e2);
            if (norma(n) > 0) triangulos.push_back({v, e1, e2, unitario(n), i});
        }
    }
}

bool Caixa::atingida(const Raio& r, double limite) const
{
    // Interseção dos intervalos de t permitidos pelos três pares de planos.
    double entrada = 0;
    auto intervalo = [&](double o, double d, double minimo, double maximo) {
        if (d == 0) return o >= minimo && o <= maximo;
        double a = (minimo - o) / d, b = (maximo - o) / d;
        if (a > b) std::swap(a, b);
        entrada = std::max(entrada, a);
        limite = std::min(limite, b);
        return entrada <= limite;
    };
    return intervalo(r.origem.x, r.direcao.x, minimo.x, maximo.x) &&
           intervalo(r.origem.y, r.direcao.y, minimo.y, maximo.y) &&
           intervalo(r.origem.z, r.direcao.z, minimo.z, maximo.z);
}
} // namespace ru::motor
