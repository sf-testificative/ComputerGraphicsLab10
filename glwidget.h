#ifndef GLWIDGET_H
#define GLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Compatibility>

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Compatibility
{
    Q_OBJECT

public:
    explicit GLWidget(QWidget *parent = nullptr);
    ~GLWidget() override;

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;

private:
    GLuint VBO;
    GLuint Program;

    GLint coordLocation;

    bool initialized;
    bool sceneReady;

    bool InitShader();
    bool InitVBO();
    void Draw();
    void Release();

    void ShaderLog(GLuint shader, const char *name);
    void ProgramLog(GLuint program);
    void CheckOpenGLError(const char *where);
};

#endif
