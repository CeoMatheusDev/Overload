#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <baregl/Context.h>
#include <baregl/detail/glad/glad.h>
#include <OvRendering/Resources/Loaders/ShaderLoader.h>
#include <OvRendering/Resources/Loaders/ModelLoader.h>
#include <OvCore/Global/ServiceLocator.h>
#include <OvCore/ResourceManagement/ShaderManager.h>
#include <OvCore/Rendering/ShadowRenderPass.h>
#include <OvCore/Rendering/EngineBufferRenderFeature.h>
#include <OvRendering/Features/LightingRenderFeature.h>

#include <array>
#include <cassert>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <stdexcept>

int main(int argc, char** argv)
{
    assert(argc == 2);
    const auto engineAssets = std::filesystem::path(argv[1]) / "Resources" / "Engine";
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

        // A successful model reload must destroy the old mesh's GL objects;
        // an unsuccessful one must preserve them and the current model.
        const auto obj = std::filesystem::temp_directory_path() /
            ("overload-model-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".obj");
        {
            std::ofstream out(obj);
            out << "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";
            assert(out.good());
        }
        using ModelLoader = OvRendering::Resources::Loaders::ModelLoader;
        auto* model = ModelLoader::Create(obj.string());
        assert(model && model->GetMeshes().size() == 1);
        auto* originalMesh = model->GetMeshes().front();
        ModelLoader::Reload(*model, (obj.string() + ".missing"));
        assert(model->GetMeshes().front() == originalMesh);
        for (int i = 0; i < 20; ++i)
        {
            auto* mesh = model->GetMeshes().front();
            mesh->Bind();
            GLint oldVao = 0, oldVertexBuffer = 0, oldIndexBuffer = 0;
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVao);
            glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &oldVertexBuffer);
            glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &oldIndexBuffer);
            assert(oldVao && oldVertexBuffer && oldIndexBuffer);
            mesh->Unbind();
            ModelLoader::Reload(*model, obj.string());
            assert(model->GetMeshes().size() == 1);
            assert(!glIsVertexArray(static_cast<GLuint>(oldVao)));
            assert(!glIsBuffer(static_cast<GLuint>(oldVertexBuffer)));
            assert(!glIsBuffer(static_cast<GLuint>(oldIndexBuffer)));
        }
        assert(ModelLoader::Destroy(model) && !model);
        std::filesystem::remove(obj);


    }
    // Exercise the actual shadow pass: only the first supported light should
    // allocate a map, and selecting the next light must work in a later frame.
    {
        OvCore::ResourceManagement::ShaderManager shaders;
        shaders.ProvideAssetPaths(engineAssets, engineAssets);
        OvCore::Global::ServiceLocator::Provide<OvCore::ResourceManagement::ShaderManager>(shaders);
        OvRendering::Context::Driver driver({});
        OvCore::SceneSystem::Scene scene(engineAssets, engineAssets);
        OvMaths::FTransform lightTransform1, lightTransform2;
        OvRendering::Entities::Light light1, light2;
        light1.transform = lightTransform1; light2.transform = lightTransform2;
        light1.type = light2.type = OvRendering::Settings::ELightType::DIRECTIONAL;
        light1.castShadows = light2.castShadows = true;
        light1.shadowFollowCamera = light2.shadowFollowCamera = false;
        light1.shadowMapResolution = light2.shadowMapResolution = 32;
        OvRendering::Entities::Camera camera;
        baregl::Framebuffer output("shadow test output");
        auto color = std::make_shared<baregl::Texture>(baregl::types::ETextureType::TEXTURE_2D);
        color->Allocate({.width = 64, .height = 64,
            .internalFormat = baregl::types::EInternalFormat::RGBA8, .useMipMaps = false});
        output.Attach<baregl::Texture>(color, baregl::types::EFramebufferAttachment::COLOR);
        assert(output.Validate());
        {
            OvRendering::Core::CompositeRenderer renderer(driver);
            renderer.AddFeature<OvCore::Rendering::EngineBufferRenderFeature,
                OvRendering::Features::EFeatureExecutionPolicy::ALWAYS>();
            renderer.AddPass<OvCore::Rendering::ShadowRenderPass>("shadows", 0);
            auto drawFrame = [&] {
                renderer.AddDescriptor<OvCore::Rendering::SceneRenderer::SceneDescriptor>({scene});
                renderer.AddDescriptor<OvRendering::Features::LightingRenderFeature::LightingDescriptor>({{light1, light2}});
                renderer.BeginFrame({.renderWidth = 64, .renderHeight = 64, .camera = camera, .outputBuffer = output});
                renderer.DrawFrame();
                renderer.EndFrame();
            };
            drawFrame();
            assert(light1.IsSetupForShadowRendering());
            assert(!light2.shadowBuffer);
            light1.castShadows = false;
            drawFrame();
            assert(light2.IsSetupForShadowRendering());
        }
        shaders.UnloadResources();
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "OpenGL shader, pixel readback, model reload lifecycle and shadow pass passed.\n";
}
