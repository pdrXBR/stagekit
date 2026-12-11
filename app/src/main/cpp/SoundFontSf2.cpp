#define TSF_IMPLEMENTATION
#include "tsf.h"

#include "SoundFontSf2.h"

#include <android/log.h>

#include <algorithm>

#define LOG_TAG "StageKit"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static constexpr int kMaxVoices = 64;

SoundFontSf2::SoundFontSf2() = default;

SoundFontSf2::~SoundFontSf2() {
    if (sf_) tsf_close(sf_);
}

int SoundFontSf2::load(const std::string& path, int sampleRate) {
    loading_ = true;

    tsf* nf = tsf_load_filename(path.c_str());
    if (!nf) {
        LOGE("tsf_load_filename falhou: %s", path.c_str());
        loading_ = false;
        return -1;
    }

    const int count = tsf_get_presetcount(nf);
    if (count <= 0) {
        tsf_close(nf);
        LOGE("sem presets em: %s", path.c_str());
        loading_ = false;
        return -1;
    }

    tsf_set_output(nf, TSF_STEREO_INTERLEAVED, sampleRate, 0.0f);
    tsf_set_max_voices(nf, kMaxVoices);
    tsf_channel_set_presetindex(nf, 0, 0);

    std::vector<std::string> names;
    names.reserve(count);
    for (int i = 0; i < count; i++) {
        const char* raw = tsf_get_presetname(nf, i);
        std::string n = raw ? raw : "";
        for (char& c : n) {
            unsigned char u = static_cast<unsigned char>(c);
            if (u < 0x20 || u >= 0x7F) c = '?';
        }
        if (n.empty()) n = "Preset " + std::to_string(i + 1);
        names.push_back(std::move(n));
    }

    tsf* old = nullptr;
    {
        std::lock_guard<std::mutex> lk(namesMutex_);
        old = sf_;
        sf_ = nf;
        presetCount_ = count;
        presetNames_ = std::move(names);
        loading_ = false;
    }
    if (old) tsf_close(old);

    LOGI("SoundFont (SF2) carregado: %d presets", count);
    return count;
}

int SoundFontSf2::getPresetCount() const {
    std::lock_guard<std::mutex> lk(namesMutex_);
    return presetCount_;
}

std::string SoundFontSf2::getPresetName(int index) const {
    std::lock_guard<std::mutex> lk(namesMutex_);
    if (index < 0 || index >= presetCount_) return "";
    return presetNames_[index];
}

void SoundFontSf2::noteOn(int channel, int key, float velocity) {
    if (velocity <= 0.0f) {
        tsf_channel_note_off(sf_, channel, key);
    } else {
        tsf_channel_note_on(sf_, channel, key, std::min(velocity, 1.0f));
    }
}

void SoundFontSf2::noteOff(int channel, int key) {
    tsf_channel_note_off(sf_, channel, key);
}

void SoundFontSf2::control(int channel, int cc, int value) {
    tsf_channel_midi_control(sf_, channel, cc, value);
}

void SoundFontSf2::pitchBend(int channel, int value14) {
    tsf_channel_set_pitchwheel(sf_, channel, value14);
}

void SoundFontSf2::allNotesOff() {
    tsf_note_off_all(sf_);
}

void SoundFontSf2::setPreset(int channel, int presetIndex) {
    tsf_channel_set_presetindex(sf_, channel, presetIndex);
}

void SoundFontSf2::render(float* out, int numFrames) {
    tsf_render_float(sf_, out, numFrames, 0);
}

void SoundFontSf2::setMaxVoices(int n) {
    if (sf_) tsf_set_max_voices(sf_, n);
}

void SoundFontSf2::setSampleRate(int sampleRate) {
    if (sf_) tsf_set_output(sf_, TSF_STEREO_INTERLEAVED, sampleRate, 0.0f);
}

bool SoundFontSf2::isLoading() const {
    std::lock_guard<std::mutex> lk(namesMutex_);
    return loading_;
}
