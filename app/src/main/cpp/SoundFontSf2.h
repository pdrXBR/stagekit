#pragma once

#include "SoundFont.h"

struct tsf;

// Backend de SoundFont usando TinySoundFont (formato SF2).
class SoundFontSf2 : public SoundFont {
public:
    SoundFontSf2();
    ~SoundFontSf2() override;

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
    tsf* sf_ = nullptr;
    int presetCount_ = 0;
    std::vector<std::string> presetNames_;
    mutable std::mutex namesMutex_;
    bool loading_ = false;
};
