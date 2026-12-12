#include "janela.hpp"

#include <QApplication>
#include <QLabel>
#include <QMouseEvent>
#include <iostream>

namespace {

void simularClique(QWidget* alvo, const QPointF& pos)
{
    QMouseEvent press(QEvent::MouseButtonPress, pos, alvo->mapToGlobal(pos),
                      Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(alvo, &press);

    QMouseEvent release(QEvent::MouseButtonRelease, pos, alvo->mapToGlobal(pos),
                        Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(alvo, &release);
}

} // namespace

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    auto janela = ru::criarJanela();
    janela->resize(1400, 660); // Gera margens horizontais (letterbox) no canvas
    janela->show();
    QApplication::processEvents();

    auto* canvas = janela->findChild<ru::CanvasRender*>("canvas");
    auto* label = janela->findChild<QLabel*>("labelSelecionado");
    if (!canvas || !label) return 1;

    const auto& imagem = canvas->imagemAtual();
    if (imagem.size() != QSize(800, 600) ||
        imagem.pixelColor(400, 10) != QColor(24, 30, 42) ||
        imagem.pixelColor(200, 300) != QColor(180, 50, 40) ||
        imagem.pixelColor(600, 300) != QColor(40, 120, 160)) {
        return 1;
    }

    const QRectF dest = canvas->retanguloDestino();
    if (dest.isEmpty() || dest.left() <= 1.0) return 1;

    // 1. Clique na metade esquerda inferior -> "Cadeira de teste"
    simularClique(canvas, QPointF(dest.left() + dest.width() * 0.25,
                                  dest.top() + dest.height() * 0.60));
    if (label->text() != "Cadeira de teste") return 1;

    // 2. Clique na margem esquerda (fora de dest) -> mantém "Cadeira de teste"
    simularClique(canvas, QPointF(dest.left() * 0.5, dest.center().y()));
    if (label->text() != "Cadeira de teste") return 1;

    // 3. Clique na metade direita inferior -> "Mesa de teste"
    simularClique(canvas, QPointF(dest.left() + dest.width() * 0.75,
                                  dest.top() + dest.height() * 0.60));
    if (label->text() != "Mesa de teste") return 1;

    // 4. Clique na faixa superior -> "Fundo"
    simularClique(canvas, QPointF(dest.center().x(),
                                  dest.top() + dest.height() * 0.10));
    if (label->text() != "Fundo") return 1;

    std::cout << "UI: quadro simulado e pick validados em Qt OK\n";
    return 0;
}