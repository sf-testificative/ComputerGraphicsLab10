#include "glwidget.h"

#include <QDebug>
#include <QOpenGLContext>
#include <QSurfaceFormat>
#include <QString>

#include <vector>

GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent),
      VBO(0),
      Program(0),
      coordLocation(-1),
      initialized(false),
      sceneReady(false)
{
}

GLWidget::~GLWidget()
{
    if (!context() || !context()->isValid())
        return;

    makeCurrent();
    Release();
    doneCurrent();
}

void GLWidget::initializeGL()
{
    if (!initializeOpenGLFunctions()) {
        qWarning() << "Не удалось инициализировать функции OpenGL 3.3 Compatibility";
        return;
    }

    initialized = true;

    qDebug() << "OpenGL version:"
             << reinterpret_cast<const char *>(glGetString(GL_VERSION));
    CheckOpenGLError("glGetString(GL_VERSION)");

    qDebug() << "OpenGL renderer:"
             << reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    CheckOpenGLError("glGetString(GL_RENDERER)");

    qDebug() << "GLSL version:"
             << reinterpret_cast<const char *>(glGetString(GL_SHADING_LANGUAGE_VERSION));
    CheckOpenGLError("glGetString(GL_SHADING_LANGUAGE_VERSION)");

    qDebug() << "OpenGL profile:"
             << context()->format().profile();

    if (!InitShader()) {
        Release();
        return;
    }

    if (!InitVBO()) {
        Release();
        return;
    }

    sceneReady = true;
}

void GLWidget::resizeGL(int width, int height)
{
    if (!initialized)
        return;

    glViewport(0, 0, width, height);
    CheckOpenGLError("glViewport");
}

void GLWidget::paintGL()
{
    if (!initialized)
        return;

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    CheckOpenGLError("glClearColor");

    glClear(GL_COLOR_BUFFER_BIT);
    CheckOpenGLError("glClear");

    if (sceneReady)
        Draw();
}

bool GLWidget::InitShader()
{
    const char *vertexShaderSource = R"(#version 330 core
in vec2 coord;
void main()
{
    gl_Position = vec4(coord, 0.0, 1.0);
}
)";

    const char *fragmentShaderSource = R"(#version 330 core
out vec4 color;
void main()
{
    color = vec4(0.0, 1.0, 0.0, 1.0);
}
)";

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    CheckOpenGLError("glCreateShader(GL_VERTEX_SHADER)");

    if (vertexShader == 0) {
        qWarning() << "Не удалось создать вершинный шейдер";
        return false;
    }

    glShaderSource(vertexShader, 1, &vertexShaderSource, nullptr);
    CheckOpenGLError("glShaderSource(vertex)");

    glCompileShader(vertexShader);
    CheckOpenGLError("glCompileShader(vertex)");

    ShaderLog(vertexShader, "Vertex");

    GLint status = GL_FALSE;
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &status);
    CheckOpenGLError("glGetShaderiv(vertex, GL_COMPILE_STATUS)");

    if (status != GL_TRUE) {
        qWarning() << "Ошибка компиляции вершинного шейдера";
        glDeleteShader(vertexShader);
        CheckOpenGLError("glDeleteShader(vertex)");
        return false;
    }

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    CheckOpenGLError("glCreateShader(GL_FRAGMENT_SHADER)");

    if (fragmentShader == 0) {
        qWarning() << "Не удалось создать фрагментный шейдер";
        glDeleteShader(vertexShader);
        CheckOpenGLError("glDeleteShader(vertex)");
        return false;
    }

    glShaderSource(fragmentShader, 1, &fragmentShaderSource, nullptr);
    CheckOpenGLError("glShaderSource(fragment)");

    glCompileShader(fragmentShader);
    CheckOpenGLError("glCompileShader(fragment)");

    ShaderLog(fragmentShader, "Fragment");

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &status);
    CheckOpenGLError("glGetShaderiv(fragment, GL_COMPILE_STATUS)");

    if (status != GL_TRUE) {
        qWarning() << "Ошибка компиляции фрагментного шейдера";
        glDeleteShader(vertexShader);
        CheckOpenGLError("glDeleteShader(vertex)");
        glDeleteShader(fragmentShader);
        CheckOpenGLError("glDeleteShader(fragment)");
        return false;
    }

    Program = glCreateProgram();
    CheckOpenGLError("glCreateProgram");

    if (Program == 0) {
        qWarning() << "Не удалось создать шейдерную программу";
        glDeleteShader(vertexShader);
        CheckOpenGLError("glDeleteShader(vertex)");
        glDeleteShader(fragmentShader);
        CheckOpenGLError("glDeleteShader(fragment)");
        return false;
    }

    glAttachShader(Program, vertexShader);
    CheckOpenGLError("glAttachShader(vertex)");

    glAttachShader(Program, fragmentShader);
    CheckOpenGLError("glAttachShader(fragment)");

    glLinkProgram(Program);
    CheckOpenGLError("glLinkProgram");

    ProgramLog(Program);

    glGetProgramiv(Program, GL_LINK_STATUS, &status);
    CheckOpenGLError("glGetProgramiv(GL_LINK_STATUS)");

    glDeleteShader(vertexShader);
    CheckOpenGLError("glDeleteShader(vertex)");

    glDeleteShader(fragmentShader);
    CheckOpenGLError("glDeleteShader(fragment)");

    if (status != GL_TRUE) {
        qWarning() << "Ошибка компоновки шейдерной программы";
        glDeleteProgram(Program);
        CheckOpenGLError("glDeleteProgram");
        Program = 0;
        return false;
    }

    coordLocation = glGetAttribLocation(Program, "coord");
    CheckOpenGLError("glGetAttribLocation");

    if (coordLocation == -1) {
        qWarning() << "Не найден атрибут coord";
        glDeleteProgram(Program);
        CheckOpenGLError("glDeleteProgram");
        Program = 0;
        return false;
    }

    return true;
}

