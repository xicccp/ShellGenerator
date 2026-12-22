#pragma once

#include <QMainWindow>

class Renderer;
class QSlider;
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

    QLabel* valueW;
    QLabel* valueD;
    QLabel* valueT;
    QLabel* valueS;

    QCheckBox* checkBivalve;

    void applyPreset(const ShellParameters& parameters);
    void updateParameters();
};