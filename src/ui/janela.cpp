#include "janela.hpp"

#include <QApplication>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace ru {

namespace {

Vec3 somar(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 subtrair(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 escalar(const Vec3& v, double s) { return {v.x * s, v.y * s, v.z * s}; }
double produtoEscalar(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Vec3 produtoVetorial(const Vec3& a, const Vec3& b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

double norma(const Vec3& v) { return std::sqrt(produtoEscalar(v, v)); }

Vec3 normalizar(const Vec3& v)
{
    const double n = norma(v);
    if (n <= 1e-12) return {0.0, 0.0, 0.0};
    return escalar(v, 1.0 / n);
}

QDoubleSpinBox* criarSpinCoord(QWidget* parent, const QString& nome, double minVal, double maxVal, double passo)
{
    auto* spin = new QDoubleSpinBox(parent);
    spin->setObjectName(nome);
    spin->setRange(minVal, maxVal);
    spin->setDecimals(3);
    spin->setSingleStep(passo);
    spin->setKeyboardTracking(false);
    return spin;
}

} // namespace

// CanvasRender
CanvasRender::CanvasRender(QWidget* parent)
    : QWidget(parent)
{
    setObjectName("canvas");
    setMinimumSize(400, 300);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void CanvasRender::definirQuadro(const Quadro& quadro)
{
    quadro_ = quadro;

    if (quadro_.largura <= 0 || quadro_.altura <= 0 ||
        quadro_.pixels.size() != static_cast<std::size_t>(quadro_.largura) * quadro_.altura) {
        imagem_ = QImage();
        update();
        return;
    }

    QImage novaImagem(quadro_.largura, quadro_.altura, QImage::Format_RGB888);
    for (int y = 0; y < quadro_.altura; ++y) {
        auto* linha = novaImagem.scanLine(y);
        const std::size_t offset = static_cast<std::size_t>(y) * quadro_.largura;
        for (int x = 0; x < quadro_.largura; ++x) {
            const RGB8 cor = quadro_.pixels[offset + x];
            linha[3 * x] = cor.r;
            linha[3 * x + 1] = cor.g;
            linha[3 * x + 2] = cor.b;
        }
    }

    imagem_ = std::move(novaImagem);
    update();
}

void CanvasRender::definirAoSelecionarObjeto(std::function<void(IdObjeto)> callback)
{
    aoSelecionarObjeto_ = std::move(callback);
}

void CanvasRender::definirAoMoverCamera(std::function<void(const Vec3&)> callback)
{
    aoMoverCamera_ = std::move(callback);
}

void CanvasRender::definirAoGirarCamera(std::function<void(double, double)> callback)
{
    aoGirarCamera_ = std::move(callback);
}

void CanvasRender::definirAoZoom(std::function<void(bool)> callback)
{
    aoZoom_ = std::move(callback);
}

void CanvasRender::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor(18, 20, 26));

    if (imagem_.isNull() || width() <= 0 || height() <= 0) {
        destino_ = QRectF();
        return;
    }

    const double larguraWidget = static_cast<double>(width());
    const double alturaWidget = static_cast<double>(height());
    const double larguraImg = static_cast<double>(imagem_.width());
    const double alturaImg = static_cast<double>(imagem_.height());

    const double escala = std::min(larguraWidget / larguraImg, alturaWidget / alturaImg);
    const double larguraDesenhada = larguraImg * escala;
    const double alturaDesenhada = alturaImg * escala;
    const double esquerda = (larguraWidget - larguraDesenhada) * 0.5;
    const double topo = (alturaWidget - alturaDesenhada) * 0.5;

    destino_ = QRectF(esquerda, topo, larguraDesenhada, alturaDesenhada);
    painter.drawImage(destino_, imagem_);
}

void CanvasRender::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        setFocus(Qt::MouseFocusReason);
        pressionado_ = true;
        arrastando_ = false;
        posPress_ = event->position();
        posAnterior_ = posPress_;
    }
    QWidget::mousePressEvent(event);
}

void CanvasRender::mouseMoveEvent(QMouseEvent* event)
{
    if (pressionado_ && (event->buttons() & Qt::LeftButton)) {
        const QPointF atual = event->position();
        if (!arrastando_ && (atual - posPress_).manhattanLength() >= QApplication::startDragDistance()) {
            arrastando_ = true;
        }
        if (arrastando_ && aoGirarCamera_) {
            const QPointF delta = atual - posAnterior_;
            constexpr double sensibilidade = 0.005;
            aoGirarCamera_(-delta.x() * sensibilidade, -delta.y() * sensibilidade);
        }
        posAnterior_ = atual;
    }
    QWidget::mouseMoveEvent(event);
}

void CanvasRender::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && pressionado_) {
        const bool foiClique = !arrastando_ &&
            (event->position() - posPress_).manhattanLength() < QApplication::startDragDistance();
        pressionado_ = false;
        arrastando_ = false;

        if (foiClique &&
            !destino_.isEmpty() &&
            quadro_.largura > 0 && quadro_.altura > 0 &&
            quadro_.ids.size() == static_cast<std::size_t>(quadro_.largura) * quadro_.altura) {

            const double mx = event->position().x();
            const double my = event->position().y();

            if (mx >= destino_.left() && mx < destino_.right() &&
                my >= destino_.top() && my < destino_.bottom()) {

                int coluna = static_cast<int>(
                    std::floor((mx - destino_.left()) * quadro_.largura / destino_.width()));
                int linha = static_cast<int>(
                    std::floor((my - destino_.top()) * quadro_.altura / destino_.height()));

                coluna = std::clamp(coluna, 0, quadro_.largura - 1);
                linha = std::clamp(linha, 0, quadro_.altura - 1);

                const IdObjeto id = quadro_.ids[static_cast<std::size_t>(linha) * quadro_.largura + coluna];
                if (aoSelecionarObjeto_) {
                    aoSelecionarObjeto_(id);
                }
            }
        }
    }
    QWidget::mouseReleaseEvent(event);
}