bool GLWidget::InitVBO()
{
    struct Vertex
    {
        GLfloat x;
        GLfloat y;
    };

    const Vertex triangle[3] = {
        { -1.0f, -1.0f },
        {  0.0f,  1.0f },
        {  1.0f, -1.0f }
    };

    glGenBuffers(1, &VBO);
    CheckOpenGLError("glGenBuffers");

    if (VBO == 0) {
        qWarning() << "Не удалось создать VBO";
        return false;
    }

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    CheckOpenGLError("glBindBuffer(GL_ARRAY_BUFFER, VBO)");

    glBufferData(GL_ARRAY_BUFFER, sizeof(triangle), triangle, GL_STATIC_DRAW);
    CheckOpenGLError("glBufferData");

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    CheckOpenGLError("glBindBuffer(GL_ARRAY_BUFFER, 0)");

    return true;
}

void GLWidget::Draw()
{
    glUseProgram(Program);
    CheckOpenGLError("glUseProgram");

    glEnableVertexAttribArray(coordLocation);
    CheckOpenGLError("glEnableVertexAttribArray");

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    CheckOpenGLError("glBindBuffer(GL_ARRAY_BUFFER, VBO)");

    glVertexAttribPointer(coordLocation, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    CheckOpenGLError("glVertexAttribPointer");

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    CheckOpenGLError("glBindBuffer(GL_ARRAY_BUFFER, 0)");

    glDrawArrays(GL_TRIANGLES, 0, 3);
    CheckOpenGLError("glDrawArrays");

    glDisableVertexAttribArray(coordLocation);
    CheckOpenGLError("glDisableVertexAttribArray");

    glUseProgram(0);
    CheckOpenGLError("glUseProgram(0)");
}

void GLWidget::Release()
{
    if (!initialized)
        return;

    if (Program != 0) {
        glUseProgram(0);
        CheckOpenGLError("glUseProgram(0)");

        glDeleteProgram(Program);
        CheckOpenGLError("glDeleteProgram");

        Program = 0;
    }

    if (VBO != 0) {
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        CheckOpenGLError("glBindBuffer(GL_ARRAY_BUFFER, 0)");

        glDeleteBuffers(1, &VBO);
        CheckOpenGLError("glDeleteBuffers");

        VBO = 0;
    }

    sceneReady = false;
    initialized = false;
}

void GLWidget::ShaderLog(GLuint shader, const char *name)
{
    GLint infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    CheckOpenGLError("glGetShaderiv(GL_INFO_LOG_LENGTH)");

    if (infologLen > 1) {
        std::vector<char> infoLog(infologLen);
        GLsizei charsWritten = 0;

        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        CheckOpenGLError("glGetShaderInfoLog");

        qDebug().noquote() << name << "InfoLog:" << infoLog.data();
    }
}

void GLWidget::ProgramLog(GLuint program)
{
    GLint infologLen = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infologLen);
    CheckOpenGLError("glGetProgramiv(GL_INFO_LOG_LENGTH)");

    if (infologLen > 1) {
        std::vector<char> infoLog(infologLen);
        GLsizei charsWritten = 0;

        glGetProgramInfoLog(program, infologLen, &charsWritten, infoLog.data());
        CheckOpenGLError("glGetProgramInfoLog");

        qDebug().noquote() << "Program InfoLog:" << infoLog.data();
    }
}

void GLWidget::CheckOpenGLError(const char *where)
{
    for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError()) {
        const char *name = "UNKNOWN_ERROR";

        switch (error) {
        case GL_INVALID_ENUM:
            name = "GL_INVALID_ENUM";
            break;
        case GL_INVALID_VALUE:
            name = "GL_INVALID_VALUE";
            break;
        case GL_INVALID_OPERATION:
            name = "GL_INVALID_OPERATION";
            break;
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            name = "GL_INVALID_FRAMEBUFFER_OPERATION";
            break;
        case GL_OUT_OF_MEMORY:
            name = "GL_OUT_OF_MEMORY";
            break;
        default:
            break;
        }

        qWarning() << "OpenGL error after" << where << ":"
                   << name << QString::number(error, 16);
    }
}
