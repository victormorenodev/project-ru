#include "raio.hpp"
#include <algorithm>

namespace ru::motor
{
namespace
{
struct Incidencia
{
    Vec3 paraLuz;
    double distancia;
};

std::optional<Incidencia> incidencia(const Luz& luz, Vec3 ponto, const OpcoesRender& o)
{
    if (const auto* d = std::get_if<Direcional>(&luz.fonte))
    {
        if (!o.direcional) return std::nullopt;
        return Incidencia{-unitario(d->direcao), infinito};
    }

    const auto* spot = std::get_if<Spot>(&luz.fonte);
    if (spot ? !o.spot : !o.pontual) return std::nullopt;
    const Vec3 posicao = spot ? spot->posicao : std::get<Pontual>(luz.fonte).posicao;
    const Vec3 delta = posicao - ponto;
    const double distancia = norma(delta);
    if (distancia <= 1e-6) return std::nullopt;
    const Vec3 l = delta * (1 / distancia);
    if (spot && escalar(-l, unitario(spot->direcao)) < std::cos(spot->semiangulo)) return std::nullopt;
    return Incidencia{l, distancia};
}

std::uint8_t canal(double c)
{
    return static_cast<std::uint8_t>(std::lround(std::clamp(c, 0., 1.) * 255));
}
} // namespace

RGB8 iluminar(const Mundo& mundo, const OpcoesRender& opcoes, const Material& m, const Raio& raio,
              const Acerto& acerto)
{
    const Vec3 p = raio.em(acerto.t), n = acerto.normal, v = -raio.direcao;
    const Vec3 tinta = m.textura ? amostrar(mundo.cena.texturas[*m.textura], acerto.uv) : Vec3{1, 1, 1};
    Vec3 cor = opcoes.ambiente ? modular(mundo.cena.ambiente, modular(m.ka, tinta)) : Vec3{};
    for (const auto& luz : mundo.cena.luzes)
    {
        const auto fonte = incidencia(luz, p, opcoes);
        if (!fonte) continue;
        const auto [l, distancia] = *fonte;
        const double nl = escalar(n, l);
        if (nl <= 0) continue;

        // Avançar um micrômetro na direção da fonte e descontá-lo do percurso.
        constexpr double margem = 1e-6;
        if (mundo.obstruido({p + l * margem, l}, distancia - margem)) continue;

        const Vec3 r = n * (2 * nl) - l;
        const Vec3 difusa = modular(m.kd, tinta) * nl;
        const Vec3 especular = m.ke * std::pow(std::max(0., escalar(r, v)), m.brilho);
        cor = cor + modular(luz.intensidade, difusa + especular);
    }
    return {canal(cor.x), canal(cor.y), canal(cor.z)};
}
} // namespace ru::motor
