#include "matematica.hpp"

namespace ru::motor
{

Matriz transpostaLinear(const Matriz& m)
{
    return {{m.x.x, m.y.x, m.z.x}, {m.x.y, m.y.y, m.z.y}, {m.x.z, m.y.z, m.z.z}};
}

Matriz inversa(const Matriz& m)
{
    // As linhas da inversa formam a base recíproca das colunas.
    const Vec3 yz = vetorial(m.y, m.z);
    const double det = escalar(m.x, yz);
    if (!std::isfinite(det) || std::abs(det) <= 1e-14 * norma(m.x) * norma(m.y) * norma(m.z))
        throw std::invalid_argument("Transformação singular.");
    Matriz inv = transpostaLinear(
        {yz * (1 / det), vetorial(m.z, m.x) * (1 / det), vetorial(m.x, m.y) * (1 / det)});
    inv.deslocamento = -inv.vetor(m.deslocamento);
    if (!finito(inv.deslocamento)) throw std::invalid_argument("Transformação não finita.");
    return inv;
}

namespace
{
Matriz matriz(Translacao t)
{
    Matriz m;
    m.deslocamento = t.delta;
    return m;
}

Matriz matriz(Escala e)
{
    return {{e.fatores.x, 0, 0}, {0, e.fatores.y, 0}, {0, 0, e.fatores.z}};
}

Matriz matriz(Cisalhamento c)
{
    return {{1, c.yx, c.zx}, {c.xy, 1, c.zy}, {c.xz, c.yz, 1}};
}

Matriz matriz(Reflexao r)
{
    const Vec3 n = unitario(r.normal);
    auto refletir = [n](Vec3 v) { return v - n * (2 * escalar(v, n)); };
    return {refletir({1, 0, 0}), refletir({0, 1, 0}), refletir({0, 0, 1}),
            n * (2 * escalar(r.ponto, n))};
}

Matriz matriz(RotacaoArbitraria r)
{
    const double real = std::cos(r.radianos / 2);
    const Vec3 imag = unitario(r.eixo) * std::sin(r.radianos / 2);
    auto girar = [=](Vec3 v) {
        // Parte vetorial de q (0,v) conj(q) para um quatérnio unitário.
        const Vec3 t = vetorial(imag, v) * 2;
        return v + t * real + vetorial(imag, t);
    };
    return {girar({1, 0, 0}), girar({0, 1, 0}), girar({0, 0, 1}), r.pivo - girar(r.pivo)};
}

Matriz matriz(Rotacao r)
{
    const Vec3 eixo = r.eixo == Eixo::X   ? Vec3{1, 0, 0}
                      : r.eixo == Eixo::Y ? Vec3{0, 1, 0}
                                          : Vec3{0, 0, 1};
    return matriz(RotacaoArbitraria{{}, eixo, r.radianos});
}
} // namespace

Matriz compor(const std::vector<Transformacao>& operacoes)
{
    Matriz m;
    for (const auto& op : operacoes)
    {
        const Matriz a = std::visit([](auto t) { return matriz(t); }, op);
        // Pré-multiplicar faz [S,R,T] resultar em T R S.
        m = {a.vetor(m.x), a.vetor(m.y), a.vetor(m.z), a.ponto(m.deslocamento)};
    }
    return m;
}
} // namespace ru::motor
