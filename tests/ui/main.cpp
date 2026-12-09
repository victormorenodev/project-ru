#include "janela.hpp"

#include <QApplication>
#include <QLabel>
#include <iostream>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    auto janela = ru::criarJanela();
    auto* canvas = janela->findChild<QLabel*>("canvas");
    if (!canvas) return 1;
    const auto imagem = canvas->pixmap().toImage();
    if (imagem.size() != QSize(800, 600) ||
        imagem.pixelColor(400, 10) != QColor(24, 30, 42) ||
        imagem.pixelColor(200, 300) != QColor(180, 50, 40) ||
        imagem.pixelColor(600, 300) != QColor(40, 120, 160)) return 1;
    std::cout << "UI: quadro simulado exibido em Qt OK\n";
}
