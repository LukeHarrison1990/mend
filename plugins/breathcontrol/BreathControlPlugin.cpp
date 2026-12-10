// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Luke Harrison and Mend contributors

#include "DistrhoPlugin.hpp"

#include <atomic>

#include "mend/Denormals.hpp"
#include "BreathControlParams.hpp"

#include "mend/Dynamics.hpp"
#include "mend/Biquad.hpp"

#include <algorithm>
#include <cmath>

START_NAMESPACE_DISTRHO

class BreathControlPlugin : public Plugin {
public:
    BreathControlPlugin()
        : Plugin(kParamCount, 0, 0)
    {
        for (unsigned i = 0; i < kParamCount; ++i)
            values_[i] = kBreathControlParams[i].def;
        prepare();
    }

protected:
    const char* getLabel() const override { return "MendBreathControl"; }
    const char* getDescription() const override { return "Finds breaths between phrases and turns them down."; }
    const char* getMaker() const override { return "Mend"; }
    const char* getHomePage() const override { return "https://github.com/LukeHarrison1990/mend"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(0, 10, 7); }

    void initAudioPort(bool input, uint32_t index, AudioPort& port) override
    {
        port.groupId = kPortGroupStereo;
        Plugin::initAudioPort(input, index, port);
    }

    void initParameter(uint32_t index, Parameter& p) override { initFromSpec(kBreathControlParams[index], p); }
    float getParameterValue(uint32_t index) const override { return values_[index]; }

    void setParameterValue(uint32_t index, float value) override
    {
        if (index >= kBreathControlFirstOutput)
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
        const float r = static_cast<float>(dsp_.currentReductionDb());
        values_[kReduction] = std::min(60.0f, r > values_[kReduction] ? r : values_[kReduction] * 0.9f);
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
        mend::BreathControl::Settings s;
        s.sensitivity = values_[kSensitivity];
        s.reductionDb = values_[kReductionAmount];
        dsp_.setSettings(s);
    }

    float values_[kParamCount] = {};
    std::atomic<bool> settingsDirty_ { false };
    int channels_ = DISTRHO_PLUGIN_NUM_INPUTS; // 1 when an AU host runs it mono
    mend::BreathControl dsp_;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BreathControlPlugin)
};

Plugin* createPlugin() { return new BreathControlPlugin(); }

END_NAMESPACE_DISTRHO
