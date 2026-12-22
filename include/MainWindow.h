#pragma once

#include <QMainWindow>
#include <QSlider>
#include <QDoubleSpinBox>

class Renderer;
class QLabel;
class QCheckBox;
struct ShellParameters;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    Renderer* renderer;

    QSlider* sliderW;
    QSlider* sliderD;
    QSlider* sliderT;
    QSlider* sliderS;

    QDoubleSpinBox* spinW;
    QDoubleSpinBox* spinD;
    QDoubleSpinBox* spinT;
    QDoubleSpinBox* spinS;

    QLabel* valueW;
    QLabel* valueD;
    QLabel* valueT;
    QLabel* valueS;

    QCheckBox* checkBivalve;

    void applyPreset(const ShellParameters& parameters);
    void updateParameters();
};