#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CPhysicalBox.h>
#include <OvCore/Global/ServiceLocator.h>
#include <OvCore/ResourceManagement/SoundManager.h>
#include <OvCore/Rendering/ShadowLight.h>
#include <soloud_wav.h>
#include <OvCore/SceneSystem/Scene.h>
#include <OvCore/Scripting/ScriptEngine.h>
#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvRendering/Data/Frustum.h>

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>

namespace
{
struct OtherBase { virtual ~OtherBase() = default; int padding = 0; };
struct MoveOnlyComponent : OtherBase, OvCore::ECS::Components::AComponent
{
    MoveOnlyComponent(OvCore::ECS::Actor& owner, std::unique_ptr<int> value)
        : AComponent(owner), value(std::move(value)) {}
    void OnAwake() override { ++lifecycle; }
    void OnEnable() override { ++lifecycle; }
    void OnStart() override { ++lifecycle; }
    int lifecycle = 0;
    std::string GetName() override { return "MoveOnly"; }
    std::string GetTypeName() override { return "MoveOnly"; }
    void OnInspector(OvUI::Internal::WidgetContainer&) override {}
    void OnSerialize(tinyxml2::XMLDocument&, tinyxml2::XMLNode*) override {}
    void OnDeserialize(tinyxml2::XMLDocument&, tinyxml2::XMLNode*) override {}
    std::unique_ptr<int> value;
};
void WriteWave(const std::filesystem::path& path, unsigned frames)
{
    std::ofstream out(path, std::ios::binary);
    auto u16 = [&](uint16_t v) { out.put(v & 255); out.put(v >> 8); };
    auto u32 = [&](uint32_t v) { u16(v & 65535); u16(v >> 16); };
    out.write("RIFF", 4); u32(36 + frames * 2); out.write("WAVEfmt ", 8);
    u32(16); u16(1); u16(1); u32(44100); u32(88200); u16(2); u16(16);
    out.write("data", 4); u32(frames * 2);
    for (unsigned i = 0; i < frames; ++i) u16(1000);
    assert(out.good());
}
}

