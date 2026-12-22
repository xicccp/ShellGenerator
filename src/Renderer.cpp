#include "Renderer.h"

#include <QMatrix4x4>
#include <QVector2D>
#include <QVector3D>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QtMath>
#include <QFile>
#include <QImage>
#include <QDebug>
#include <QCoreApplication>

Renderer::Renderer(QWidget* parent)
    : QOpenGLWidget(parent),
      vertexBuffer(QOpenGLBuffer::VertexBuffer),
      indexBuffer(QOpenGLBuffer::IndexBuffer)
{
    setMinimumSize(600, 500);
}

Renderer::~Renderer()
{
    if (!context())
        return;

    makeCurrent();

    delete bgTexture;
    delete exteriorTexture;
    delete interiorTexture;
    bgTexture = nullptr;
    exteriorTexture = nullptr;
    interiorTexture = nullptr;

    vertexBuffer.destroy();
    indexBuffer.destroy();
    vertexArray.destroy();
    bgVertexArray.destroy();
    shaderProgram.removeAllShaders();
    bgShaderProgram.removeAllShaders();

    doneCurrent();
}

bool Renderer::loadShaderProgram(
    QOpenGLShaderProgram& program,
    const QString& vertexPath,
    const QString& fragmentPath)
{
    QFile vertexFile(vertexPath);
    QFile fragmentFile(fragmentPath);

    if (!vertexFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qWarning() << "Cannot open vertex shader:" << vertexPath;
        return false;
    }

    if (!fragmentFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qWarning() << "Cannot open fragment shader:" << fragmentPath;
        return false;
    }

    const QByteArray vertexSource = vertexFile.readAll();
    const QByteArray fragmentSource = fragmentFile.readAll();

    program.removeAllShaders();

    if (!program.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexSource))
    {
        qWarning() << "Vertex shader error (" << vertexPath << "):" << program.log();
        return false;
    }

    if (!program.addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentSource))
    {
        qWarning() << "Fragment shader error (" << fragmentPath << "):" << program.log();
        return false;
    }

    if (!program.link())
    {
        qWarning() << "Shader linking error:" << program.log();
        return false;
    }

    return true;
}

bool Renderer::loadTexture(
    QOpenGLTexture*& target,
    const QString& filePath,
    bool repeat,
    float* outAspect)
{
    QImage image(filePath);
    if (image.isNull())
    {
        qWarning() << "Cannot load image:" << filePath;
        return false;
    }

    if (outAspect && image.height() > 0)
    {
        *outAspect = static_cast<float>(image.width()) / static_cast<float>(image.height());
    }

    const QImage rgba = image.convertToFormat(QImage::Format_RGBA8888);

    delete target;
    target = new QOpenGLTexture(rgba);
    target->setWrapMode(repeat ? QOpenGLTexture::Repeat : QOpenGLTexture::ClampToEdge);

    if (repeat)
    {
        target->setMinificationFilter(QOpenGLTexture::LinearMipMapLinear);
        target->setMagnificationFilter(QOpenGLTexture::Linear);
    }
    else
    {
        target->setMinificationFilter(QOpenGLTexture::Linear);
        target->setMagnificationFilter(QOpenGLTexture::Linear);
    }

    return target->isCreated();
}

void Renderer::loadDefaultTextures()
{
    const QString assetPath = QCoreApplication::applicationDirPath() + "/assets/";

    loadTexture(bgTexture, assetPath + "background.png", false, &bgAspect);
    loadTexture(exteriorTexture, assetPath + "shell_exterior.png", true);
    loadTexture(interiorTexture, assetPath + "shell_interior.png", true);
}

bool Renderer::setBackgroundImage(const QString& filePath)
{
    if (!context())
        return false;

    makeCurrent();
    const bool ok = loadTexture(bgTexture, filePath, false, &bgAspect);
    doneCurrent();

    if (ok)
        update();

    return ok;
}

bool Renderer::setExteriorTexture(const QString& filePath)
{
    if (!context())
        return false;

    makeCurrent();
    const bool ok = loadTexture(exteriorTexture, filePath, true);
    doneCurrent();

    if (ok)
        update();

    return ok;
}

bool Renderer::setInteriorTexture(const QString& filePath)
{
    if (!context())
        return false;

    makeCurrent();
    const bool ok = loadTexture(interiorTexture, filePath, true);
    doneCurrent();

    if (ok)
        update();

    return ok;
}

void Renderer::resetTextures()
{
    if (!context())
        return;

    makeCurrent();
    loadDefaultTextures();
    doneCurrent();

    update();
}

