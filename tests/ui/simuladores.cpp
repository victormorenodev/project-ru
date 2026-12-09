#include "ru/contrato_ru.hpp"

namespace ru {

Cena criarRestaurante()
{
    Cena cena;
    cena.objetos = {{11, "Cadeira de teste"}, {22, "Mesa de teste"}};
    return cena;
}

Quadro renderizar(const Cena&, const Camera&, const OpcoesRender& opcoes)
{
    Quadro q{opcoes.largura, opcoes.altura, {}, {}};
    for (int y = 0; y < q.altura; ++y) {
        for (int x = 0; x < q.largura; ++x) {
            // Faixa superior de fundo, cadeira à esquerda e mesa à direita.
            const bool topo = y < q.altura / 4;
            const bool esquerda = x < q.largura / 2;
            q.ids.push_back(topo ? fundo : esquerda ? 11 : 22);
            q.pixels.push_back(topo ? RGB8{24, 30, 42} :
                               esquerda ? RGB8{180, 50, 40} : RGB8{40, 120, 160});
        }
    }
    return q;
}

} // namespace ru
