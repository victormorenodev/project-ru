#include "janela.hpp"

#include <QApplication>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMessageBox>
#include <QMetaObject>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <exception>
#include <QFile>
#include <QTextStream>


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
    constexpr double passo = 0.25;
    constexpr double passoGiro = 0.08;

    if (aoGirarCamera_) {
        switch (event->key()) {
        case Qt::Key_Left:
            aoGirarCamera_(passoGiro, 0.0);
            return;
        case Qt::Key_Right:
            aoGirarCamera_(-passoGiro, 0.0);
            return;
        case Qt::Key_Up:
            aoGirarCamera_(0.0, passoGiro);
            return;
        case Qt::Key_Down:
            aoGirarCamera_(0.0, -passoGiro);
            return;
        default:
            break;
        }
    }

    if (event->key() == Qt::Key_P) {
        if (aoPlanificarCamera_) {
            aoPlanificarCamera_();
        }
        return;
    }

    if (!aoMoverCamera_) {
        QWidget::keyPressEvent(event);
        return;
    }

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
    resize(1220, 780);

    construirMapaObjetos();

    auto* layoutPrincipal = new QHBoxLayout(this);
    layoutPrincipal->setContentsMargins(8, 8, 8, 8);
    layoutPrincipal->setSpacing(10);

    canvas_ = new CanvasRender(this);
    canvas_->definirAoSelecionarObjeto([this](IdObjeto id) { tratarPick(id); });
    canvas_->definirAoMoverCamera([this](const Vec3& delta) { transladarCamera(delta); });
    canvas_->definirAoGirarCamera([this](double yaw, double pitch) { rotacionarCamera(yaw, pitch); });
    canvas_->definirAoZoom([this](bool aproximar) { aplicarZoom(aproximar); });
    canvas_->definirAoPlanificarCamera([this]() { planificarCamera(); });
    layoutPrincipal->addWidget(canvas_, 1);

    auto* scrollPainel = new QScrollArea(this);
    scrollPainel->setWidgetResizable(true);
    scrollPainel->setFixedWidth(365);
    scrollPainel->setMinimumHeight(200);

    auto* painelConteudo = new QWidget(scrollPainel);
    auto* layoutPainel = new QVBoxLayout(painelConteudo);
    layoutPainel->setAlignment(Qt::AlignTop);
    layoutPainel->setSpacing(10);

    // 1. Grupo Pick e Exportação
    auto* grupoPick = new QGroupBox("Seleção (Pick) e Exportação", painelConteudo);
    auto* layoutPick = new QVBoxLayout(grupoPick);
    labelSelecionado_ = new QLabel("Nenhum (clique na cena)", grupoPick);
    labelSelecionado_->setObjectName("labelSelecionado");
    labelSelecionado_->setWordWrap(true);
    layoutPick->addWidget(labelSelecionado_);

    btnSalvarPng_ = new QPushButton("Salvar PNG (800×600)", grupoPick);
    btnSalvarPng_->setObjectName("btnSalvarPng");
    connect(btnSalvarPng_, &QPushButton::clicked, this, [this]() { acaoSalvarPng(); });
    layoutPick->addWidget(btnSalvarPng_);
    layoutPainel->addWidget(grupoPick);

    // 2. Grupo Vistas Reproduzíveis (Presets)
    auto* grupoPresets = new QGroupBox("Vistas Reproduzíveis", painelConteudo);
    auto* gridPresets = new QGridLayout(grupoPresets);

    btnPreset1Pt_ = new QPushButton("1 Ponto de Fuga", grupoPresets);
    btnPreset1Pt_->setObjectName("btnPreset1Pt");
    btnPreset2Pts_ = new QPushButton("2 Pontos de Fuga", grupoPresets);
    btnPreset2Pts_->setObjectName("btnPreset2Pts");
    btnPreset3Pts_ = new QPushButton("3 Pontos de Fuga", grupoPresets);
    btnPreset3Pts_->setObjectName("btnPreset3Pts");
    btnPresetPlanta_ = new QPushButton("Planta (Ortográfica)", grupoPresets);
    btnPresetPlanta_->setObjectName("btnPresetPlanta");

    btnCarregarTxt_ = new QPushButton("Carregar Cenário (.txt)", grupoPresets);
    btnCarregarTxt_->setObjectName("btnCarregarTxt");
    connect(btnCarregarTxt_, &QPushButton::clicked, this, [this]() { acaoCarregarTxt(); });

    btnSalvarTxt_ = new QPushButton("Salvar Cenário (.txt)", grupoPresets);
    btnSalvarTxt_->setObjectName("btnSalvarTxt");
    connect(btnSalvarTxt_, &QPushButton::clicked, this, [this]() { acaoSalvarTxt(); });

    gridPresets->addWidget(btnCarregarTxt_, 2, 0);
    gridPresets->addWidget(btnSalvarTxt_, 2, 1);

    connect(btnPreset1Pt_, &QPushButton::clicked, this, [this]() { aplicarPreset(VistaPreset::UmPontoFuga); });
    connect(btnPreset2Pts_, &QPushButton::clicked, this, [this]() { aplicarPreset(VistaPreset::DoisPontosFuga); });
    connect(btnPreset3Pts_, &QPushButton::clicked, this, [this]() { aplicarPreset(VistaPreset::TresPontosFuga); });
    connect(btnPresetPlanta_, &QPushButton::clicked, this, [this]() { aplicarPreset(VistaPreset::PlantaOrtografica); });

    gridPresets->addWidget(btnPreset1Pt_, 0, 0);
    gridPresets->addWidget(btnPreset2Pts_, 0, 1);
    gridPresets->addWidget(btnPreset3Pts_, 1, 0);
    gridPresets->addWidget(btnPresetPlanta_, 1, 1);
    layoutPainel->addWidget(grupoPresets);

    // 3. Grupo Iluminação
    auto* grupoLuzes = new QGroupBox("Fontes Luminosas", painelConteudo);
    auto* gridLuzes = new QGridLayout(grupoLuzes);

    chkLuzAmbiente_ = new QCheckBox("Ambiente", grupoLuzes);
    chkLuzAmbiente_->setObjectName("chkLuzAmbiente");
    chkLuzAmbiente_->setChecked(opcoes_.ambiente);

    chkLuzPontual_ = new QCheckBox("Pontual", grupoLuzes);
    chkLuzPontual_->setObjectName("chkLuzPontual");
    chkLuzPontual_->setChecked(opcoes_.pontual);

    chkLuzDirecional_ = new QCheckBox("Direcional", grupoLuzes);
    chkLuzDirecional_->setObjectName("chkLuzDirecional");
    chkLuzDirecional_->setChecked(opcoes_.direcional);

    chkLuzSpot_ = new QCheckBox("Spot", grupoLuzes);
    chkLuzSpot_->setObjectName("chkLuzSpot");
    chkLuzSpot_->setChecked(opcoes_.spot);

    auto conectarLuz = [this](QCheckBox* chk) {
        connect(chk, &QCheckBox::toggled, this, [this](bool) { atualizarOpcoesLuz(); });
    };
    conectarLuz(chkLuzAmbiente_);
    conectarLuz(chkLuzPontual_);
    conectarLuz(chkLuzDirecional_);
    conectarLuz(chkLuzSpot_);

    gridLuzes->addWidget(chkLuzAmbiente_, 0, 0);
    gridLuzes->addWidget(chkLuzPontual_, 0, 1);
    gridLuzes->addWidget(chkLuzDirecional_, 1, 0);
    gridLuzes->addWidget(chkLuzSpot_, 1, 1);
    layoutPainel->addWidget(grupoLuzes);

    // 4. Grupo Projeção e Zoom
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

    // 5. Grupo Câmera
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

    worker_ = std::thread(&JanelaPrincipal::loopWorker, this);
    agendarRender();
}

