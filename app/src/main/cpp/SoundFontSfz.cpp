#include "SoundFontSfz.h"

#include <android/log.h>

#define LOG_TAG "StageKit"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

SoundFontSfz::SoundFontSfz() = default;

SoundFontSfz::~SoundFontSfz() = default;

int SoundFontSfz::load(const std::string& path, int sampleRate) {
    LOGE("SFZ ainda não implementado: %s (adicione o libsfz ao projeto)", path.c_str());
    return -1;
}

int SoundFontSfz::getPresetCount() const { return 0; }

std::string SoundFontSfz::getPresetName(int index) const { return ""; }

void SoundFontSfz::noteOn(int channel, int key, float velocity) {}
void SoundFontSfz::noteOff(int channel, int key) {}
void SoundFontSfz::control(int channel, int cc, int value) {}
void SoundFontSfz::pitchBend(int channel, int value14) {}
void SoundFontSfz::allNotesOff() {}
void SoundFontSfz::setPreset(int channel, int presetIndex) {}

void SoundFontSfz::render(float* out, int numFrames) {}

void SoundFontSfz::setMaxVoices(int n) {}
void SoundFontSfz::setSampleRate(int sampleRate) {}

bool SoundFontSfz::isLoading() const { return false; }
