#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <baregl/Context.h>
#include <baregl/detail/glad/glad.h>
#include <OvRendering/Resources/Loaders/ShaderLoader.h>

#include <array>
#include <cassert>
#include <iostream>
#include <stdexcept>

int main()
{
    // A missing current GL context must fail safely, and a later context must still work.
    bool failed = false;
    try { baregl::Context withoutWindow; }
    catch (const std::runtime_error&) { failed = true; }
    assert(failed);
    assert(glfwInit());
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(64, 64, "Overload graphics test", nullptr, nullptr);
    assert(window);
    glfwMakeContextCurrent(window);
    {
        baregl::Context context;
        using Loader = OvRendering::Resources::Loaders::ShaderLoader;
        auto* shader = Loader::CreateFromSource(R"glsl(#version 450 core
            const vec2 vertices[3] = vec2[3](vec2(-1,-1), vec2(3,-1), vec2(-1,3));
            void main() { gl_Position = vec4(vertices[gl_VertexID], 0, 1); }
        )glsl", R"glsl(#version 450 core
            out vec4 color;
            void main() { color = vec4(0.8, 0.2, 0.1, 1); }
        )glsl");
        assert(shader);
        GLuint vao = 0;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        context.SetViewport(0, 0, 64, 64);
        context.SetClearColor(0, 0, 0, 1);
        context.Clear(true, false, false);
        shader->GetVariant().Bind();
        context.DrawArrays(baregl::types::EPrimitiveMode::TRIANGLES, 3);
        std::array<unsigned char, 4> pixel{};
        context.ReadPixels(32, 32, 1, 1, baregl::types::EPixelDataFormat::RGBA,
                           baregl::types::EPixelDataType::UNSIGNED_BYTE, pixel.data());
        assert(pixel[0] > 190 && pixel[1] > 35 && pixel[1] < 65 && pixel[2] > 15 && pixel[2] < 40);
        glDeleteVertexArrays(1, &vao);
        assert(Loader::Destroy(shader));
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "OpenGL shader compilation and pixel readback passed.\n";
}
