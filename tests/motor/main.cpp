#include "teste.hpp"
#include "ru/contrato_ru.hpp"

#include <iostream>

int main()
{
    ru::motor::testarCamera();
    ru::motor::testarGeometria();
    ru::motor::testarTransformacoes();
    ru::motor::testarLuzes();
    ru::motor::testarDesempenho();
    ru::Cena vazia;
    vazia.corFundo = {12, 34, 56};
    const auto q = ru::renderizar(vazia, {}, {17, 9});
    if (q.largura != 17 || q.altura != 9 || q.ids.size() != 153 || q.pixels.size() != 153) return 1;
    for (std::size_t i = 0; i < q.ids.size(); ++i)
    {
        const auto cor = q.pixels[i];
        if (q.ids[i] != ru::fundo || cor.r != 12 || cor.g != 34 || cor.b != 56) return 1;
    }
    std::cout << "Motor: câmera, geometria, transformações, Phong, UV, sombras, buffers e equivalência "
                 "paralela OK\n";
}
