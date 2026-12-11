#include "SoundFontSfizz.h"

#include <sfizz.h>

#include <algorithm>
#include <cstring>

SoundFontSfizz::SoundFontSfizz() = default;

SoundFontSfizz::~SoundFontSfizz() {
    if (synth_) {
        sfizz_free(synth_);
        synth_ = nullptr;
    }
}

int SoundFontSfizz::load(const std::string& path, int sampleRate) {
    sampleRate_ = sampleRate;

    if (synth_) {
        sfizz_free(synth_);
        synth_ = nullptr;
    }

    synth_ = sfizz_create_synth();
    if (!synth_) {
        loaded_ = false;
        presetCount_ = 0;
        return -1;
    }

    sfizz_set_sample_rate(synth_, static_cast<float>(sampleRate));

    if (!sfizz_load_file(synth_, path.c_str())) {
        sfizz_free(synth_);
        synth_ = nullptr;
        loaded_ = false;
        presetCount_ = 0;
        return -1;
    }

    presetCount_ = sfizz_get_num_regions(synth_);
    loaded_ = true;
    return presetCount_;
}

int SoundFontSfizz::getPresetCount() const {
    return presetCount_;
}

std::string SoundFontSfizz::getPresetName(int index) const {
    if (!synth_ || index < 0 || index >= presetCount_) {
        return "";
    }
    // sfizz não expõe nomes de preset/região via API C pública.
    return "";
}

void SoundFontSfizz::noteOn(int channel, int key, float velocity) {
    if (!synth_) return;
    int vel = static_cast<int>(std::round(velocity * 127.0f));
    sfizz_send_note_on(synth_, 0, key, vel);
}

void SoundFontSfizz::noteOff(int channel, int key) {
    if (!synth_) return;
    sfizz_send_note_off(synth_, 0, key, 0);
}

void SoundFontSfizz::control(int channel, int cc, int value) {
    if (!synth_) return;
    sfizz_send_cc(synth_, 0, cc, value);
}

void SoundFontSfizz::pitchBend(int channel, int value14) {
    if (!synth_) return;
    // value14 vem em 0-16383 (14 bits), mapeia direto para pitch wheel do sfizz.
    sfizz_send_pitch_wheel(synth_, 0, value14);
}

void SoundFontSfizz::allNotesOff() {
    if (!synth_) return;
    // Não há função all-notes-off direta na API C do sfizz; envia note-off
    // para todo o teclado como aproximação.
    for (int key = 0; key <= 127; key++) {
        sfizz_send_note_off(synth_, 0, key, 0);
    }
}

void SoundFontSfizz::setPreset(int channel, int presetIndex) {
    // Preset (program change) não é suportado diretamente pela API C do sfizz.
    (void)channel;
    (void)presetIndex;
}

void SoundFontSfizz::render(float* out, int numFrames) {
    if (!synth_ || !out || numFrames <= 0) {
        if (out) {
            std::memset(out, 0, sizeof(float) * numFrames * 2);
        }
        return;
    }

    // sfizz_render_block escreve canais não-interleaved (float** channels).
    // O buffer de saída do Oboe é stereo interleaved (L R L R ...).
    // Usa buffers temporários para cada canal e depois intercala.
    const int samples = numFrames * 2;

    // Aloca buffers temporários no heap para não estourar a pilha na RT thread.
    static thread_local float* left = nullptr;
    static thread_local float* right = nullptr;
    static thread_local int bufFrames = 0;

    if (numFrames > bufFrames) {
        delete[] left;
        delete[] right;
        left = new float[numFrames];
        right = new float[numFrames];
        bufFrames = numFrames;
    }

    float* channels[2] = {left, right};
    sfizz_render_block(synth_, channels, 2, numFrames);

    // Intercala L/R no buffer de saída e aplica clamp.
    for (int i = 0; i < numFrames; i++) {
        float l = std::max(-1.0f, std::min(1.0f, left[i]));
        float r = std::max(-1.0f, std::min(1.0f, right[i]));
        out[i * 2] = l;
        out[i * 2 + 1] = r;
    }
}

void SoundFontSfizz::setMaxVoices(int n) {
    // sfizz não expõe max voices pela API C pública; ignora.
    (void)n;
}

void SoundFontSfizz::setSampleRate(int sampleRate) {
    sampleRate_ = sampleRate;
    if (synth_) {
        sfizz_set_sample_rate(synth_, static_cast<float>(sampleRate));
    }
}

bool SoundFontSfizz::isLoading() const {
    return false;
}
