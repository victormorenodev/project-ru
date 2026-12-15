#include "janela.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QImage>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QTemporaryDir>
#include <QThread>
#include <cmath>
#include <iostream>

namespace {

bool quaseIgual(double a, double b, double eps = 1e-6)
{
    return std::abs(a - b) <= eps;
}

bool aguardarRender(ru::JanelaPrincipal* janela, int timeoutMs = 2000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        QApplication::processEvents();
        if (!janela->renderEmAndamento() && janela->revisaoPublicada() > 0) {
            QApplication::processEvents();
            return true;
        }
        QThread::msleep(5);
    }
    return false;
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

    janela->resize(1600, 780);
    janela->show();

    // Etapa 1: Adaptar ao CanvasRender e aguardar render assíncrono inicial
    if (!aguardarRender(janela)) return 1;

    auto* canvas = janela->findChild<ru::CanvasRender*>("canvas");
    auto* labelPick = janela->findChild<QLabel*>("labelSelecionado");
    auto* btnZoomIn = janela->findChild<QPushButton*>("btnZoomIn");
    auto* btnZoomOut = janela->findChild<QPushButton*>("btnZoomOut");
    auto* btnAplicar = janela->findChild<QPushButton*>("btnAplicarCamera");
    auto* spinXmin = janela->findChild<QDoubleSpinBox*>("cam_xmin");
    auto* spinXmax = janela->findChild<QDoubleSpinBox*>("cam_xmax");
    auto* spinD = janela->findChild<QDoubleSpinBox*>("cam_d");
    auto* btnPreset2Pts = janela->findChild<QPushButton*>("btnPreset2Pts");
    auto* btnPresetPlanta = janela->findChild<QPushButton*>("btnPresetPlanta");
    auto* chkSpot = janela->findChild<QCheckBox*>("chkLuzSpot");

    if (!canvas || !labelPick || !btnZoomIn || !btnZoomOut || !btnAplicar ||
        !spinXmin || !spinXmax || !spinD || !btnPreset2Pts || !btnPresetPlanta || !chkSpot) {
        return 1;
    }

    const auto& imagem = canvas->imagemAtual();
    if (imagem.size() != QSize(800, 600) ||
        imagem.pixelColor(400, 10) != QColor(24, 30, 42) ||
        imagem.pixelColor(200, 300) != QColor(180, 50, 40) ||
        imagem.pixelColor(600, 300) != QColor(40, 120, 160)) {
        return 1;
    }

    // Etapa 2: Pick à esquerda, à direita, no topo e nas margens (mantém o anterior)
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

    // Etapa 3: Zoom in/out preservando o centro em janela assimétrica
    spinXmin->setValue(-0.2);
    spinXmax->setValue(1.0); // centro = 0.4, semiextensão = 0.6
    btnAplicar->click();

    btnZoomIn->click(); // semiextensão = 0.48 -> [-0.08, 0.88]
    const auto camZoomIn = janela->cameraAtual();
    if (!quaseIgual((camZoomIn.xmin + camZoomIn.xmax) * 0.5, 0.4) ||
        !quaseIgual(camZoomIn.xmin, -0.08) ||
        !quaseIgual(camZoomIn.xmax, 0.88)) {
        return 1;
    }

    btnZoomOut->click(); // restaura [-0.2, 1.0]
    const auto camZoomOut = janela->cameraAtual();
    if (!quaseIgual(camZoomOut.xmin, -0.2) || !quaseIgual(camZoomOut.xmax, 1.0)) {
        return 1;
    }

    // Etapa 4: Translação WASD preservando at - eye e upPoint - eye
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
    if (!quaseIgual(depoisMove.at.x - depoisMove.eye.x, dirAntes.x) ||
        !quaseIgual(depoisMove.at.y - depoisMove.eye.y, dirAntes.y) ||
        !quaseIgual(depoisMove.at.z - depoisMove.eye.z, dirAntes.z) ||
        !quaseIgual(depoisMove.upPoint.x - depoisMove.eye.x, upAntes.x) ||
        !quaseIgual(depoisMove.upPoint.y - depoisMove.eye.y, upAntes.y) ||
        !quaseIgual(depoisMove.upPoint.z - depoisMove.eye.z, upAntes.z)) {
        return 1;
    }

    // Etapa 5: Rejeição de estado inválido mantendo a última câmera válida
    const auto antesInvalido = janela->cameraAtual();
    spinD->setValue(0.0);
    btnAplicar->click();
    if (!quaseIgual(janela->cameraAtual().d, antesInvalido.d)) {
        return 1;
    }
    spinD->setValue(antesInvalido.d);

    // Presets e iluminação
    btnPreset2Pts->click();
    if (janela->cameraAtual().projecao != ru::Projecao::Perspectiva ||
        !quaseIgual(janela->cameraAtual().eye.x, 11.4)) {
        return 1;
    }

    btnPresetPlanta->click();
    if (janela->cameraAtual().projecao != ru::Projecao::Ortografica ||
        !quaseIgual(janela->cameraAtual().eye.y, 13.0)) {
        return 1;
    }

    // Etapa 6: Dois pedidos rápidos consecutivos descartando o quadro antigo
    if (!aguardarRender(janela)) return 1;
    const auto revInicial = janela->revisaoPublicada();

    chkSpot->setChecked(false); // dispara revisão revInicial + 1
    chkSpot->setChecked(true);  // dispara revisão revInicial + 2 (sobrescreve/descarta anterior)

    if (!aguardarRender(janela)) return 1;
    if (janela->revisaoPublicada() != revInicial + 2 || !janela->opcoesAtuais().spot) {
        return 1;
    }

    // Etapa 8: Exportação PNG em QTemporaryDir validando dimensões (800 x 600) e cores
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) return 1;
    const QString caminhoPng = tempDir.filePath("saida_teste.png");
    if (!janela->salvarPng(caminhoPng, false)) return 1;

    QImage pngCarregado(caminhoPng);
    if (pngCarregado.isNull() ||
        pngCarregado.size() != QSize(800, 600) ||
        pngCarregado.pixelColor(400, 10) != QColor(24, 30, 42) ||
        pngCarregado.pixelColor(200, 300) != QColor(180, 50, 40) ||
        pngCarregado.pixelColor(600, 300) != QColor(40, 120, 160)) {
        return 1;
    }

    if (janela->salvarPng(tempDir.filePath("pasta_inexistente/falha.png"), false)) {
        return 1;
    }

    // Etapa 7: Fechamento da janela com render em andamento
    for (int i = 0; i < 10; ++i) {
        simularTecla(canvas, i % 2 == 0 ? Qt::Key_W : Qt::Key_S);
    }
    janela->close();
    QApplication::processEvents();

    std::cout << "UI: todas as 9 etapas de teste-ui validadas em offscreen OK\n";
    return 0;
}