#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLTexture>
#include <QPoint>
#include <QString>

#include "ShellModel.h"

class Renderer : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit Renderer(QWidget* parent = nullptr);
    ~Renderer();

    void updateShell(const ShellParameters& parameters);

    bool setBackgroundImage(const QString& filePath);
    bool setExteriorTexture(const QString& filePath);
    bool setInteriorTexture(const QString& filePath);
    void resetTextures();

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    ShellParameters shellParameters;
    ShellMesh shellMesh;

    QOpenGLShaderProgram shaderProgram;
    QOpenGLShaderProgram bgShaderProgram;

    QOpenGLBuffer vertexBuffer;
    QOpenGLBuffer indexBuffer;
    QOpenGLVertexArrayObject vertexArray;
    QOpenGLVertexArrayObject bgVertexArray;

    QOpenGLTexture* bgTexture = nullptr;
    QOpenGLTexture* exteriorTexture = nullptr;
    QOpenGLTexture* interiorTexture = nullptr;

    float bgAspect = 16.0f / 9.0f;

    QPoint lastMousePosition;

    float cameraYaw = 150.0f;
    float cameraPitch = 20.0f;
    float cameraDistance = 11.5f;

    void generateShell();
    bool loadShaderProgram(
        QOpenGLShaderProgram& program,
        const QString& vertexPath,
        const QString& fragmentPath
    );
    bool loadTexture(
        QOpenGLTexture*& target,
        const QString& filePath,
        bool repeat,
        float* outAspect = nullptr
    );
    void loadDefaultTextures();
};