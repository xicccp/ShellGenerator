#include "MainWindow.h"
#include "Renderer.h"
#include "ShellModel.h"

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QSignalBlocker>
#include <cmath>

namespace
{
    constexpr int W_SLIDER_MIN = 50;   // log10(W) = 0.05  -> W ~ 1.12
    constexpr int W_SLIDER_MAX = 5000; // log10(W) = 5.00  -> W = 100000

    float sliderToW(int value)
    {
        return std::pow(10.0f, static_cast<float>(value) / 1000.0f);
    }

    int wToSlider(float W)
    {
        const float clamped = qBound(1.12f, W, 100000.0f);
        return qRound(std::log10(clamped) * 1000.0f);
    }

    QString formatW(float W)
    {
        if (W < 10.0f)
            return QString::number(W, 'f', 2);
        if (W < 100.0f)
            return QString::number(W, 'f', 1);
        return QString::number(qRound(W));
    }
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Shell Generator — Raup Morphospace");
    resize(1180, 790);

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QHBoxLayout* mainLayout = new QHBoxLayout(centralWidget);

    // Renderer
    renderer = new Renderer(centralWidget);
    mainLayout->addWidget(renderer, 1);

    // Control panel
    QWidget* controlPanel = new QWidget(centralWidget);
    controlPanel->setFixedWidth(280);

    QVBoxLayout* controlLayout = new QVBoxLayout(controlPanel);

    QLabel* title = new QLabel("Raup Parameters");
    title->setStyleSheet(
        "font-size: 19px; font-weight: bold;"
    );
    controlLayout->addWidget(title);

    // W parameter (logarithmic scale so bivalves at W = 10^3..10^5 are reachable)
    controlLayout->addWidget(new QLabel("W - Expansion Rate (log)"));
    sliderW = new QSlider(Qt::Horizontal);
    sliderW->setRange(W_SLIDER_MIN, W_SLIDER_MAX);
    sliderW->setValue(wToSlider(2.0f));
    valueW = new QLabel();
    controlLayout->addWidget(sliderW);
    controlLayout->addWidget(valueW);

    // D parameter (Raup r_in / r_out)
    controlLayout->addWidget(new QLabel("D - Axis Distance (r_in / r_out)"));
    sliderD = new QSlider(Qt::Horizontal);
    sliderD->setRange(0, 85);
    sliderD->setValue(4);
    valueD = new QLabel();
    controlLayout->addWidget(sliderD);
    controlLayout->addWidget(valueD);

    // T parameter (dextral > 0, planispiral = 0, sinistral < 0)
    controlLayout->addWidget(new QLabel("T - Translation Rate"));
    sliderT = new QSlider(Qt::Horizontal);
    sliderT->setRange(-450, 450);
    sliderT->setValue(115);
    valueT = new QLabel();
    controlLayout->addWidget(sliderT);
    controlLayout->addWidget(valueT);

    // S parameter (generating curve aspect ratio: height / width)
    controlLayout->addWidget(new QLabel("S - Aperture Shape (b / a)"));
    sliderS = new QSlider(Qt::Horizontal);
    sliderS->setRange(30, 250);
    sliderS->setValue(105);
    valueS = new QLabel();
    controlLayout->addWidget(sliderS);
    controlLayout->addWidget(valueS);

    // Optional paired bivalve mirror
    checkBivalve = new QCheckBox("Bivalve (2 valves)");
    controlLayout->addSpacing(6);
    controlLayout->addWidget(checkBivalve);

    // Standard morphospace presets
    controlLayout->addSpacing(12);
    QLabel* presetsLabel = new QLabel("Presets");
    presetsLabel->setStyleSheet("font-size: 15px; font-weight: bold;");
    controlLayout->addWidget(presetsLabel);

    QGridLayout* presetGrid = new QGridLayout();
    struct PresetDef
    {
        const char* name;
        ShellParameters params;
    };

    const PresetDef presets[] = {
        {"Nautilus",   {3.2f,     0.02f, 0.0f,  1.25f, false}},
        {"Ammonite",   {1.85f,    0.32f, 0.0f,  1.15f, false}},
        {"Snail",      {2.0f,     0.04f, 1.15f, 1.05f, false}},
        {"Turritella", {1.32f,    0.04f, 3.80f, 1.00f, false}},
        {"Conus",      {1.42f,    0.01f, 2.00f, 2.20f, false}},
        {"Abalone",    {12.0f,    0.05f, 0.65f, 0.45f, false}},
        {"Bivalve",    {10000.0f, 0.01f, 0.0f,  0.65f, true}},
        {"Spirula",    {2.2f,     0.52f, 0.0f,  1.00f, false}},
    };

    for (int i = 0; i < 8; ++i)
    {
        QPushButton* button = new QPushButton(presets[i].name);
        const ShellParameters params = presets[i].params;
        connect(button, &QPushButton::clicked, this, [this, params]()
        {
            applyPreset(params);
        });
        presetGrid->addWidget(button, i / 2, i % 2);
    }

    controlLayout->addLayout(presetGrid);

    // Background & texture controls
    controlLayout->addSpacing(12);
    QLabel* appearanceLabel = new QLabel("Appearance");
    appearanceLabel->setStyleSheet("font-size: 15px; font-weight: bold;");
    controlLayout->addWidget(appearanceLabel);

