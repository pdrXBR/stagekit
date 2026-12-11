#pragma once

#include "SoundFont.h"

#include <memory>
#include <string>

struct sfizz_synth_t;

// Backend SFZ baseado na lib sfizz (https://github.com/sfztools/sfizz).
class SoundFontSfizz : public SoundFont {
public:
    SoundFontSfizz();
    ~SoundFontSfizz() override;

    int load(const std::string& path, int sampleRate) override;
    int getPresetCount() const override;
    std::string getPresetName(int index) const override;
    void noteOn(int channel, int key, float velocity) override;
    void noteOff(int channel, int key) override;
    void control(int channel, int cc, int value) override;
    void pitchBend(int channel, int value14) override;
    void allNotesOff() override;
    void setPreset(int channel, int presetIndex) override;
    void render(float* out, int numFrames) override;
    void setMaxVoices(int n) override;
    void setSampleRate(int sampleRate) override;
    bool isLoading() const override;

private:
    sfizz_synth_t* synth_{nullptr};
    int presetCount_{0};
    int sampleRate_{48000};
    bool loaded_{false};
};