JanelaPrincipal::~JanelaPrincipal()
{
    encerrarWorker();
}

void JanelaPrincipal::closeEvent(QCloseEvent* event)
{
    encerrarWorker();
    QWidget::closeEvent(event);
}

void JanelaPrincipal::encerrarWorker()
{
    {
        std::lock_guard<std::mutex> lock(mutexRender_);
        if (encerrando_ && !worker_.joinable()) {
            return;
        }
        encerrando_ = true;
        pedidoPendente_.reset();
    }
    cvRender_.notify_all();
    if (worker_.joinable()) {
        worker_.join();
    }
}

bool JanelaPrincipal::renderEmAndamento() const
{
    std::lock_guard<std::mutex> lock(mutexRender_);
    return renderizando_ || pedidoPendente_.has_value();
}

void JanelaPrincipal::agendarRender()
{
    {
        std::lock_guard<std::mutex> lock(mutexRender_);
        if (encerrando_) return;
        ++revisaoAtual_;
        pedidoPendente_ = PedidoRender{revisaoAtual_, camera_, opcoes_};
    }
    cvRender_.notify_one();
}

void JanelaPrincipal::loopWorker()
{
    while (true) {
        PedidoRender pedido;
        {
            std::unique_lock<std::mutex> lock(mutexRender_);
            cvRender_.wait(lock, [this]() {
                return encerrando_ || pedidoPendente_.has_value();
            });

            if (encerrando_) {
                return;
            }

            pedido = std::move(*pedidoPendente_);
            pedidoPendente_.reset();
            renderizando_ = true;
        }

        Quadro quadro;
        std::string erroMsg;
        try {
            quadro = renderizar(cena_, pedido.camera, pedido.opcoes);
        } catch (const std::exception& ex) {
            erroMsg = ex.what();
        } catch (...) {
            erroMsg = "Erro desconhecido durante a renderização.";
        }

        bool descartarEntrega = false;
        {
            std::lock_guard<std::mutex> lock(mutexRender_);
            renderizando_ = false;
            descartarEntrega = encerrando_ || (pedido.revisao != revisaoAtual_);
        }

        if (descartarEntrega) {
            continue;
        }

        const std::uint64_t rev = pedido.revisao;
        QMetaObject::invokeMethod(
            this,
            [this, rev, q = std::move(quadro), err = std::move(erroMsg)]() mutable {
                {
                    std::lock_guard<std::mutex> lock(mutexRender_);
                    if (encerrando_ || rev != revisaoAtual_) {
                        return;
                    }
                }
                revisaoPublicada_ = rev;
                if (!err.empty()) {
                    labelStatusCamera_->setText(
                        QString("Erro no motor: %1").arg(QString::fromStdString(err)));
                } else {
                    canvas_->definirQuadro(q);
                }
            },
            Qt::QueuedConnection);
    }
}

