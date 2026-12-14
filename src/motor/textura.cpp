#include "raio.hpp"
#include <algorithm>

namespace ru::motor
{
Vec3 amostrar(const Textura& textura, Vec2 uv)
{
    auto indice = [](double t, int tamanho) {
        // floor(-0.2) = -1, logo -0.2 repete o texel de 0.8.
        return std::min(tamanho - 1, static_cast<int>((t - std::floor(t)) * tamanho));
    };
    const auto linha = static_cast<std::size_t>(indice(uv.y, textura.altura));
    const RGB8 cor = textura.pixels[linha * textura.largura + indice(uv.x, textura.largura)];
    return {cor.r / 255., cor.g / 255., cor.b / 255.};
}
} // namespace ru::motor