int main()
{
    using OvRendering::Entities::Light;
    using OvRendering::Settings::ELightType;
    Light point, first, second;
    point.type = ELightType::POINT; point.castShadows = true;
    first.type = second.type = ELightType::DIRECTIONAL;
    first.castShadows = second.castShadows = true;
    std::vector<std::reference_wrapper<Light>> lights{point, first, second};
    assert(OvCore::Rendering::SelectShadowLight(lights) == &first);
    first.castShadows = false;
    assert(OvCore::Rendering::SelectShadowLight(lights) == &second);
    second.castShadows = false;
    assert(!OvCore::Rendering::SelectShadowLight(lights));
    assert(!OvCore::Rendering::SelectShadowLight({}));
    OvRendering::Data::Frustum frustum;
    frustum.CalculateFrustum(OvMaths::FMatrix4::Identity);
    assert(frustum.PointInFrustum(0, 0, 0));
    assert(!frustum.PointInFrustum(1, 0, 0));
    assert(frustum.SphereInFrustum(1.5f, 0, 0, 1));
    assert(!frustum.SphereInFrustum(2, 0, 0, 1));
    assert(frustum.CubeInFrustum(1.5f, 0, 0, 1));
    assert(!frustum.CubeInFrustum(2, 0, 0, 1));
    namespace fs = std::filesystem;
    const auto temp = fs::temp_directory_path() / ("overload scene test " +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(temp / "Assets" / "nested");
    {
        std::ofstream(temp / "Assets" / "nested" / "init.lua") << "return { name = 'Lua-module' }\n";
        std::ofstream(temp / "Assets" / "behaviour.lua") << R"lua(
            local module = require('nested')
            assert(string.upper('lua') == 'LUA')
            assert(table.concat({'a','b'}) == 'ab')
            assert(utf8.len('hello') == 5)
            local co = coroutine.create(function() return 42 end)
            local ok, result = coroutine.resume(co)
            assert(ok and result == 42)
            assert(type(bit32.band) == 'function' and type(os.time) == 'function' and type(debug.traceback) == 'function')
            local b = { ticks = 0, collisions = 0 }
            function b:OnStart() self.owner:SetName(module.name) end
            function b:OnFixedUpdate(dt) self.ticks = self.ticks + 1 end
            function b:OnCollisionEnter(other) self.collisions = self.collisions + 1 end
            return b
        )lua";
        std::ofstream(temp / "Assets" / "broken.lua") << "return { this is not valid Lua }\n";
        WriteWave(temp / "Assets" / "tone.wav", 44100);
    }
    {
        OvCore::ResourceManagement::SoundManager sounds;
        sounds.ProvideAssetPaths(temp / "Assets", temp / "Engine");
        assert(!sounds.LoadResource("missing.wav"));
        auto* sound = sounds.LoadResource("tone.wav");
        assert(sound && sound->path == "tone.wav" && sound->audioData->getLength() > 0.99);
        WriteWave(temp / "Assets" / "tone.wav", 22050);
        sounds.ReloadResource("tone.wav");
        assert(sound->path == "tone.wav" && sound->audioData->getLength() < 0.51);
        fs::remove(temp / "Assets" / "tone.wav");
        sounds.ReloadResource("tone.wav");
        assert(sound->path == "tone.wav" && sound->audioData->getLength() > 0.49);
        sounds.UnloadResources();

        OvCore::Scripting::ScriptEngine scripts(temp / "Assets", temp / "Engine");
        OvCore::Global::ServiceLocator::Provide<OvCore::Scripting::ScriptEngine>(scripts);
        OvPhysics::Core::PhysicsEngine physics({});
        OvCore::SceneSystem::Scene scene(temp / "Assets", temp / "Engine");
        auto& floor = scene.CreateActor("floor");
        floor.transform.SetLocalPosition({0, -0.5f, 0});
        auto& floorBody = floor.AddComponent<OvCore::ECS::Components::CPhysicalBox>();
        floorBody.SetSize({10, 0.5f, 10});
        floorBody.SetKinematic(true);
        auto& actor = scene.CreateActor("box");
        actor.transform.SetLocalPosition({0, 3, 0});
        assert(actor.GetComponent<MoveOnlyComponent>() == nullptr);
        auto& custom = actor.AddComponent<MoveOnlyComponent>(std::make_unique<int>(42));
        assert(*custom.value == 42 && actor.GetComponent<MoveOnlyComponent>() == &custom);
        assert(&actor.AddComponent<MoveOnlyComponent>(std::make_unique<int>(9)) == &custom);
        assert(actor.RemoveComponent<MoveOnlyComponent>());
        assert(actor.GetComponent<MoveOnlyComponent>() == nullptr);
        actor.AddComponent<OvCore::ECS::Components::CPhysicalBox>();
        auto& behaviour = actor.AddBehaviour("behaviour.lua");
        assert(scripts.IsOk());
        scene.Play();
        assert(actor.GetName() == "Lua-module");
        auto& runtimeComponent = actor.AddComponent<MoveOnlyComponent>(std::make_unique<int>(7));
        assert(runtimeComponent.lifecycle == 3 && *runtimeComponent.value == 7);
        assert(actor.RemoveComponent<MoveOnlyComponent>());
        for (int i = 0; i < 180; ++i)
            physics.Update(OvPhysics::Core::PhysicsEngine::FixedTimeStep,
                [&](float dt) { scene.FixedUpdate(dt); });
        auto script = behaviour.GetScript();
        assert(script && script->IsValid());
        assert(std::get<double>(*script->GetProperty("ticks")) == 180.0);
        assert(std::get<double>(*script->GetProperty("collisions")) >= 1.0);
        assert(actor.transform.GetFTransform().GetWorldPosition().y > 0.35f);
        assert(actor.transform.GetFTransform().GetWorldPosition().y < 0.7f);
        auto& broken = actor.AddBehaviour("broken.lua");
        assert(!scripts.IsOk() && !broken.GetScript()->IsValid());
        scene.Update(0.016f); // Invalid behaviour must not crash the running scene.
        assert(actor.RemoveBehaviour("broken.lua"));
        assert(scripts.IsOk());
        scripts.Reload();
        assert(scripts.IsOk() && behaviour.GetScript()->IsValid());
        assert(scripts.CreateProjectFiles(temp));
        std::ifstream lsp(temp / ".luarc.json");
        const std::string config((std::istreambuf_iterator<char>(lsp)), {});
        assert(config.find("\"string\": \"enable\"") != std::string::npos);
    }
    fs::remove_all(temp);
    std::cout << "Scene, Lua modules, callbacks and physics integration passed.\n";
}