void JanelaPrincipal::construirMapaObjetos()
{
    nomesObjetos_.clear();
    nomesObjetos_[fundo] = "Fundo";
    for (const auto& obj : cena_.objetos) {
        nomesObjetos_[obj.id] = obj.nome;
    }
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
    agendarRender();
}

void JanelaPrincipal::rotacionarCamera(double deltaYaw, double deltaPitch)
{
    const Vec3 dir = subtrair(camera_.at, camera_.eye);
    const double dist = norma(dir);
    if (dist <= 1e-6) return;

    const Vec3 dNorm = escalar(dir, 1.0 / dist);
    Vec3 upAtual = normalizar(subtrair(camera_.upPoint, camera_.eye));
    if (norma(upAtual) <= 1e-6) {
        upAtual = {0.0, 1.0, 0.0};
    }

    // 1. Eixo direito ortogonal à visada e ao Up atual (nunca inverte na vista de planta)
    Vec3 direita = produtoVetorial(dNorm, upAtual);
    if (norma(direita) <= 1e-6) {
        direita = {1.0, 0.0, 0.0};
    } else {
        direita = normalizar(direita);
    }
    const Vec3 upOrtho = normalizar(produtoVetorial(direita, dNorm));

    // 2. Rotação de Rodrigues em torno de um eixo unitário arbitrário
    auto rotacionarEixo = [](const Vec3& v, const Vec3& k, double angulo) -> Vec3 {
        const double c = std::cos(angulo);
        const double s = std::sin(angulo);
        const Vec3 kxv = produtoVetorial(k, v);
        const double kdotv = produtoEscalar(k, v);
        return somar(
            somar(escalar(v, c), escalar(kxv, s)),
            escalar(k, kdotv * (1.0 - c)));
    };

    // 3. Yaw em torno do eixo vertical global (0, 1, 0) e Pitch em torno do eixo direito local
    const Vec3 mundoUp{0.0, 1.0, 0.0};
    Vec3 novaDir = normalizar(rotacionarEixo(dNorm, mundoUp, deltaYaw));
    Vec3 novoUp = normalizar(rotacionarEixo(upOrtho, mundoUp, deltaYaw));

    const Vec3 novaDireita = normalizar(produtoVetorial(novaDir, novoUp));
    novaDir = normalizar(rotacionarEixo(novaDir, novaDireita, deltaPitch));
    novoUp = normalizar(produtoVetorial(novaDireita, novaDir));

    camera_.at = somar(camera_.eye, escalar(novaDir, dist));
    camera_.upPoint = somar(camera_.eye, novoUp);

    limparEstilosErro();
    sincronizarFormularioCamera();
    agendarRender();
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
    agendarRender();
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
    agendarRender();
}