void Renderer::initializeGL()
{
    initializeOpenGLFunctions();

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glClearColor(0.12f, 0.13f, 0.16f, 1.0f);

    const QString shaderPath = QCoreApplication::applicationDirPath() + "/shaders/";

    loadShaderProgram(
        bgShaderProgram,
        shaderPath + "bg_vertex.glsl",
        shaderPath + "bg_fragment.glsl"
    );

    if (!loadShaderProgram(
            shaderProgram,
            shaderPath + "vertex.glsl",
            shaderPath + "fragment.glsl"))
    {
        return;
    }

    bgVertexArray.create();
    vertexArray.create();
    vertexBuffer.create();
    indexBuffer.create();

    vertexArray.bind();
    vertexBuffer.bind();
    indexBuffer.bind();

    loadDefaultTextures();

    generateShell();
}

void Renderer::generateShell()
{
    if (!shaderProgram.isLinked() || !vertexArray.isCreated() ||
        !vertexBuffer.isCreated() || !indexBuffer.isCreated())
    {
        return;
    }

    shellMesh = ShellGeometry::generate(shellParameters);

    vertexArray.bind();
    vertexBuffer.bind();

    vertexBuffer.allocate(
        shellMesh.vertices.data(),
        static_cast<int>(
            shellMesh.vertices.size() * sizeof(Vertex)
        )
    );

    indexBuffer.bind();

    indexBuffer.allocate(
        shellMesh.indices.data(),
        static_cast<int>(
            shellMesh.indices.size() * sizeof(uint32_t)
        )
    );

    shaderProgram.bind();

    shaderProgram.enableAttributeArray(0);
    shaderProgram.setAttributeBuffer(
        0,
        GL_FLOAT,
        offsetof(Vertex, x),
        3,
        sizeof(Vertex)
    );

    shaderProgram.enableAttributeArray(1);
    shaderProgram.setAttributeBuffer(
        1,
        GL_FLOAT,
        offsetof(Vertex, nx),
        3,
        sizeof(Vertex)
    );

    shaderProgram.enableAttributeArray(2);
    shaderProgram.setAttributeBuffer(
        2,
        GL_FLOAT,
        offsetof(Vertex, u),
        2,
        sizeof(Vertex)
    );

    shaderProgram.release();

    vertexArray.release();
}

void Renderer::updateShell(const ShellParameters& parameters)
{
    shellParameters = parameters;

    if (!context() || !shaderProgram.isLinked())
        return;

    makeCurrent();

    generateShell();

    doneCurrent();

    update();
}

void Renderer::resizeGL(int width, int height)
{
    glViewport(0, 0, width, height);
}

void Renderer::cameraBasis(
    QVector3D& outPosition,
    QVector3D& outForward,
    QVector3D& outRight,
    QVector3D& outUp) const
{
    // Fixed studio camera position (shell itself rotates freely via quaternion)
    const float yawRad = qDegreesToRadians(150.0f);
    const float pitchRad = qDegreesToRadians(20.0f);

    outPosition = QVector3D(
        cameraDistance * qCos(pitchRad) * qSin(yawRad),
        -cameraDistance * qCos(pitchRad) * qCos(yawRad),
        cameraDistance * qSin(pitchRad)
    );

    const QVector3D worldUp(0.0f, 0.0f, 1.0f);
    outForward = (-outPosition).normalized();
    outRight = QVector3D::crossProduct(outForward, worldUp).normalized();
    outUp = QVector3D::crossProduct(outRight, outForward).normalized();
}

void Renderer::applyScreenRotation(const QVector3D& axis, float degrees)
{
    modelRotation = (QQuaternion::fromAxisAndAngle(axis, degrees) * modelRotation).normalized();
    update();
}

void Renderer::resetView()
{
    modelRotation = QQuaternion();
    cameraDistance = 11.5f;
    update();
}

void Renderer::flipViewX()
{
    QVector3D pos, fwd, right, up;
    cameraBasis(pos, fwd, right, up);
    applyScreenRotation(right, 180.0f);
}

void Renderer::flipViewY()
{
    QVector3D pos, fwd, right, up;
    cameraBasis(pos, fwd, right, up);
    applyScreenRotation(up, 180.0f);
}

void Renderer::rollView(float degrees)
{
    QVector3D pos, fwd, right, up;
    cameraBasis(pos, fwd, right, up);
    applyScreenRotation(fwd, degrees);
}

