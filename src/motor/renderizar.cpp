#include "ru/contrato_ru.hpp"

#include <limits>
#include <stdexcept>

namespace ru {

Quadro renderizar(const Cena& cena, const Camera&, const OpcoesRender& opcoes)
{
    if (opcoes.largura <= 0 || opcoes.altura <= 0)
        throw std::invalid_argument("A resolução deve ser positiva.");
    const auto largura = static_cast<std::size_t>(opcoes.largura);
    const auto altura = static_cast<std::size_t>(opcoes.altura);
    if (largura > std::numeric_limits<std::size_t>::max() / altura)
        throw std::length_error("Resolução fora dos limites.");

    // Base da frente 1: o caso de cena vazia já obedece ao contrato.
    const auto tamanho = largura * altura;
    return {opcoes.largura, opcoes.altura, std::vector<RGB8>(tamanho, cena.corFundo),
            std::vector<IdObjeto>(tamanho, fundo)};
}

} // namespace ru
