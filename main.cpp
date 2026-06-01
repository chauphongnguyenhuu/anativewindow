#include <android/log.h>
#define LOG_TAG "Renderer"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

#include <android_native_app_glue.h>

#include <EGL/egl.h>
#include <GLES3/gl3.h>

class Renderer {
public:
    Renderer(android_app* app);
    ~Renderer();
    void render();

private:
    bool initEGL();
    void terminateEGL();
    GLuint compileShader(GLenum type, const char* source);
    void initGeometry();

    android_app* m_app;
    EGLDisplay m_display = EGL_NO_DISPLAY;
    EGLSurface m_surface = EGL_NO_SURFACE;
    EGLContext m_context = EGL_NO_CONTEXT;

    GLuint m_program = 0;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
};

// Simple vertex shader
const char* VERTEX_SHADER_SRC =
        "#version 300 es\n"
        "layout(location = 0) in vec3 inPos;\n"
        "layout(location = 1) in vec3 inColor;\n"
        "out vec3 vColor;\n"
        "void main() {\n"
        "    gl_Position = vec4(inPos, 1.0);\n"
        "    vColor = inColor;\n"
        "}\n";

// Simple fragment shader
const char* FRAGMENT_SHADER_SRC =
        "#version 300 es\n"
        "precision mediump float;\n"
        "in vec3 vColor;\n"
        "out vec4 fragColor;\n"
        "void main() {\n"
        "    fragColor = vec4(vColor, 1.0);\n"
        "}\n";

Renderer::Renderer(android_app* app) : m_app(app) {
    if (initEGL()) {
        initGeometry();
    }
}

Renderer::~Renderer() {
    if (m_program) glDeleteProgram(m_program);
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    terminateEGL();
}

bool Renderer::initEGL() {
    m_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(m_display, nullptr, nullptr);

    const EGLint attribs[] = {
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_BLUE_SIZE, 8,
            EGL_GREEN_SIZE, 8,
            EGL_RED_SIZE, 8,
            EGL_NONE
    };

    EGLConfig config;
    EGLint numConfigs;
    eglChooseConfig(m_display, attribs, &config, 1, &numConfigs);

    EGLint format;
    eglGetConfigAttrib(m_display, config, EGL_NATIVE_VISUAL_ID, &format);
    ANativeWindow_setBuffersGeometry(m_app->window, 0, 0, format);

    m_surface = eglCreateWindowSurface(m_display, config, m_app->window, nullptr);

    const EGLint contextAttribs[] = {
            EGL_CONTEXT_CLIENT_VERSION, 3,
            EGL_NONE
    };
    m_context = eglCreateContext(m_display, config, EGL_NO_CONTEXT, contextAttribs);

    if (eglMakeCurrent(m_display, m_surface, m_surface, m_context) == EGL_FALSE) {
        LOGE("Unable to eglMakeCurrent");
        return false;
    }

    LOGI("OpenGL ES Context Initialized Successfully.");
    return true;
}

void Renderer::terminateEGL() {
    if (m_display != EGL_NO_DISPLAY) {
        eglMakeCurrent(m_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (m_context != EGL_NO_CONTEXT) eglDestroyContext(m_display, m_context);
        if (m_surface != EGL_NO_SURFACE) eglDestroySurface(m_display, m_surface);
        eglTerminate(m_display);
    }
    m_display = EGL_NO_DISPLAY;
    m_context = EGL_NO_CONTEXT;
    m_surface = EGL_NO_SURFACE;
}

GLuint Renderer::compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint infoLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen > 0) {
            char* buf = new char[infoLen];
            glGetShaderInfoLog(shader, infoLen, nullptr, buf);
            LOGE("Could not compile shader %d:\n%s\n", type, buf);
            delete[] buf;
        }
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void Renderer::initGeometry() {
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, VERTEX_SHADER_SRC);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, FRAGMENT_SHADER_SRC);

    m_program = glCreateProgram();
    glAttachShader(m_program, vertexShader);
    glAttachShader(m_program, fragmentShader);
    glLinkProgram(m_program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // X, Y, Z, R, G, B
    GLfloat vertices[] = {
            0.0f,  0.5f, 0.0f,  1.0f, 0.0f, 0.0f, // Top vertex (Red)
            -0.5f, -0.5f, 0.0f,  0.0f, 1.0f, 0.0f, // Bottom Left (Green)
            0.5f, -0.5f, 0.0f,  0.0f, 0.0f, 1.0f  // Bottom Right (Blue)
    };

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (void*)0);
    glEnableVertexAttribArray(0);

    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (void*)(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Renderer::render() {
    if (m_display == EGL_NO_DISPLAY || m_surface == EGL_NO_SURFACE) return;

    // Dark grey background
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(m_program);
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    eglSwapBuffers(m_display, m_surface);
}

extern "C" {
    void android_handle_cmd(android_app* app, int32_t cmd) {
        switch (cmd) {
            case APP_CMD_INIT_WINDOW: {
                app->userData = new Renderer(app);
            } break;

            case APP_CMD_TERM_WINDOW: {
                if (app->userData) {
                    auto* renderer = reinterpret_cast<Renderer*>(app->userData);
                    app->userData = nullptr;
                    delete renderer;
                }
            }

            default:
                break;
        }
    }

    void android_main(struct android_app* app) {
        app->onAppCmd = android_handle_cmd;

        int events;
        android_poll_source* source;
        do {
            if (ALooper_pollOnce(0, nullptr, &events, (void**)&source) >= 0) {
                if (source) {
                    source->process(app, source);
                }
            }

            if (app->userData) {
                auto* renderer = reinterpret_cast<Renderer*>(app->userData);
                renderer->render();
            }
        } while (!app->destroyRequested);
    }
}
 