void JanelaPrincipal::aplicarPreset(VistaPreset preset)
{
    Camera nova = camera_;
    nova.d = 1.0;

    switch (preset) {
    case VistaPreset::UmPontoFuga:
        nova.eye = {5.9, 1.8, 8.0};
        nova.at = {5.9, 1.8, 2.0};
        nova.upPoint = {5.9, 2.8, 8.0};
        nova.xmin = -0.8;
        nova.xmax = 0.8;
        nova.ymin = -0.6;
        nova.ymax = 0.6;
        nova.projecao = Projecao::Perspectiva;
        labelStatusCamera_->setText("Preset aplicado: Perspectiva 1 ponto de fuga.");
        break;

    case VistaPreset::DoisPontosFuga:
        nova.eye = {11.4, 1.8, 7.8};
        nova.at = {6.0, 1.8, 3.2};
        nova.upPoint = {11.4, 2.8, 7.8};
        nova.xmin = -0.8;
        nova.xmax = 0.8;
        nova.ymin = -0.6;
        nova.ymax = 0.6;
        nova.projecao = Projecao::Perspectiva;
        labelStatusCamera_->setText("Preset aplicado: Perspectiva 2 pontos de fuga.");
        break;

    case VistaPreset::TresPontosFuga:
        nova.eye = {11.4, 2.9, 7.8};
        nova.at = {6.0, 0.8, 3.2};
        nova.upPoint = {11.4, 3.9, 7.8};
        nova.xmin = -0.8;
        nova.xmax = 0.8;
        nova.ymin = -0.6;
        nova.ymax = 0.6;
        nova.projecao = Projecao::Perspectiva;
        labelStatusCamera_->setText("Preset aplicado: Perspectiva 3 pontos de fuga.");
        break;

    case VistaPreset::PlantaOrtografica:
        nova.eye = {8.35, 13.0, 4.75};
        nova.at = {8.35, 0.2, 4.75};
        nova.upPoint = {8.35, 13.0, 3.75};
        nova.xmin = -8.0;
        nova.xmax = 8.0;
        nova.ymin = -6.0;
        nova.ymax = 6.0;
        nova.projecao = Projecao::Ortografica;
        labelStatusCamera_->setText("Preset aplicado: Planta ortográfica superior.");
        break;
    }

    camera_ = nova;
    limparEstilosErro();
    sincronizarFormularioCamera();
    agendarRender();
}

void JanelaPrincipal::atualizarOpcoesLuz()
{
    opcoes_.ambiente = chkLuzAmbiente_->isChecked();
    opcoes_.pontual = chkLuzPontual_->isChecked();
    opcoes_.direcional = chkLuzDirecional_->isChecked();
    opcoes_.spot = chkLuzSpot_->isChecked();
    agendarRender();
}

bool JanelaPrincipal::salvarPng(const QString& caminho, bool exibirAlertaErro)
{
    const QImage& img = canvas_->imagemAtual();
    if (caminho.isEmpty() || img.isNull() || !img.save(caminho, "PNG")) {
        if (exibirAlertaErro) {
            QMessageBox::warning(
                this,
                "Erro ao salvar PNG",
                QString("Não foi possível gravar a imagem em:\n%1").arg(caminho));
        }
        return false;
    }
    return true;
}