void CanvasRender::wheelEvent(QWheelEvent* event)
{
    if (aoZoom_ && event->angleDelta().y() != 0) {
        aoZoom_(event->angleDelta().y() > 0);
        event->accept();
        return;
    }
    QWidget::wheelEvent(event);
}

void CanvasRender::keyPressEvent(QKeyEvent* event)
{
    if (!aoMoverCamera_) {
        QWidget::keyPressEvent(event);
        return;
    }

    constexpr double passo = 0.25;
    switch (event->key()) {
    case Qt::Key_W:
        aoMoverCamera_({0.0, 0.0, passo});
        return;
    case Qt::Key_S:
        aoMoverCamera_({0.0, 0.0, -passo});
        return;
    case Qt::Key_D:
        aoMoverCamera_({passo, 0.0, 0.0});
        return;
    case Qt::Key_A:
        aoMoverCamera_({-passo, 0.0, 0.0});
        return;
    case Qt::Key_E:
        aoMoverCamera_({0.0, passo, 0.0});
        return;
    case Qt::Key_Q:
        aoMoverCamera_({0.0, -passo, 0.0});
        return;
    default:
        break;
    }

    QWidget::keyPressEvent(event);
}


// JanelaPrincipal
JanelaPrincipal::JanelaPrincipal(QWidget* parent)
    : QWidget(parent)
    , cena_(criarRestaurante())
{
    setWindowTitle("RU de Natal");
    resize(1200, 760);

    construirMapaObjetos();

    auto* layoutPrincipal = new QHBoxLayout(this);
    layoutPrincipal->setContentsMargins(8, 8, 8, 8);
    layoutPrincipal->setSpacing(10);

    canvas_ = new CanvasRender(this);
    canvas_->definirAoSelecionarObjeto([this](IdObjeto id) { tratarPick(id); });
    canvas_->definirAoMoverCamera([this](const Vec3& delta) { transladarCamera(delta); });
    canvas_->definirAoGirarCamera([this](double yaw, double pitch) { rotacionarCamera(yaw, pitch); });
    canvas_->definirAoZoom([this](bool aproximar) { aplicarZoom(aproximar); });
    layoutPrincipal->addWidget(canvas_, 1);

    auto* scrollPainel = new QScrollArea(this);
    scrollPainel->setWidgetResizable(true);
    scrollPainel->setFixedWidth(360);

    auto* painelConteudo = new QWidget(scrollPainel);
    auto* layoutPainel = new QVBoxLayout(painelConteudo);
    layoutPainel->setAlignment(Qt::AlignTop);
    layoutPainel->setSpacing(10);

    // 1. Grupo Pick
    auto* grupoPick = new QGroupBox("Objeto Selecionado (Pick)", painelConteudo);
    auto* layoutPick = new QVBoxLayout(grupoPick);
    labelSelecionado_ = new QLabel("Nenhum (clique na cena)", grupoPick);
    labelSelecionado_->setObjectName("labelSelecionado");
    labelSelecionado_->setWordWrap(true);
    layoutPick->addWidget(labelSelecionado_);
    layoutPainel->addWidget(grupoPick);

    // 2. Grupo Projeção e Zoom
    auto* grupoProj = new QGroupBox("Projeção e Zoom", painelConteudo);
    auto* layoutProj = new QVBoxLayout(grupoProj);

    comboProjecao_ = new QComboBox(grupoProj);
    comboProjecao_->setObjectName("comboProjecao");
    comboProjecao_->addItem("Perspectiva", static_cast<int>(Projecao::Perspectiva));
    comboProjecao_->addItem("Ortográfica", static_cast<int>(Projecao::Ortografica));
    comboProjecao_->addItem("Oblíqua", static_cast<int>(Projecao::Obliqua));
    connect(comboProjecao_, &QComboBox::currentIndexChanged, this, [this](int idx) {
        alterarProjecao(idx);
    });
    layoutProj->addWidget(comboProjecao_);

    auto* gridObliqua = new QGridLayout();
    gridObliqua->addWidget(new QLabel("Dir. Oblíqua:", grupoProj), 0, 0);
    const char* eixosOb[3] = {"x", "y", "z"};
    for (int i = 0; i < 3; ++i) {
        spinObliqua_[i] = criarSpinCoord(grupoProj, QString("obliqua_%1").arg(eixosOb[i]), -20.0, 20.0, 0.1);
        gridObliqua->addWidget(spinObliqua_[i], 0, i + 1);
    }
    layoutProj->addLayout(gridObliqua);

    auto* layoutZoom = new QHBoxLayout();
    btnZoomIn_ = new QPushButton("Zoom In (+)", grupoProj);
    btnZoomIn_->setObjectName("btnZoomIn");
    btnZoomOut_ = new QPushButton("Zoom Out (-)", grupoProj);
    btnZoomOut_->setObjectName("btnZoomOut");
    connect(btnZoomIn_, &QPushButton::clicked, this, [this]() { aplicarZoom(true); });
    connect(btnZoomOut_, &QPushButton::clicked, this, [this]() { aplicarZoom(false); });
    layoutZoom->addWidget(btnZoomIn_);
    layoutZoom->addWidget(btnZoomOut_);
    layoutProj->addLayout(layoutZoom);

    layoutPainel->addWidget(grupoProj);

    // 3. Grupo Câmera
    auto* grupoCam = new QGroupBox("Câmera e Janela de Visão", painelConteudo);
    auto* layoutCam = new QVBoxLayout(grupoCam);

    auto* gridVetores = new QGridLayout();
    gridVetores->addWidget(new QLabel("X", grupoCam), 0, 1, Qt::AlignCenter);
    gridVetores->addWidget(new QLabel("Y", grupoCam), 0, 2, Qt::AlignCenter);
    gridVetores->addWidget(new QLabel("Z", grupoCam), 0, 3, Qt::AlignCenter);

    const char* eixos[3] = {"x", "y", "z"};
    gridVetores->addWidget(new QLabel("Eye:", grupoCam), 1, 0);
    gridVetores->addWidget(new QLabel("At:", grupoCam), 2, 0);
    gridVetores->addWidget(new QLabel("Up:", grupoCam), 3, 0);

    for (int i = 0; i < 3; ++i) {
        spinEye_[i] = criarSpinCoord(grupoCam, QString("eye_%1").arg(eixos[i]), -100.0, 100.0, 0.25);
        spinAt_[i] = criarSpinCoord(grupoCam, QString("at_%1").arg(eixos[i]), -100.0, 100.0, 0.25);
        spinUp_[i] = criarSpinCoord(grupoCam, QString("up_%1").arg(eixos[i]), -100.0, 100.0, 0.25);
        gridVetores->addWidget(spinEye_[i], 1, i + 1);
        gridVetores->addWidget(spinAt_[i], 2, i + 1);
        gridVetores->addWidget(spinUp_[i], 3, i + 1);
    }
    layoutCam->addLayout(gridVetores);

    auto* formJanela = new QFormLayout();
    spinD_ = criarSpinCoord(grupoCam, "cam_d", -100.0, 100.0, 0.1);
    spinXmin_ = criarSpinCoord(grupoCam, "cam_xmin", -100.0, 100.0, 0.1);
    spinXmax_ = criarSpinCoord(grupoCam, "cam_xmax", -100.0, 100.0, 0.1);
    spinYmin_ = criarSpinCoord(grupoCam, "cam_ymin", -100.0, 100.0, 0.1);
    spinYmax_ = criarSpinCoord(grupoCam, "cam_ymax", -100.0, 100.0, 0.1);

    formJanela->addRow("Distância focal (d):", spinD_);
    formJanela->addRow("xmin:", spinXmin_);
    formJanela->addRow("xmax:", spinXmax_);
    formJanela->addRow("ymin:", spinYmin_);
    formJanela->addRow("ymax:", spinYmax_);
    layoutCam->addLayout(formJanela);

    btnAplicarCamera_ = new QPushButton("Aplicar Câmera", grupoCam);
    btnAplicarCamera_->setObjectName("btnAplicarCamera");
    connect(btnAplicarCamera_, &QPushButton::clicked, this, [this]() {
        aplicarCameraDoFormulario();
    });
    layoutCam->addWidget(btnAplicarCamera_);

    labelStatusCamera_ = new QLabel("Câmera válida (WASD/QE + Arraste no canvas)", grupoCam);
    labelStatusCamera_->setObjectName("labelStatusCamera");
    labelStatusCamera_->setWordWrap(true);
    layoutCam->addWidget(labelStatusCamera_);

    layoutPainel->addWidget(grupoCam);

    scrollPainel->setWidget(painelConteudo);
    layoutPrincipal->addWidget(scrollPainel);

    sincronizarFormularioCamera();
    renderizarAgora();
}

