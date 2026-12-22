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

    // W parameter
    controlLayout->addWidget(new QLabel("W - Expansion Rate (log)"));

    sliderW = new QSlider(Qt::Horizontal);
    sliderW->setRange(W_SLIDER_MIN, W_SLIDER_MAX);
    sliderW->setValue(wToSlider(2.0f));

    spinW = new QDoubleSpinBox();
    spinW->setRange(1.12, 100000.0);
    spinW->setDecimals(2);
    spinW->setSingleStep(0.1);
    spinW->setValue(2.0);

    QHBoxLayout* wLayout = new QHBoxLayout();
    wLayout->addWidget(sliderW, 1);
    wLayout->addWidget(spinW);
    controlLayout->addLayout(wLayout);


    // D parameter
    controlLayout->addWidget(new QLabel("D - Axis Distance (r_in / r_out)"));

    sliderD = new QSlider(Qt::Horizontal);
    sliderD->setRange(0, 85);
    sliderD->setValue(4);

    spinD = new QDoubleSpinBox();
    spinD->setRange(0.0, 0.85);
    spinD->setDecimals(2);
    spinD->setSingleStep(0.01);
    spinD->setValue(0.04);

    QHBoxLayout* dLayout = new QHBoxLayout();
    dLayout->addWidget(sliderD, 1);
    dLayout->addWidget(spinD);
    controlLayout->addLayout(dLayout);


    // T parameter
    controlLayout->addWidget(new QLabel("T - Translation Rate"));

    sliderT = new QSlider(Qt::Horizontal);
    sliderT->setRange(-450, 450);
    sliderT->setValue(115);

    spinT = new QDoubleSpinBox();
    spinT->setRange(-4.5, 4.5);
    spinT->setDecimals(2);
    spinT->setSingleStep(0.01);
    spinT->setValue(1.15);

    QHBoxLayout* tLayout = new QHBoxLayout();
    tLayout->addWidget(sliderT, 1);
    tLayout->addWidget(spinT);
    controlLayout->addLayout(tLayout);


    // S parameter
    controlLayout->addWidget(new QLabel("S - Aperture Shape (b / a)"));

    sliderS = new QSlider(Qt::Horizontal);
    sliderS->setRange(30, 250);
    sliderS->setValue(105);

    spinS = new QDoubleSpinBox();
    spinS->setRange(0.30, 2.50);
    spinS->setDecimals(2);
    spinS->setSingleStep(0.01);
    spinS->setValue(1.05);

    QHBoxLayout* sLayout = new QHBoxLayout();
    sLayout->addWidget(sliderS, 1);
    sLayout->addWidget(spinS);
    controlLayout->addLayout(sLayout);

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

    // SpinBox -> Slider
    connect(spinW, &QDoubleSpinBox::valueChanged, this, [this](double value)
    {
        sliderW->setValue(wToSlider(static_cast<float>(value)));
    });

    connect(spinD, &QDoubleSpinBox::valueChanged, this, [this](double value)
    {
        sliderD->setValue(qRound(value * 100.0));
    });

    connect(spinT, &QDoubleSpinBox::valueChanged, this, [this](double value)
    {
        sliderT->setValue(qRound(value * 100.0));
    });

    connect(spinS, &QDoubleSpinBox::valueChanged, this, [this](double value)
    {
        sliderS->setValue(qRound(value * 100.0));
    });


    // Slider -> SpinBox
    connect(sliderW, &QSlider::valueChanged, this, [this](int value)
    {
        spinW->setValue(sliderToW(value));
    });

    connect(sliderD, &QSlider::valueChanged, this, [this](int value)
    {
        spinD->setValue(value / 100.0);
    });

    connect(sliderT, &QSlider::valueChanged, this, [this](int value)
    {
        spinT->setValue(value / 100.0);
    });

    connect(sliderS, &QSlider::valueChanged, this, [this](int value)
    {
        spinS->setValue(value / 100.0);
    });

    updateParameters();
}

void MainWindow::applyPreset(const ShellParameters& parameters)
{
    {
        QSignalBlocker bW(sliderW);
        QSignalBlocker bD(sliderD);
        QSignalBlocker bT(sliderT);
        QSignalBlocker bS(sliderS);

        QSignalBlocker sW(spinW);
        QSignalBlocker sD(spinD);
        QSignalBlocker sT(spinT);
        QSignalBlocker sS(spinS);

        QSignalBlocker bBiv(checkBivalve);

        sliderW->setValue(wToSlider(parameters.W));
        sliderD->setValue(qRound(parameters.D * 100.0f));
        sliderT->setValue(qRound(parameters.T * 100.0f));
        sliderS->setValue(qRound(parameters.S * 100.0f));

        spinW->setValue(parameters.W);
        spinD->setValue(parameters.D);
        spinT->setValue(parameters.T);
        spinS->setValue(parameters.S);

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

    renderer->updateShell(parameters);
}
