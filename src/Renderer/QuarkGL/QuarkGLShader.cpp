#include "QuarkGLShader.hpp"

#include "QuarkGLDevice.hpp"

#include <stdexcept>
#include <string>

namespace qci
{
    const char* QuarkGLShader::ms_pVS2D = R"(
        #version 330 core

        layout(location=0) in vec2 aPos;
        layout(location=1) in vec2 aUV;
        layout(location=2) in vec4 aColor;

        out vec2 vUV;
        out vec4 vColor;
        out vec2 vScreenPosition;

        uniform vec2 uScreenSize;

        void main() {
            vec2 ndc = (aPos / uScreenSize) * 2.0 - 1.0;
            ndc.y = -ndc.y;
            gl_Position = vec4(ndc, 0.0, 1.0);
            vUV = aUV;
            vColor = aColor;
            vScreenPosition = aPos;
        }
    )";

    const char* QuarkGLShader::ms_pFS2D = R"(
        #version 330 core

        in vec2 vUV;
        in vec4 vColor;
        in vec2 vScreenPosition;

        out vec4 FragColor;

        uniform sampler2D uTexture;
        uniform vec4 uSoftClipRect;
        uniform vec3 uSoftClipParams;

        void main() {
            FragColor = texture(uTexture, vUV) * vColor;
            if (uSoftClipParams.z > 0.5) {
                vec2 inside = min(vScreenPosition - uSoftClipRect.xy, uSoftClipRect.zw - vScreenPosition);
                float fadeX = uSoftClipParams.x > 0.0 ? clamp(inside.x / uSoftClipParams.x, 0.0, 1.0) : step(0.0, inside.x);
                float fadeY = uSoftClipParams.y > 0.0 ? clamp(inside.y / uSoftClipParams.y, 0.0, 1.0) : step(0.0, inside.y);
                FragColor.a *= fadeX * fadeY;
            }
            if (FragColor.a <= 0.001) {
                discard;
            }
        }
    )";

    void QuarkGLShader::SetSource(GLuint shader, const char* pSource)
    {
#if defined(QC_ENABLE_GLES)
        static constexpr const char* GLES_HEADER = "#version 300 es\n"
                                                   "precision highp float;\n"
                                                   "precision highp int;\n"
                                                   "precision highp sampler2D;\n"
                                                   "precision highp samplerCube;\n"
                                                   "precision highp sampler2DShadow;\n"
                                                   "precision highp sampler3D;\n"
                                                   "precision highp sampler2DArray;\n";
        const std::string source = pSource ? pSource : "";
        std::string converted;
        const size_t versionPos = source.find("#version");
        if (versionPos == std::string::npos)
        {
            converted = GLES_HEADER + source;
        }
        else
        {
            const size_t lineEnd = source.find('\n', versionPos);
            converted = GLES_HEADER + (lineEnd == std::string::npos ? std::string() : source.substr(lineEnd + 1));
        }
        const char* pConverted = converted.c_str();
        glShaderSource(shader, 1, &pConverted, nullptr);
#else
        glShaderSource(shader, 1, &pSource, nullptr);
#endif
    }

    GLuint QuarkGLShader::CompileGLShader(GLenum type, const char* pSource)
    {
        GLuint shader = glCreateShader(type);
        SetSource(shader, pSource);
        glCompileShader(shader);

        GLint ok = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char aLog[1024] = {};
            glGetShaderInfoLog(shader, sizeof(aLog), nullptr, aLog);
            glDeleteShader(shader);
            TraceLog(LogLevel::Error, "SHADER", TextFormat("[OpenGL] Shader compile error: %s", aLog));
            throw std::runtime_error(std::string("Shader compile: ") + aLog);
        }

        return shader;
    }

    GLuint QuarkGLShader::CreateDefaultProgram()
    {
        GLuint vs = CompileGLShader(GL_VERTEX_SHADER, ms_pVS2D);
        GLuint fs = CompileGLShader(GL_FRAGMENT_SHADER, ms_pFS2D);
        GLuint program = glCreateProgram();

        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);

        glDeleteShader(vs);
        glDeleteShader(fs);

        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            char aLog[1024] = {};
            glGetProgramInfoLog(program, sizeof(aLog), nullptr, aLog);
            glDeleteProgram(program);
            throw std::runtime_error(std::string("Program link: ") + aLog);
        }

        return program;
    }

    void QuarkGLShader::BindProgram(GLuint program)
    {
        if (program != 0)
        {
            glUseProgram(program);
        }
    }

    void QuarkGLShader::UnbindProgram()
    {
        glUseProgram(0);
    }

    void QuarkGLShader::SetUniform2f(GLuint program, const char* pName, float x, float y)
    {
        if (!program || !pName)
        {
            return;
        }
        glUseProgram(program);
        const GLint loc = glGetUniformLocation(program, pName);
        if (loc >= 0)
        {
            glUniform2f(loc, x, y);
        }
    }

    void QuarkGLShader::SetUniform1i(GLuint program, const char* pName, int value)
    {
        if (!program || !pName)
        {
            return;
        }
        glUseProgram(program);
        const GLint loc = glGetUniformLocation(program, pName);
        if (loc >= 0)
        {
            glUniform1i(loc, value);
        }
    }

    int QuarkGLShader::GetUniformLocation(GLuint program, const char* pName)
    {
        if (!program || !pName)
        {
            return -1;
        }
        return glGetUniformLocation(program, pName);
    }
} // qci
