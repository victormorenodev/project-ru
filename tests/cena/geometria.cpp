#include "geometria.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>

namespace teste {

using ru::Vec3;

Vec3 soma(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 diferenca(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 vezes(Vec3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
double escalar(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 vetorial(Vec3 a, Vec3 b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
double norma(Vec3 a) { return std::sqrt(escalar(a, a)); }

namespace {

Vec3 girarCanonico(ru::Eixo eixo, double t, Vec3 p)
{
    const double c = std::cos(t), s = std::sin(t);
    switch (eixo) {
    case ru::Eixo::X: return {p.x, p.y * c - p.z * s, p.y * s + p.z * c};
    case ru::Eixo::Y: return {p.x * c + p.z * s, p.y, -p.x * s + p.z * c};
    case ru::Eixo::Z: return {p.x * c - p.y * s, p.x * s + p.y * c, p.z};
    }
    return p;
}

// Rodrigues: equivale ao produto q·v·q* do quatérnio unitário de (eixo, ângulo).
Vec3 girarArbitrario(const ru::RotacaoArbitraria& r, Vec3 p)
{
    const Vec3 k = vezes(r.eixo, 1 / norma(r.eixo));
    const Vec3 v = diferenca(p, r.pivo);
    const double c = std::cos(r.radianos), s = std::sin(r.radianos);
    const Vec3 girado = soma(soma(vezes(v, c), vezes(vetorial(k, v), s)),
                             vezes(k, escalar(k, v) * (1 - c)));
    return soma(r.pivo, girado);
}

} // namespace

Vec3 aplicar(const ru::Transformacao& op, Vec3 p)
{
    return std::visit(
        [&p](const auto& t) -> Vec3 {
            using T = std::decay_t<decltype(t)>;
            if constexpr (std::is_same_v<T, ru::Translacao>) {
                return soma(p, t.delta);
            } else if constexpr (std::is_same_v<T, ru::Escala>) {
                return {p.x * t.fatores.x, p.y * t.fatores.y, p.z * t.fatores.z};
            } else if constexpr (std::is_same_v<T, ru::Rotacao>) {
                return girarCanonico(t.eixo, t.radianos, p);
            } else if constexpr (std::is_same_v<T, ru::RotacaoArbitraria>) {
                return girarArbitrario(t, p);
            } else if constexpr (std::is_same_v<T, ru::Cisalhamento>) {
                return {p.x + t.xy * p.y + t.xz * p.z, p.y + t.yx * p.x + t.yz * p.z,
                        p.z + t.zx * p.x + t.zy * p.y};
            } else {
                const Vec3 n = vezes(t.normal, 1 / norma(t.normal));
                return diferenca(p, vezes(n, 2 * escalar(diferenca(p, t.ponto), n)));
            }
        },
        op);
}

Vec3 aplicar(const std::vector<ru::Transformacao>& ops, Vec3 p)
{
    for (const auto& op : ops) p = aplicar(op, p);
    return p;
}

std::vector<Vec3> pontosLimitantes(const ru::Geometria& g)
{
    auto cantos = [](Vec3 a, Vec3 b) {
        std::vector<Vec3> c;
        for (double x : {a.x, b.x})
            for (double y : {a.y, b.y})
                for (double z : {a.z, b.z}) c.push_back({x, y, z});
        return c;
    };
    return std::visit(
        [&cantos](const auto& forma) -> std::vector<Vec3> {
            using T = std::decay_t<decltype(forma)>;
            if constexpr (std::is_same_v<T, ru::Malha>) {
                return forma.vertices;
            } else if constexpr (std::is_same_v<T, ru::Esfera>) {
                const double r = forma.raio;
                return cantos({-r, -r, -r}, {r, r, r});
            } else {
                const double r = forma.raio;
                return cantos({-r, 0, -r}, {r, forma.altura, r});
            }
        },
        g);
}

Limites limitesNoMundo(const ru::Peca& peca)
{
    constexpr double inf = std::numeric_limits<double>::infinity();
    Limites l{{inf, inf, inf}, {-inf, -inf, -inf}};
    for (const auto& local : pontosLimitantes(peca.geometria)) {
        const Vec3 p = aplicar(peca.operacoes, local);
        l.minimo = {std::min(l.minimo.x, p.x), std::min(l.minimo.y, p.y),
                    std::min(l.minimo.z, p.z)};
        l.maximo = {std::max(l.maximo.x, p.x), std::max(l.maximo.y, p.y),
                    std::max(l.maximo.z, p.z)};
    }
    return l;
}

Vec3 centro(const Limites& l) { return vezes(soma(l.minimo, l.maximo), 0.5); }

} // namespace teste