void JanelaPrincipal::construirMapaObjetos()
{
    nomesObjetos_.clear();
    nomesObjetos_[fundo] = "Fundo";
    for (const auto& obj : cena_.objetos) {
        nomesObjetos_[obj.id] = obj.nome;
    }
}

void JanelaPrincipal::renderizarAgora()
{
    const Quadro quadro = renderizar(cena_, camera_, opcoes_);
    canvas_->definirQuadro(quadro);
}

void JanelaPrincipal::tratarPick(IdObjeto id)
{
    if (!labelSelecionado_) return;

    const auto it = nomesObjetos_.find(id);
    if (it != nomesObjetos_.end()) {
        labelSelecionado_->setText(QString::fromStdString(it->second));
    } else if (id == fundo) {
        labelSelecionado_->setText("Fundo");
    } else {
        labelSelecionado_->setText(QString("Objeto desconhecido (ID %1)").arg(id));
    }
}

void JanelaPrincipal::transladarCamera(const Vec3& deltaLocal)
{
    const Vec3 visada = subtrair(camera_.at, camera_.eye);
    Vec3 frenteXZ{visada.x, 0.0, visada.z};
    if (norma(frenteXZ) <= 1e-6) {
        frenteXZ = {0.0, 0.0, -1.0};
    } else {
        frenteXZ = normalizar(frenteXZ);
    }

    const Vec3 mundoUp{0.0, 1.0, 0.0};
    const Vec3 direita = normalizar(produtoVetorial(frenteXZ, mundoUp));

    const Vec3 deslocamento = somar(
        somar(escalar(direita, deltaLocal.x), escalar(mundoUp, deltaLocal.y)),
        escalar(frenteXZ, deltaLocal.z));

    camera_.eye = somar(camera_.eye, deslocamento);
    camera_.at = somar(camera_.at, deslocamento);
    camera_.upPoint = somar(camera_.upPoint, deslocamento);

    limparEstilosErro();
    sincronizarFormularioCamera();
    renderizarAgora();
}