void JanelaPrincipal::acaoSalvarPng()
{
    const QString caminho = QFileDialog::getSaveFileName(
        this,
        "Salvar quadro renderizado",
        "ru_natal.png",
        "Imagens PNG (*.png)");

    if (caminho.isEmpty()) return;

    if (salvarPng(caminho, true)) {
        labelStatusCamera_->setText(QString("PNG salvo em: %1").arg(caminho));
    }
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
    agendarRender();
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

void CanvasRender::definirAoPlanificarCamera(std::function<void()> callback)
{
    aoPlanificarCamera_ = std::move(callback);
}

void JanelaPrincipal::planificarCamera()
{
    const Vec3 visada = subtrair(camera_.at, camera_.eye);
    const double dist = norma(visada);
    if (dist <= 1e-6) return;

    Vec3 frenteXZ{visada.x, 0.0, visada.z};
    if (norma(frenteXZ) <= 1e-6) {
        frenteXZ = {0.0, 0.0, -1.0};
    } else {
        frenteXZ = normalizar(frenteXZ);
    }

    camera_.at = somar(camera_.eye, escalar(frenteXZ, dist));
    camera_.upPoint = somar(camera_.eye, {0.0, 1.0, 0.0});

    limparEstilosErro();
    sincronizarFormularioCamera();
    labelStatusCamera_->setText("Visão planificada (pitch zerado no horizonte).");
    agendarRender();
}

bool JanelaPrincipal::carregarCenarioTxt(const QString& caminho, bool exibirAlertaErro)
{
    QFile arquivo(caminho);
    if (caminho.isEmpty() || !arquivo.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (exibirAlertaErro) {
            QMessageBox::warning(this, "Erro ao abrir cenário",
                                 QString("Não foi possível abrir o arquivo:\n%1").arg(caminho));
        }
        return false;
    }

    auto parseVec3 = [](const QString& txt, Vec3& out) -> bool {
        const QStringList partes = txt.split(',', Qt::SkipEmptyParts);
        if (partes.size() != 3) return false;
        bool okX = false, okY = false, okZ = false;
        const double x = partes[0].trimmed().toDouble(&okX);
        const double y = partes[1].trimmed().toDouble(&okY);
        const double z = partes[2].trimmed().toDouble(&okZ);
        if (!okX || !okY || !okZ) return false;
        out = {x, y, z};
        return true;
    };

    Camera candidata = camera_;
    QTextStream in(&arquivo);
    int numeroLinha = 0;

    while (!in.atEnd()) {
        ++numeroLinha;
        const QString linha = in.readLine().trimmed();
        if (linha.isEmpty() || linha.startsWith('#') || linha.startsWith("//")) {
            continue;
        }

        const int sep = linha.indexOf(':');
        if (sep <= 0) {
            if (exibirAlertaErro) {
                QMessageBox::warning(this, "Formato inválido",
                                     QString("Linha %1 inválida (esperado chave: valor).").arg(numeroLinha));
            }
            return false;
        }

        const QString chave = linha.left(sep).trimmed().toLower();
        const QString valor = linha.mid(sep + 1).trimmed();
        bool ok = true;

        if (chave == "projecao") {
            const QString p = valor.toLower();
            if (p.startsWith("persp")) {
                candidata.projecao = Projecao::Perspectiva;
            } else if (p.startsWith("ortog")) {
                candidata.projecao = Projecao::Ortografica;
            } else if (p.startsWith("obliq")) {
                candidata.projecao = Projecao::Obliqua;
            } else {
                ok = false;
            }
        } else if (chave == "eye") {
            ok = parseVec3(valor, candidata.eye);
        } else if (chave == "at") {
            ok = parseVec3(valor, candidata.at);
        } else if (chave == "up") {
            ok = parseVec3(valor, candidata.upPoint);
        } else if (chave == "obliqua") {
            ok = parseVec3(valor, candidata.direcaoObliqua);
        } else if (chave == "d") {
            candidata.d = valor.toDouble(&ok);
        } else if (chave == "xmin") {
            candidata.xmin = valor.toDouble(&ok);
        } else if (chave == "xmax") {
            candidata.xmax = valor.toDouble(&ok);
        } else if (chave == "ymin") {
            candidata.ymin = valor.toDouble(&ok);
        } else if (chave == "ymax") {
            candidata.ymax = valor.toDouble(&ok);
        }

        if (!ok) {
            if (exibirAlertaErro) {
                QMessageBox::warning(this, "Valor inválido no cenário",
                                     QString("Erro ao interpretar '%1' na linha %2.").arg(chave).arg(numeroLinha));
            }
            return false;
        }
    }

    // Valida usando a própria lógica do formulário
    camera_ = candidata;
    sincronizarFormularioCamera();
    aplicarCameraDoFormulario();
    labelStatusCamera_->setText(QString("Cenário carregado: %1").arg(arquivo.fileName()));
    return true;
}

void JanelaPrincipal::acaoCarregarTxt()
{
    const QString caminho = QFileDialog::getOpenFileName(
        this,
        "Carregar cenário de câmera",
        "assets",
        "Arquivos de Texto (*.txt);;Todos os arquivos (*)");

    if (!caminho.isEmpty()) {
        carregarCenarioTxt(caminho, true);
    }
}

bool JanelaPrincipal::salvarCenarioTxt(const QString& caminho, bool exibirAlertaErro)
{
    QFile arquivo(caminho);
    if (caminho.isEmpty() || !arquivo.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (exibirAlertaErro) {
            QMessageBox::warning(
                this,
                "Erro ao salvar cenário",
                QString("Não foi possível gravar o arquivo em:\n%1").arg(caminho));
        }
        return false;
    }

    QString nomeProjecao = "Perspectiva";
    if (camera_.projecao == Projecao::Ortografica) {
        nomeProjecao = "Ortografica";
    } else if (camera_.projecao == Projecao::Obliqua) {
        nomeProjecao = "Obliqua";
    }

    QTextStream out(&arquivo);
    out << "# Cenario salvo pelo RU de Natal\n";
    out << "projecao: " << nomeProjecao << "\n";
    if (camera_.projecao == Projecao::Obliqua) {
        out << "obliqua: "
            << QString::number(camera_.direcaoObliqua.x, 'f', 3) << ", "
            << QString::number(camera_.direcaoObliqua.y, 'f', 3) << ", "
            << QString::number(camera_.direcaoObliqua.z, 'f', 3) << "\n";
    }
    out << "eye: "
        << QString::number(camera_.eye.x, 'f', 3) << ", "
        << QString::number(camera_.eye.y, 'f', 3) << ", "
        << QString::number(camera_.eye.z, 'f', 3) << "\n";
    out << "at: "
        << QString::number(camera_.at.x, 'f', 3) << ", "
        << QString::number(camera_.at.y, 'f', 3) << ", "
        << QString::number(camera_.at.z, 'f', 3) << "\n";
    out << "up: "
        << QString::number(camera_.upPoint.x, 'f', 3) << ", "
        << QString::number(camera_.upPoint.y, 'f', 3) << ", "
        << QString::number(camera_.upPoint.z, 'f', 3) << "\n";
    out << "d: " << QString::number(camera_.d, 'f', 3) << "\n";
    out << "xmin: " << QString::number(camera_.xmin, 'f', 3) << "\n";
    out << "xmax: " << QString::number(camera_.xmax, 'f', 3) << "\n";
    out << "ymin: " << QString::number(camera_.ymin, 'f', 3) << "\n";
    out << "ymax: " << QString::number(camera_.ymax, 'f', 3) << "\n";

    arquivo.close();
    return true;
}

void JanelaPrincipal::acaoSalvarTxt()
{
    QDir().mkpath("assets/cenarios");
    QString caminho = QFileDialog::getSaveFileName(
        this,
        "Salvar cenário de câmera",
        "assets/cenarios/novo_cenario.txt",
        "Arquivos de Texto (*.txt)");

    if (caminho.isEmpty()) return;

    if (!caminho.endsWith(".txt", Qt::CaseInsensitive)) {
        caminho += ".txt";
    }

    if (salvarCenarioTxt(caminho, true)) {
        labelStatusCamera_->setText(QString("Cenário salvo em: %1").arg(caminho));
    }
}

std::unique_ptr<QWidget> criarJanela()
{
    return std::make_unique<JanelaPrincipal>();
}

} // namespace ru