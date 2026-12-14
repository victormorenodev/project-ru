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
    spinXmax->setValue(1.0);
    btnAplicar->click();

    btnZoomIn->click();
    const auto camZoomIn = janela->cameraAtual();
    if (!quaseIgual((camZoomIn.xmin + camZoomIn.xmax) * 0.5, 0.4) ||
        !quaseIgual(camZoomIn.xmin, -0.08) ||
        !quaseIgual(camZoomIn.xmax, 0.88)) {
        return 1;
    }

    btnZoomOut->click();
    const auto camZoomOut = janela->cameraAtual();
    if (!quaseIgual(camZoomOut.xmin, -0.2) || !quaseIgual(camZoomOut.xmax, 1.0)) {
        return 1;
    }

    // 3. Translação WASD preserva vetor de visada e orientação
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

    // 4. Rejeição de estado inválido conserva a última câmera válida
    const auto antesInvalido = janela->cameraAtual();
    spinD->setValue(0.0);
    btnAplicar->click();
    if (!quaseIgual(janela->cameraAtual().d, antesInvalido.d)) {
        return 1;
    }

    // 5. Presets de vistas reproduzíveis
    btnPreset2Pts->click();
    const auto cam2Pts = janela->cameraAtual();
    if (cam2Pts.projecao != ru::Projecao::Perspectiva ||
        !quaseIgual(cam2Pts.eye.x, 11.4) || !quaseIgual(cam2Pts.at.x, 6.0)) {
        return 1;
    }

    btnPresetPlanta->click();
    const auto camPlanta = janela->cameraAtual();
    if (camPlanta.projecao != ru::Projecao::Ortografica ||
        !quaseIgual(camPlanta.eye.y, 13.0) || !quaseIgual(camPlanta.xmin, -8.0)) {
        return 1;
    }

    // 6. Controles de iluminação e dois pedidos rápidos consecutivos
    const auto revAntes = janela->revisaoPublicada();
    chkSpot->setChecked(false);
    chkSpot->setChecked(true);
    chkSpot->setChecked(false);
    if (!aguardarRender(janela) || janela->opcoesAtuais().spot || janela->revisaoPublicada() <= revAntes) {
        return 1;
    }

    // 7. Exportação PNG em diretório temporário (dimensões e cores)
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

    // 8. Fechamento durante render em andamento não deve travar nem falhar
    simularTecla(canvas, Qt::Key_W);
    simularTecla(canvas, Qt::Key_S);
    janela->close();
    QApplication::processEvents();

    std::cout << "UI: worker assincrono, pick, zoom, navegacao, presets, luzes e PNG OK\n";
    return 0;
}