    QGridLayout* appearanceGrid = new QGridLayout();
    const QString imageFilter = "Images (*.png *.jpg *.jpeg *.webp *.bmp)";

    QPushButton* bgButton = new QPushButton("Background...");
    QPushButton* extButton = new QPushButton("Exterior Tex...");
    QPushButton* intButton = new QPushButton("Interior Tex...");
    QPushButton* resetButton = new QPushButton("Reset");

    connect(bgButton, &QPushButton::clicked, this, [this, imageFilter]()
    {
        const QString file = QFileDialog::getOpenFileName(
            this, "Select Background Image", QString(), imageFilter
        );
        if (!file.isEmpty())
            renderer->setBackgroundImage(file);
    });

    connect(extButton, &QPushButton::clicked, this, [this, imageFilter]()
    {
        const QString file = QFileDialog::getOpenFileName(
            this, "Select Exterior Texture", QString(), imageFilter
        );
        if (!file.isEmpty())
            renderer->setExteriorTexture(file);
    });

    connect(intButton, &QPushButton::clicked, this, [this, imageFilter]()
    {
        const QString file = QFileDialog::getOpenFileName(
            this, "Select Interior Texture", QString(), imageFilter
        );
        if (!file.isEmpty())
            renderer->setInteriorTexture(file);
    });

    connect(resetButton, &QPushButton::clicked, this, [this]()
    {
        renderer->resetTextures();
    });

    appearanceGrid->addWidget(bgButton, 0, 0);
    appearanceGrid->addWidget(resetButton, 0, 1);
    appearanceGrid->addWidget(extButton, 1, 0);
    appearanceGrid->addWidget(intButton, 1, 1);

    controlLayout->addLayout(appearanceGrid);

    // View & rotation controls
    controlLayout->addSpacing(10);
    QLabel* viewLabel = new QLabel("View / Rotation");
    viewLabel->setStyleSheet("font-size: 15px; font-weight: bold;");
    controlLayout->addWidget(viewLabel);

    QGridLayout* viewGrid = new QGridLayout();
    QPushButton* flipXButton = new QPushButton("Flip 180°");
    QPushButton* flipYButton = new QPushButton("Turn 180°");
    QPushButton* rollButton = new QPushButton("Roll 90°");
    QPushButton* resetViewButton = new QPushButton("Reset View");

    connect(flipXButton, &QPushButton::clicked, renderer, &Renderer::flipViewX);
    connect(flipYButton, &QPushButton::clicked, renderer, &Renderer::flipViewY);
    connect(rollButton, &QPushButton::clicked, this, [this]()
    {
        renderer->rollView(90.0f);
    });
    connect(resetViewButton, &QPushButton::clicked, renderer, &Renderer::resetView);

    viewGrid->addWidget(flipXButton, 0, 0);
    viewGrid->addWidget(flipYButton, 0, 1);
    viewGrid->addWidget(rollButton, 1, 0);
    viewGrid->addWidget(resetViewButton, 1, 1);
    controlLayout->addLayout(viewGrid);

    QLabel* controlsHint = new QLabel("L-drag: free 3D rotate  •  R-drag / Shift: roll\nScroll: zoom  •  Double-click: reset");
    controlsHint->setStyleSheet("font-size: 11px; color: #8c96a4;");
    controlLayout->addWidget(controlsHint);

    controlLayout->addStretch();

    mainLayout->addWidget(controlPanel);

    // Connect controls
    connect(sliderW, &QSlider::valueChanged, this, &MainWindow::updateParameters);
    connect(sliderD, &QSlider::valueChanged, this, &MainWindow::updateParameters);
    connect(sliderT, &QSlider::valueChanged, this, &MainWindow::updateParameters);
    connect(sliderS, &QSlider::valueChanged, this, &MainWindow::updateParameters);
    connect(checkBivalve, &QCheckBox::toggled, this, &MainWindow::updateParameters);

    updateParameters();
}

void MainWindow::applyPreset(const ShellParameters& parameters)
{
    {
        QSignalBlocker bW(sliderW);
        QSignalBlocker bD(sliderD);
        QSignalBlocker bT(sliderT);
        QSignalBlocker bS(sliderS);
        QSignalBlocker bBiv(checkBivalve);

        sliderW->setValue(wToSlider(parameters.W));
        sliderD->setValue(qRound(parameters.D * 100.0f));
        sliderT->setValue(qRound(parameters.T * 100.0f));
        sliderS->setValue(qRound(parameters.S * 100.0f));
        checkBivalve->setChecked(parameters.bivalvePair);
    }

    updateParameters();
}

void MainWindow::updateParameters()
{
    ShellParameters parameters;

    parameters.W = sliderToW(sliderW->value());
    parameters.D = sliderD->value() / 100.0f;
    parameters.T = sliderT->value() / 100.0f;
    parameters.S = sliderS->value() / 100.0f;
    parameters.bivalvePair = checkBivalve->isChecked();

    valueW->setText(formatW(parameters.W));
    valueD->setText(QString::number(parameters.D, 'f', 2));
    valueT->setText(QString::number(parameters.T, 'f', 2));
    valueS->setText(QString::number(parameters.S, 'f', 2));

    renderer->updateShell(parameters);
}
