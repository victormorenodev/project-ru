#pragma once

#include "ru/contrato_ru.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QImage>
#include <QLabel>
#include <QPointF>
#include <QPushButton>
#include <QRectF>
#include <QWidget>
#include <array>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>

namespace ru {

enum class VistaPreset {
    UmPontoFuga,
    DoisPontosFuga,
    TresPontosFuga,
    PlantaOrtografica
};

class CanvasRender : public QWidget {
public:
    explicit CanvasRender(QWidget* parent = nullptr);

    void definirQuadro(const Quadro& quadro);
    void definirAoSelecionarObjeto(std::function<void(IdObjeto)> callback);
    void definirAoMoverCamera(std::function<void(const Vec3& delta)> callback);
    void definirAoGirarCamera(std::function<void(double deltaYaw, double deltaPitch)> callback);
    void definirAoZoom(std::function<void(bool aproximar)> callback);
    void definirAoPlanificarCamera(std::function<void()> callback);

    const QImage& imagemAtual() const noexcept { return imagem_; }
    QRectF retanguloDestino() const noexcept { return destino_; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QImage imagem_;
    Quadro quadro_;
    QRectF destino_;

    bool pressionado_{false};
    bool arrastando_{false};
    QPointF posPress_;
    QPointF posAnterior_;

    std::function<void(IdObjeto)> aoSelecionarObjeto_;
    std::function<void(const Vec3&)> aoMoverCamera_;
    std::function<void(double, double)> aoGirarCamera_;
    std::function<void(bool)> aoZoom_;
    std::function<void()> aoPlanificarCamera_;
};

class JanelaPrincipal : public QWidget {
public:
    explicit JanelaPrincipal(QWidget* parent = nullptr);
    ~JanelaPrincipal() override;

    const Camera& cameraAtual() const noexcept { return camera_; }
    const OpcoesRender& opcoesAtuais() const noexcept { return opcoes_; }
    std::uint64_t revisaoPublicada() const noexcept { return revisaoPublicada_; }
    bool renderEmAndamento() const;
    bool salvarPng(const QString& caminho, bool exibirAlertaErro = true);
    bool carregarCenarioTxt(const QString& caminho, bool exibirAlertaErro = true);
    bool salvarCenarioTxt(const QString& caminho, bool exibirAlertaErro = true);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    struct PedidoRender {
        std::uint64_t revisao{};
        Camera camera;
        OpcoesRender opcoes;
    };

    void construirMapaObjetos();
    void agendarRender();
    void loopWorker();
    void encerrarWorker();
    void tratarPick(IdObjeto id);

    void transladarCamera(const Vec3& deltaLocal);
    void rotacionarCamera(double deltaYaw, double deltaPitch);
    void aplicarZoom(bool aproximar);
    void alterarProjecao(int indice);
    void aplicarPreset(VistaPreset preset);
    void atualizarOpcoesLuz();
    void acaoSalvarPng();
    void aplicarCameraDoFormulario();
    void sincronizarFormularioCamera();
    void limparEstilosErro();
    void planificarCamera();
    void acaoCarregarTxt();
    void acaoSalvarTxt();

    Cena cena_;
    Camera camera_;
    OpcoesRender opcoes_;
    std::unordered_map<IdObjeto, std::string> nomesObjetos_;

    // Controle de concorrência (worker thread)
    mutable std::mutex mutexRender_;
    std::condition_variable cvRender_;
    std::optional<PedidoRender> pedidoPendente_;
    std::uint64_t revisaoAtual_{0};
    std::uint64_t revisaoPublicada_{0};
    bool renderizando_{false};
    bool encerrando_{false};
    std::thread worker_;

    CanvasRender* canvas_{nullptr};
    QLabel* labelSelecionado_{nullptr};
    QLabel* labelStatusCamera_{nullptr};

    QPushButton* btnPreset1Pt_{nullptr};
    QPushButton* btnPreset2Pts_{nullptr};
    QPushButton* btnPreset3Pts_{nullptr};
    QPushButton* btnPresetPlanta_{nullptr};

    QCheckBox* chkLuzAmbiente_{nullptr};
    QCheckBox* chkLuzPontual_{nullptr};
    QCheckBox* chkLuzDirecional_{nullptr};
    QCheckBox* chkLuzSpot_{nullptr};

    QPushButton* btnSalvarPng_{nullptr};

    QComboBox* comboProjecao_{nullptr};
    std::array<QDoubleSpinBox*, 3> spinObliqua_{};
    QPushButton* btnZoomIn_{nullptr};
    QPushButton* btnZoomOut_{nullptr};

    std::array<QDoubleSpinBox*, 3> spinEye_{};
    std::array<QDoubleSpinBox*, 3> spinAt_{};
    std::array<QDoubleSpinBox*, 3> spinUp_{};
    QDoubleSpinBox* spinD_{nullptr};
    QDoubleSpinBox* spinXmin_{nullptr};
    QDoubleSpinBox* spinXmax_{nullptr};
    QDoubleSpinBox* spinYmin_{nullptr};
    QDoubleSpinBox* spinYmax_{nullptr};
    QPushButton* btnAplicarCamera_{nullptr};
    QPushButton* btnCarregarTxt_{nullptr};
    QPushButton* btnSalvarTxt_{nullptr};

    bool atualizandoCampos_{false};
};

std::unique_ptr<QWidget> criarJanela();

} // namespace ru