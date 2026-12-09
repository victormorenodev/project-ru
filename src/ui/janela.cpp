#include "janela.hpp"
#include "ru/contrato_ru.hpp"

#include <QImage>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>

namespace ru {

std::unique_ptr<QWidget> criarJanela()
{
    auto janela = std::make_unique<QWidget>();
    janela->setWindowTitle("RU de Natal");
    auto* layout = new QVBoxLayout(janela.get());
    auto* canvas = new QLabel(janela.get());
    canvas->setObjectName("canvas");
    layout->addWidget(canvas);

    // Primeira ligação ponta a ponta. A frente 3 moverá o render para um worker.
    const Quadro quadro = renderizar(criarRestaurante(), Camera{}, OpcoesRender{});
    QImage imagem(quadro.largura, quadro.altura, QImage::Format_RGB888);
    for (int y = 0; y < quadro.altura; ++y) {
        auto* linha = imagem.scanLine(y);
        for (int x = 0; x < quadro.largura; ++x) {
            const auto cor = quadro.pixels[static_cast<std::size_t>(y) * quadro.largura + x];
            linha[3 * x] = cor.r;
            linha[3 * x + 1] = cor.g;
            linha[3 * x + 2] = cor.b;
        }
    }
    canvas->setPixmap(QPixmap::fromImage(imagem));
    return janela;
}

} // namespace ru
