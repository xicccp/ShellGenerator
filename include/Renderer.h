#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLTexture>
#include <QQuaternion>
#include <QVector3D>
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

    void resetView();
    void flipViewX();
    void flipViewY();
    void rollView(float degrees);

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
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

    QQuaternion modelRotation;
    float cameraDistance = 11.5f;

    void cameraBasis(
        QVector3D& outPosition,
        QVector3D& outForward,
        QVector3D& outRight,
        QVector3D& outUp
    ) const;
    void applyScreenRotation(const QVector3D& axis, float degrees);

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