void Renderer::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float viewAspect = (height() > 0)
        ? static_cast<float>(width()) / static_cast<float>(height())
        : 1.0f;

    // 1. Draw full-screen background image with aspect-ratio-preserving cover scaling
    if (bgShaderProgram.isLinked() && bgVertexArray.isCreated())
    {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);

        bgShaderProgram.bind();

        QVector2D uvScale(1.0f, 1.0f);
        if (bgAspect > 0.0f && viewAspect > 0.0f)
        {
            if (viewAspect > bgAspect)
                uvScale.setY(bgAspect / viewAspect);
            else
                uvScale.setX(viewAspect / bgAspect);
        }

        const bool hasBg = (bgTexture && bgTexture->isCreated());
        bgShaderProgram.setUniformValue("useBgTexture", hasBg ? 1 : 0);
        bgShaderProgram.setUniformValue("uvScale", uvScale);
        bgShaderProgram.setUniformValue("bgTexture", 0);

        if (hasBg)
            bgTexture->bind(0);

        bgVertexArray.bind();
        glDrawArrays(GL_TRIANGLES, 0, 3);
        bgVertexArray.release();

        if (hasBg)
            bgTexture->release(0);

        bgShaderProgram.release();

        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }

    // 2. Draw 3D shell
    if (!shaderProgram.isLinked() || shellMesh.indices.empty())
        return;

    QVector3D cameraPosition, camForward, camRight, camUp;
    cameraBasis(cameraPosition, camForward, camRight, camUp);

    QMatrix4x4 model;
    model.rotate(modelRotation);

    QMatrix4x4 view;
    view.lookAt(
        cameraPosition,
        QVector3D(0.0f, 0.0f, 0.0f),
        QVector3D(0.0f, 0.0f, 1.0f)
    );

    QMatrix4x4 projection;
    projection.perspective(45.0f, viewAspect, 0.1f, 200.0f);

    const QMatrix4x4 mvp = projection * view * model;

    shaderProgram.bind();

    shaderProgram.setUniformValue("mvp", mvp);
    shaderProgram.setUniformValue("model", model);
    shaderProgram.setUniformValue("normalMatrix", model.normalMatrix());
    shaderProgram.setUniformValue("lightPosition", QVector3D(6.0f, 8.0f, 9.0f));
    shaderProgram.setUniformValue("cameraPosition", cameraPosition);

    const bool hasExterior = (exteriorTexture && exteriorTexture->isCreated());
    const bool hasInterior = (interiorTexture && interiorTexture->isCreated());

    shaderProgram.setUniformValue("useExteriorTexture", hasExterior ? 1 : 0);
    shaderProgram.setUniformValue("useInteriorTexture", hasInterior ? 1 : 0);
    shaderProgram.setUniformValue("exteriorTexture", 0);
    shaderProgram.setUniformValue("interiorTexture", 1);

    if (hasExterior)
        exteriorTexture->bind(0);
    if (hasInterior)
        interiorTexture->bind(1);

    vertexArray.bind();

    glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(shellMesh.indices.size()),
        GL_UNSIGNED_INT,
        nullptr
    );

    vertexArray.release();

    if (hasInterior)
        interiorTexture->release(1);
    if (hasExterior)
        exteriorTexture->release(0);

    shaderProgram.release();
}

void Renderer::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton || event->button() == Qt::RightButton)
    {
        lastMousePosition = event->position().toPoint();
    }
}

void Renderer::mouseMoveEvent(QMouseEvent* event)
{
    const bool rightDrag = (event->buttons() & Qt::RightButton);
    const bool leftDrag = (event->buttons() & Qt::LeftButton);
    if (!leftDrag && !rightDrag)
        return;

    const QPoint currentPosition = event->position().toPoint();
    const QPoint delta = currentPosition - lastMousePosition;
    lastMousePosition = currentPosition;

    QVector3D pos, fwd, right, up;
    cameraBasis(pos, fwd, right, up);

    constexpr float sensitivity = 0.45f;
    const bool rollMode = rightDrag || (event->modifiers() & Qt::ShiftModifier);

    if (rollMode)
    {
        // Roll around the camera's forward axis (Z on screen)
        const QQuaternion qRoll = QQuaternion::fromAxisAndAngle(fwd, delta.x() * sensitivity);
        modelRotation = (qRoll * modelRotation).normalized();
    }
    else
    {
        // Unconstrained 360° quaternion orbit around screen Up and Right axes (no polar clamp)
        const QQuaternion qYaw = QQuaternion::fromAxisAndAngle(up, delta.x() * sensitivity);
        const QQuaternion qPitch = QQuaternion::fromAxisAndAngle(right, delta.y() * sensitivity);
        modelRotation = (qPitch * qYaw * modelRotation).normalized();
    }

    update();
}

void Renderer::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        resetView();
        event->accept();
    }
}

void Renderer::wheelEvent(QWheelEvent* event)
{
    const float zoom = event->angleDelta().y() / 120.0f;

    cameraDistance -= zoom * 0.8f;
    cameraDistance = qBound(2.0f, cameraDistance, 50.0f);

    update();
    event->accept();
}