void JanelaPrincipal::rotacionarCamera(double deltaYaw, double deltaPitch)
{
    const Vec3 dir = subtrair(camera_.at, camera_.eye);
    const double dist = norma(dir);
    if (dist <= 1e-6) return;

    const Vec3 dNorm = escalar(dir, 1.0 / dist);
    double yaw = std::atan2(dNorm.x, dNorm.z);
    double pitch = std::asin(std::clamp(dNorm.y, -1.0, 1.0));

    constexpr double limitePitch = 1.535;
    yaw += deltaYaw;
    pitch = std::clamp(pitch + deltaPitch, -limitePitch, limitePitch);

    const double cosPitch = std::cos(pitch);
    const Vec3 novaDir{
        std::sin(yaw) * cosPitch,
        std::sin(pitch),
        std::cos(yaw) * cosPitch
    };

    const Vec3 mundoUp{0.0, 1.0, 0.0};
    const Vec3 direita = normalizar(produtoVetorial(novaDir, mundoUp));
    const Vec3 novoUp = normalizar(produtoVetorial(direita, novaDir));

    camera_.at = somar(camera_.eye, escalar(novaDir, dist));
    camera_.upPoint = somar(camera_.eye, novoUp);

    limparEstilosErro();
    sincronizarFormularioCamera();
    renderizarAgora();
}

