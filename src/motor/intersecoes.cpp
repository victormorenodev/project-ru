#include "raio.hpp"
#include <algorithm>

namespace ru::motor
{
namespace
{
// Raízes de a*t² + 2*b*t + c = 0. A forma com q evita subtrair
// números quase iguais quando uma raiz é muito menor que a outra.
std::array<double, 2> raizes(double a, double b, double c)
{
    if (a == 0) return {b == 0 ? infinito : -c / (2 * b), infinito};
    const double delta = b * b - a * c;
    if (delta < 0) return {infinito, infinito};
    const double q = -b - std::copysign(std::sqrt(delta), b);
    if (q == 0) return {0, 0};
    return {q / a, c / q};
}

struct Busca
{
    Raio raio;
    Acerto melhor;

    bool valido(double t) const { return t > 1e-8 && t < melhor.t; }

    void testar(Esfera e)
    {
        const auto [o, d] = raio;
        for (double t : raizes(escalar(d, d), escalar(o, d), escalar(o, o) - e.raio * e.raio))
            if (valido(t)) melhor = {t, raio.em(t)};
    }

    void tampa(double y, double r, Vec3 normal)
    {
        if (raio.direcao.y == 0) return;
        const double t = (y - raio.origem.y) / raio.direcao.y;
        if (!valido(t)) return;
        const Vec3 p = raio.em(t);
        if (p.x * p.x + p.z * p.z <= r * r) melhor = {t, normal};
    }

    void testar(Cilindro c)
    {
        tampa(0, c.raio, {0, -1, 0});
        tampa(c.altura, c.raio, {0, 1, 0});
        const auto [o, d] = raio;
        const double a = d.x * d.x + d.z * d.z;
        const double b = o.x * d.x + o.z * d.z;
        for (double t : raizes(a, b, o.x * o.x + o.z * o.z - c.raio * c.raio))
        {
            if (!valido(t)) continue;
            const Vec3 p = raio.em(t);
            if (p.y >= 0 && p.y <= c.altura) melhor = {t, {p.x, 0, p.z}};
        }
    }

    void testar(Cone c)
    {
        tampa(0, c.raio, {0, -1, 0});
        const auto [o, d] = raio;
        const double k = c.raio / c.altura, h = c.altura - o.y;
        const double radial = d.x * d.x + d.z * d.z;
        double a = radial - k * k * d.y * d.y;
        if (std::abs(a) <= 1e-14 * radial) a = 0; // Paralelo a uma geratriz.
        const double b = o.x * d.x + o.z * d.z + k * k * h * d.y;
        for (double t : raizes(a, b, o.x * o.x + o.z * o.z - k * k * h * h))
        {
            if (!valido(t)) continue;
            const Vec3 p = raio.em(t);
            if (p.y < 0 || p.y > c.altura) continue;
            Vec3 n{p.x, k * k * (c.altura - p.y), p.z};
            if (norma(n) < 1e-12) n = {0, 1, 0}; // Convenção para o ápice.
            melhor = {t, n};
        }
    }

    void testar(const Malha& m, const std::vector<Triangulo>& triangulos)
    {
        // Möller–Trumbore em espaço local. A frente original acompanha
        // a peça mesmo que uma reflexão inverta a ordem aparente dos vértices.
        const auto [o, d] = raio;
        for (const auto& tri : triangulos)
        {
            const Vec3 p = vetorial(d, tri.lado2);
            const double det = escalar(tri.lado1, p);
            if (det == 0 || (!m.duplaFace && det < 0)) continue;
            const Vec3 s = o - tri.origem;
            const double u = escalar(s, p) / det;
            if (u < 0 || u > 1) continue;
            const Vec3 q = vetorial(s, tri.lado1);
            const double v = escalar(d, q) / det;
            if (v < 0 || u + v > 1) continue;
            const double t = escalar(tri.lado2, q) / det;
            if (!valido(t)) continue;
            melhor = {t, det > 0 ? tri.normal : -tri.normal, {}, tri.face};
            if (!m.uvs.empty())
            {
                const auto f = m.faces[tri.face];
                const Vec2 a = m.uvs[f[0]], b = m.uvs[f[1]], c = m.uvs[f[2]];
                melhor.uv = {(1 - u - v) * a.x + u * b.x + v * c.x,
                             (1 - u - v) * a.y + u * b.y + v * c.y};
            }
        }
    }
};
} // namespace

std::optional<Acerto> intersectar(const PecaPreparada& p, const Raio& raio, double limite)
{
    // Não renormalizar a direção local. O mesmo t precisa servir no mundo.
    Busca busca{{p.paraLocal.ponto(raio.origem), p.paraLocal.vetor(raio.direcao)}, {limite, {}}};
    const Geometria& g = p.peca.geometria;
    if (const auto* m = std::get_if<Malha>(&g))
        busca.testar(*m, p.triangulos);
    else if (const auto* e = std::get_if<Esfera>(&g))
        busca.testar(*e);
    else if (const auto* c = std::get_if<Cilindro>(&g))
        busca.testar(*c);
    else
        busca.testar(std::get<Cone>(g));

    if (busca.melhor.t == limite) return std::nullopt;
    busca.melhor.normal = unitario(p.paraNormal.vetor(busca.melhor.normal));
    return busca.melhor;
}
} // namespace ru::motor
