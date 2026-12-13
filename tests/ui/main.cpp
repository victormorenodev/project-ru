#include "janela.hpp"

#include <QApplication>
#include <QDoubleSpinBox>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <cmath>
#include <iostream>

namespace {

bool quaseIgual(double a, double b, double eps = 1e-6)
{
    return std::abs(a - b) <= eps;
}

void simularClique(QWidget* alvo, const QPointF& pos)
{
    QMouseEvent press(QEvent::MouseButtonPress, pos, alvo->mapToGlobal(pos),
                      Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(alvo, &press);

    QMouseEvent release(QEvent::MouseButtonRelease, pos, alvo->mapToGlobal(pos),
                        Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(alvo, &release);
}

void simularTecla(QWidget* alvo, Qt::Key tecla)
{
    QKeyEvent press(QEvent::KeyPress, tecla, Qt::NoModifier);
    QApplication::sendEvent(alvo, &press);
}

} // namespace

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    auto base = ru::criarJanela();
    auto* janela = dynamic_cast<ru::JanelaPrincipal*>(base.get());
    if (!janela) return 1;

    janela->resize(1400, 760);
    janela->show();
    QApplication::processEvents();

    auto* canvas = janela->findChild<ru::CanvasRender*>("canvas");
    auto* labelPick = janela->findChild<QLabel*>("labelSelecionado");
    auto* btnZoomIn = janela->findChild<QPushButton*>("btnZoomIn");
    auto* btnZoomOut = janela->findChild<QPushButton*>("btnZoomOut");
    auto* btnAplicar = janela->findChild<QPushButton*>("btnAplicarCamera");
    auto* spinXmin = janela->findChild<QDoubleSpinBox*>("cam_xmin");
    auto* spinXmax = janela->findChild<QDoubleSpinBox*>("cam_xmax");
    auto* spinD = janela->findChild<QDoubleSpinBox*>("cam_d");

    if (!canvas || !labelPick || !btnZoomIn || !btnZoomOut || !btnAplicar ||
        !spinXmin || !spinXmax || !spinD) {
        return 1;
    }

    // 1. Pixels iniciais e Pick
    const auto& imagem = canvas->imagemAtual();
    if (imagem.size() != QSize(800, 600) ||
        imagem.pixelColor(400, 10) != QColor(24, 30, 42) ||
        imagem.pixelColor(200, 300) != QColor(180, 50, 40) ||
        imagem.pixelColor(600, 300) != QColor(40, 120, 160)) {
        return 1;
    }

    const QRectF dest = canvas->retanguloDestino();
    if (dest.isEmpty() || dest.left() <= 1.0) return 1;

    simularClique(canvas, QPointF(dest.left() + dest.width() * 0.25, dest.top() + dest.height() * 0.60));
    if (labelPick->text() != "Cadeira de teste") return 1;

    simularClique(canvas, QPointF(dest.left() * 0.5, dest.center().y()));
    if (labelPick->text() != "Cadeira de teste") return 1;

    simularClique(canvas, QPointF(dest.left() + dest.width() * 0.75, dest.top() + dest.height() * 0.60));
    if (labelPick->text() != "Mesa de teste") return 1;

    simularClique(canvas, QPointF(dest.center().x(), dest.top() + dest.height() * 0.10));
    if (labelPick->text() != "Fundo") return 1;

    // 2. Zoom em janela assimétrica preserva o centro
    spinXmin->setValue(-0.2);
    spinXmax->setValue(1.0); // centro em 0.4, semiextensão 0.6
    btnAplicar->click();

    btnZoomIn->click(); // semiextensão vira 0.48 -> [-0.08, 0.88]
    const auto camZoomIn = janela->cameraAtual();
    if (!quaseIgual((camZoomIn.xmin + camZoomIn.xmax) * 0.5, 0.4) ||
        !quaseIgual(camZoomIn.xmin, -0.08) ||
        !quaseIgual(camZoomIn.xmax, 0.88)) {
        return 1;
    }

    btnZoomOut->click(); // volta para [-0.2, 1.0]
    const auto camZoomOut = janela->cameraAtual();
    if (!quaseIgual(camZoomOut.xmin, -0.2) || !quaseIgual(camZoomOut.xmax, 1.0)) {
        return 1;
    }

    // 3. Translação WASD preserva vetor de visada (at - eye) e orientação (upPoint - eye)
    const auto antesMove = janela->cameraAtual();
    const ru::Vec3 dirAntes{
        antesMove.at.x - antesMove.eye.x,
        antesMove.at.y - antesMove.eye.y,
        antesMove.at.z - antesMove.eye.z
    };
    const ru::Vec3 upAntes{
        antesMove.upPoint.x - antesMove.eye.x,
        antesMove.upPoint.y - antesMove.eye.y,
        antesMove.upPoint.z - antesMove.eye.z
    };

    simularTecla(canvas, Qt::Key_W);
    simularTecla(canvas, Qt::Key_D);
    simularTecla(canvas, Qt::Key_E);

    const auto depoisMove = janela->cameraAtual();
    if (quaseIgual(depoisMove.eye.x, antesMove.eye.x) &&
        quaseIgual(depoisMove.eye.y, antesMove.eye.y) &&
        quaseIgual(depoisMove.eye.z, antesMove.eye.z)) {
        return 1;
    }
    if (!quaseIgual(depoisMove.at.x - depoisMove.eye.x, dirAntes.x) ||
        !quaseIgual(depoisMove.at.y - depoisMove.eye.y, dirAntes.y) ||
        !quaseIgual(depoisMove.at.z - depoisMove.eye.z, dirAntes.z) ||
        !quaseIgual(depoisMove.upPoint.x - depoisMove.eye.x, upAntes.x) ||
        !quaseIgual(depoisMove.upPoint.y - depoisMove.eye.y, upAntes.y) ||
        !quaseIgual(depoisMove.upPoint.z - depoisMove.eye.z, upAntes.z)) {
        return 1;
    }

    // 4. Rejeição de estado inválido conserva a última câmera válida
    const auto antesInvalido = janela->cameraAtual();
    spinD->setValue(0.0);
    btnAplicar->click();
    if (!quaseIgual(janela->cameraAtual().d, antesInvalido.d)) {
        return 1;
    }

    std::cout << "UI: pick, zoom assimetrico, navegacao e validacao OK\n";
    return 0;
}