void JanelaPrincipal::aplicarZoom(bool aproximar)
{
    const double cx = (camera_.xmin + camera_.xmax) * 0.5;
    const double cy = (camera_.ymin + camera_.ymax) * 0.5;
    double hx = (camera_.xmax - camera_.xmin) * 0.5;
    double hy = (camera_.ymax - camera_.ymin) * 0.5;

    constexpr double fator = 0.8;
    if (aproximar) {
        hx *= fator;
        hy *= fator;
    } else {
        hx /= fator;
        hy /= fator;
    }

    if (hx <= 1e-5 || hy <= 1e-5 || hx > 100.0 || hy > 100.0) {
        return;
    }

    camera_.xmin = cx - hx;
    camera_.xmax = cx + hx;
    camera_.ymin = cy - hy;
    camera_.ymax = cy + hy;

    limparEstilosErro();
    sincronizarFormularioCamera();
    labelStatusCamera_->setText(aproximar ? "Zoom In aplicado (janela reduzida)." : "Zoom Out aplicado (janela ampliada).");
    renderizarAgora();
}

void JanelaPrincipal::alterarProjecao(int indice)
{
    if (atualizandoCampos_ || indice < 0) return;

    const auto proj = static_cast<Projecao>(comboProjecao_->itemData(indice).toInt());
    camera_.projecao = proj;

    if (proj == Projecao::Obliqua && camera_.direcaoObliqua.z >= 0.0) {
        camera_.direcaoObliqua = {0.5, -0.5, -1.0};
    }

    sincronizarFormularioCamera();
    renderizarAgora();
}

void JanelaPrincipal::limparEstilosErro()
{
    const QString normal = "";
    for (int i = 0; i < 3; ++i) {
        spinEye_[i]->setStyleSheet(normal);
        spinAt_[i]->setStyleSheet(normal);
        spinUp_[i]->setStyleSheet(normal);
        spinObliqua_[i]->setStyleSheet(normal);
    }
    spinD_->setStyleSheet(normal);
    spinXmin_->setStyleSheet(normal);
    spinXmax_->setStyleSheet(normal);
    spinYmin_->setStyleSheet(normal);
    spinYmax_->setStyleSheet(normal);
}

