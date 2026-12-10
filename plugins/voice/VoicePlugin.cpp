// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Luke Harrison and Mend contributors

#include "DistrhoPlugin.hpp"

#include <atomic>

#include "mend/Denormals.hpp"
#include "VoiceParams.hpp"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <vector>

namespace {
// Live Voice plugins in this process, so the UI can check an instance pointer
// before using it. The lock is held while the UI copies the readout.
std::mutex& liveMutex()
{
    static std::mutex m;
    return m;
}
std::vector<const void*>& liveInstances()
{
    static std::vector<const void*> v;
    return v;
}
}

START_NAMESPACE_DISTRHO

class VoicePlugin : public Plugin {
public:
    VoicePlugin()
        : Plugin(kParamCount, 0, 0)
    {
        for (unsigned i = 0; i < kParamCount; ++i)
            values_[i] = kVoiceParams[i].def;
        prepare();
        std::lock_guard<std::mutex> l(liveMutex());
        liveInstances().push_back(static_cast<Plugin*>(this));
    }

    ~VoicePlugin() override
    {
        std::lock_guard<std::mutex> l(liveMutex());
        auto& v = liveInstances();
        v.erase(std::remove(v.begin(), v.end(), static_cast<const void*>(static_cast<Plugin*>(this))), v.end());
    }

protected:
    const char* getLabel() const override { return "MendVoice"; }
    const char* getDescription() const override
    {
        return "Polishes a speaking voice: microphone correction, clarity, smoothing and de-mud in one.";
    }
    const char* getMaker() const override { return "Mend"; }
    const char* getHomePage() const override { return "https://github.com/LukeHarrison1990/mend"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(0, 10, 7); }

    void initAudioPort(bool input, uint32_t index, AudioPort& port) override
    {
        port.groupId = kPortGroupStereo;
        Plugin::initAudioPort(input, index, port);
    }

    void initParameter(uint32_t index, Parameter& p) override
    {
        initFromSpec(kVoiceParams[index], p);
        // Named choices for the microphone and character lists.
        if (index == kMic || index == kCharacter) {
            const int n = index == kMic ? mend::VoiceClean::numMics() : mend::VoiceClean::numCharacters();
            p.hints |= kParameterIsInteger;
            p.enumValues.count = static_cast<uint8_t>(n);
            p.enumValues.restrictedMode = true;
            auto* v = new ParameterEnumerationValue[n];
            for (int i = 0; i < n; ++i) {
                v[i].value = static_cast<float>(i);
                v[i].label = index == kMic ? mend::VoiceClean::mic(i).name : mend::VoiceClean::character(i).name;
            }
            p.enumValues.values = v;
        }
    }

    float getParameterValue(uint32_t index) const override { return values_[index]; }

    void setParameterValue(uint32_t index, float value) override
    {
        if (index >= kVoiceFirstOutput)
            return;
        values_[index] = value;
        // Applied on the audio thread at the start of the next block: Audio
        // Unit hosts set parameters from their main thread while audio runs,
        // and changing the processor there raced with run().
        settingsDirty_.store(true, std::memory_order_release);
    }

    // Audio Units only: the host chose mono or stereo. Called while deactivated;
    // activate() then prepares the processing for that many channels.
    void ioChanged(uint16_t numInputs, uint16_t) override
    {
        channels_ = numInputs == 1 ? 1 : DISTRHO_PLUGIN_NUM_INPUTS;
    }

    void activate() override { prepare(); }
    void sampleRateChanged(double) override { prepare(); }

    void run(const float** inputs, float** outputs, uint32_t frames) override
    {
        const mend::ScopedNoDenormals noDenormals;
        if (settingsDirty_.exchange(false, std::memory_order_acquire))
            pushSettings();
        dsp_.process(inputs, outputs, channels_, static_cast<int>(frames));
    }

private:
    void prepare()
    {
        dsp_.prepare(getSampleRate(), channels_);
        pushSettings();
        setLatency(static_cast<uint32_t>(dsp_.latency()));
    }

    void pushSettings()
    {
        mend::VoiceClean::Settings s;
        s.mic = static_cast<int>(std::lround(values_[kMic]));
        s.character = static_cast<int>(std::lround(values_[kCharacter]));
        s.clarity = values_[kClarity];
        s.smooth = values_[kSmooth];
        s.deMud = values_[kDeMud];
        s.outputDb = values_[kOutput];
        dsp_.setSettings(s);
    }

public:
    const mend::VoiceClean::Readout& readout() const { return dsp_.readout(); }

private:
    float values_[kParamCount] = {};
    std::atomic<bool> settingsDirty_ { false };
    int channels_ = DISTRHO_PLUGIN_NUM_INPUTS; // 1 when an AU host runs it mono
    mend::VoiceClean dsp_;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoicePlugin)
};

Plugin* createPlugin() { return new VoicePlugin(); }

END_NAMESPACE_DISTRHO

bool mend::voiceReadout(void* pluginInstance, VoiceReadoutValues& out)
{
    if (pluginInstance == nullptr)
        return false;
    std::lock_guard<std::mutex> l(liveMutex());
    const auto& v = liveInstances();
    if (std::find(v.begin(), v.end(), static_cast<const void*>(pluginInstance)) == v.end())
        return false;
    // DPF's instance pointer is the Plugin base of our VoicePlugin
    const auto* plugin = static_cast<DISTRHO_NAMESPACE::VoicePlugin*>(static_cast<DISTRHO_NAMESPACE::Plugin*>(pluginInstance));
    const auto& r = plugin->readout();
    out.stage[0] = r.levelDb.load();
    out.stage[1] = r.deMudDb.load();
    out.stage[2] = r.clarityDb.load();
    out.stage[3] = r.resonanceDb.load();
    out.stage[4] = r.compressDb.load();
    out.stage[5] = r.deEssDb.load();
    out.stage[6] = r.limitDb.load();
    out.outputPeakDb = r.outputPeakDb.load();
    return true;
}
