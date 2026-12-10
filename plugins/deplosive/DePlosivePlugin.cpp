// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Luke Harrison and Mend contributors

#include "DistrhoPlugin.hpp"

#include <atomic>

#include "mend/Denormals.hpp"
#include "DePlosiveParams.hpp"

#include "mend/DePlosive.hpp"

START_NAMESPACE_DISTRHO

class DePlosivePlugin : public Plugin {
public:
    DePlosivePlugin()
        : Plugin(kParamCount, 0, 0)
    {
        for (unsigned i = 0; i < kParamCount; ++i)
            values_[i] = kDePlosiveParams[i].def;
        prepare();
    }

protected:
    const char* getLabel() const override { return "MendDePlosive"; }
    const char* getDescription() const override { return "Tames p and b pops in speech without touching the voice."; }
    const char* getMaker() const override { return "Mend"; }
    const char* getHomePage() const override { return "https://github.com/LukeHarrison1990/mend"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(0, 10, 6); }

    void initAudioPort(bool input, uint32_t index, AudioPort& port) override
    {
        port.groupId = kPortGroupStereo;
        Plugin::initAudioPort(input, index, port);
    }

    void initParameter(uint32_t index, Parameter& p) override { initFromSpec(kDePlosiveParams[index], p); }
    float getParameterValue(uint32_t index) const override { return values_[index]; }

    void setParameterValue(uint32_t index, float value) override
    {
        if (index >= kReduction)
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
        // hold the deepest reduction until the UI has read it, so short
        // pops are not missed between UI refreshes
        const float r = static_cast<float>(dsp_.reductionDb());
        values_[kReduction] = r > values_[kReduction] ? r : values_[kReduction] * 0.9f;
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
        mend::DePlosive::Settings s;
        s.sensitivity = values_[kSensitivity];
        s.strength = values_[kStrength];
        s.frequency = values_[kFrequency];
        s.maxReductionDb = values_[kMaxReduction];
        s.plosivesOnly = values_[kPlosivesOnly] > 0.5f;
        dsp_.setSettings(s);
    }

    float values_[kParamCount] = {};
    std::atomic<bool> settingsDirty_ { false };
    int channels_ = DISTRHO_PLUGIN_NUM_INPUTS; // 1 when an AU host runs it mono
    mend::DePlosive dsp_;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DePlosivePlugin)
};

Plugin* createPlugin() { return new DePlosivePlugin(); }

END_NAMESPACE_DISTRHO