void JanelaPrincipal::aplicarCameraDoFormulario()
{
    limparEstilosErro();
    const QString erroEstilo = "border: 1px solid #e05252; background-color: #3a1d1d;";

    Camera candidata = camera_;
    candidata.eye = {spinEye_[0]->value(), spinEye_[1]->value(), spinEye_[2]->value()};
    candidata.at = {spinAt_[0]->value(), spinAt_[1]->value(), spinAt_[2]->value()};
    candidata.upPoint = {spinUp_[0]->value(), spinUp_[1]->value(), spinUp_[2]->value()};
    candidata.d = spinD_->value();
    candidata.xmin = spinXmin_->value();
    candidata.xmax = spinXmax_->value();
    candidata.ymin = spinYmin_->value();
    candidata.ymax = spinYmax_->value();
    candidata.projecao = static_cast<Projecao>(comboProjecao_->currentData().toInt());
    candidata.direcaoObliqua = {spinObliqua_[0]->value(), spinObliqua_[1]->value(), spinObliqua_[2]->value()};

    const Vec3 visada = subtrair(candidata.at, candidata.eye);
    if (norma(visada) <= 1e-6) {
        for (int i = 0; i < 3; ++i) {
            spinEye_[i]->setStyleSheet(erroEstilo);
            spinAt_[i]->setStyleSheet(erroEstilo);
        }
        labelStatusCamera_->setText("Erro: Eye e At não podem coincidir.");
        return;
    }

    const Vec3 upVec = subtrair(candidata.upPoint, candidata.eye);
    if (norma(produtoVetorial(upVec, visada)) <= 1e-6) {
        for (int i = 0; i < 3; ++i) {
            spinUp_[i]->setStyleSheet(erroEstilo);
        }
        labelStatusCamera_->setText("Erro: Up point colinear com a direção de visada.");
        return;
    }

    if (candidata.d <= 1e-6) {
        spinD_->setStyleSheet(erroEstilo);
        labelStatusCamera_->setText("Erro: Distância focal (d) deve ser positiva.");
        return;
    }

    if (candidata.xmin >= candidata.xmax) {
        spinXmin_->setStyleSheet(erroEstilo);
        spinXmax_->setStyleSheet(erroEstilo);
        labelStatusCamera_->setText("Erro: xmin deve ser menor que xmax.");
        return;
    }

    if (candidata.ymin >= candidata.ymax) {
        spinYmin_->setStyleSheet(erroEstilo);
        spinYmax_->setStyleSheet(erroEstilo);
        labelStatusCamera_->setText("Erro: ymin deve ser menor que ymax.");
        return;
    }

    if (candidata.projecao == Projecao::Obliqua && candidata.direcaoObliqua.z >= -1e-6) {
        spinObliqua_[2]->setStyleSheet(erroEstilo);
        labelStatusCamera_->setText("Erro: Na oblíqua, a componente Z deve ser negativa.");
        return;
    }

    camera_ = candidata;
    labelStatusCamera_->setText("Câmera aplicada com sucesso.");
    renderizarAgora();
}

void JanelaPrincipal::sincronizarFormularioCamera()
{
    atualizandoCampos_ = true;

    const int idxProj = comboProjecao_->findData(static_cast<int>(camera_.projecao));
    if (idxProj >= 0) {
        comboProjecao_->setCurrentIndex(idxProj);
    }

    const bool ehObliqua = (camera_.projecao == Projecao::Obliqua);
    spinObliqua_[0]->setValue(camera_.direcaoObliqua.x);
    spinObliqua_[1]->setValue(camera_.direcaoObliqua.y);
    spinObliqua_[2]->setValue(camera_.direcaoObliqua.z);
    for (int i = 0; i < 3; ++i) {
        spinObliqua_[i]->setEnabled(ehObliqua);
    }

    spinEye_[0]->setValue(camera_.eye.x);
    spinEye_[1]->setValue(camera_.eye.y);
    spinEye_[2]->setValue(camera_.eye.z);

    spinAt_[0]->setValue(camera_.at.x);
    spinAt_[1]->setValue(camera_.at.y);
    spinAt_[2]->setValue(camera_.at.z);

    spinUp_[0]->setValue(camera_.upPoint.x);
    spinUp_[1]->setValue(camera_.upPoint.y);
    spinUp_[2]->setValue(camera_.upPoint.z);

    spinD_->setValue(camera_.d);
    spinXmin_->setValue(camera_.xmin);
    spinXmax_->setValue(camera_.xmax);
    spinYmin_->setValue(camera_.ymin);
    spinYmax_->setValue(camera_.ymax);

    atualizandoCampos_ = false;
}

std::unique_ptr<QWidget> criarJanela()
{
    return std::make_unique<JanelaPrincipal>();
}

} // namespace ru