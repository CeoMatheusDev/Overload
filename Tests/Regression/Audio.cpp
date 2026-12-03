#include <OvAudio/Core/AudioEngine.h>
#include <OvAudio/Resources/Loaders/SoundLoader.h>
#include <soloud.h>
#include <soloud_wav.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <thread>
#include <cstdint>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace
{
void WriteWave(const std::string& path, unsigned frames)
{
    std::ofstream out(path, std::ios::binary);
    auto u16 = [&](uint16_t v) { out.put(v & 255); out.put(v >> 8); };
    auto u32 = [&](uint32_t v) { u16(v & 65535); u16(v >> 16); };
    out.write("RIFF", 4); u32(36 + frames * 2); out.write("WAVEfmt ", 8);
    u32(16); u16(1); u16(1); u32(44100); u32(88200); u16(2); u16(16);
    out.write("data", 4); u32(frames * 2);
    for (unsigned i = 0; i < frames; ++i)
        u16(static_cast<uint16_t>(static_cast<int16_t>(std::sin(i * 0.062689377f) * 12000)));
    assert(out.good());
}
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    const std::string path = std::string(argv[1]) + "/tone.wav";
    const std::string second = std::string(argv[1]) + "/second.wav";
    WriteWave(path, 44100);
    WriteWave(second, 22050);
    using OvAudio::Resources::Loaders::SoundLoader;
    assert(!SoundLoader::Create(path + ".missing"));
    auto* flac = SoundLoader::Create(argv[2]);
    assert(flac && flac->audioData->getLength() > 0.09);
    {
        OvAudio::Core::AudioEngine engine(OvAudio::Core::AudioEngine::Backend::Offline);
        auto voice = engine.Play2D(*flac, 0.0f);
        assert(voice && voice->IsValid());
        std::vector<float> samples(1024 * 2);
        engine.GetBackend().mix(samples.data(), 1024);
        assert(std::any_of(samples.begin(), samples.end(), [](float value) { return std::abs(value) > 0.001f; }));
    }
    assert(SoundLoader::Destroy(flac));
    auto* sound = SoundLoader::Create(path);
    assert(sound && sound->audioData->getLength() > 0.99);
    assert(!SoundLoader::Reload(*sound, path + ".missing"));
    assert(sound->path == path && sound->audioData->getLength() > 0.99);

    {
        using OvAudio::Core::AudioEngine;
        AudioEngine engine(AudioEngine::Backend::Offline);
        AudioEngine other(AudioEngine::Backend::Offline);
        assert(engine.IsValid() && other.IsValid());
        OvAudio::Entities::AudioSource playing(engine), paused(engine), foreign(other), startedWhileSuspended(engine);
        playing.ApplySourceSettingsToTrackedSound();
        assert(!playing.IsPaused());
        playing.SetLooped(true);
        playing.Play(*sound);
        paused.Play(*sound); paused.Pause();
        foreign.Play(*sound);
        assert(playing.IsPlaying() && paused.IsPaused() && foreign.IsPlaying());
        engine.Suspend(); engine.Suspend();
        assert(playing.IsPaused() && paused.IsPaused() && foreign.IsPlaying());
        startedWhileSuspended.Play(*sound);
        assert(startedWhileSuspended.IsPaused());
        playing.Resume();
        assert(playing.IsPaused());
        playing.Pause(); // Explicitly paused while suspended: do not resume it.
        startedWhileSuspended.Resume();
        assert(startedWhileSuspended.IsPaused());
        engine.Unsuspend(); engine.Unsuspend();
        assert(playing.IsPaused() && paused.IsPaused() && foreign.IsPlaying());
        assert(startedWhileSuspended.IsPlaying());
        playing.Resume();
        startedWhileSuspended.Stop();
        std::vector<float> samples(4096 * 2);
        engine.GetBackend().mix(samples.data(), 4096);
        assert(std::any_of(samples.begin(), samples.end(), [](float value) { return std::abs(value) > 0.001f; }));
        playing.SetSpatial(true);
        playing.Play(*sound);
        engine.Update();
        assert(playing.HasSound() && playing.GetSoundInstance().lock()->IsSpatial());
        playing.Stop();
    }
    // A retained instance must remain safe after the engine goes away.
    std::shared_ptr<OvAudio::Data::SoundInstance> survivor;
    {
        OvAudio::Core::AudioEngine engine(OvAudio::Core::AudioEngine::Backend::Offline);
        survivor = engine.Play2D(*sound, 0.0f);
        assert(survivor && survivor->IsValid());
    }
    assert(!survivor->IsValid());
    survivor->Play(); survivor->Pause(); survivor->Stop();
    assert(!survivor->IsPaused());

    if (std::getenv("OVERLOAD_AUDIO_DEVICE"))
    {
        OvAudio::Core::AudioEngine device;
        assert(device.IsValid());
        OvAudio::Entities::AudioSource source(device);
        source.SetLooped(true);
        source.Play(*sound);
        assert(source.HasSound());
        const auto instance = source.GetSoundInstance().lock();
        bool advanced = false;
        for (int i = 0; i < 100 && !advanced; ++i)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            advanced = device.GetBackend().getStreamTime(instance->GetHandle()) > 0.0;
        }
        assert(advanced);
        source.Stop();
    }
    assert(SoundLoader::Reload(*sound, second));
    assert(sound->path == second && sound->audioData->getLength() > 0.49 && sound->audioData->getLength() < 0.51);
    assert(SoundLoader::Destroy(sound) && !sound);
}
