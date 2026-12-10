#define TSF_IMPLEMENTATION
#include "tsf.h"

#include "AudioEngine.h"

#include <android/log.h>

#include <algorithm>
#include <cstring>

#define LOG_TAG "StageKit"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static constexpr int kMaxVoices = 64;

AudioEngine::AudioEngine() {
    events_.reserve(256);
    rtEvents_.reserve(256);
}

AudioEngine::~AudioEngine() {
    stop();
    tsf* old = nullptr;
    {
        std::lock_guard<std::mutex> lk(sfMutex_);
        old = sf_;
        sf_ = nullptr;
    }
    if (old) tsf_close(old);
}

bool AudioEngine::start() {
    std::lock_guard<std::mutex> lk(streamMutex_);
    if (stream_) return true;

    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Output)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setSharingMode(oboe::SharingMode::Exclusive)
            ->setFormat(oboe::AudioFormat::Float)
            ->setChannelCount(oboe::ChannelCount::Stereo)
            ->setUsage(oboe::Usage::Media)
            ->setDataCallback(shared_from_this())
            ->setErrorCallback(shared_from_this());

    oboe::Result r = builder.openStream(stream_);
    if (r != oboe::Result::OK || !stream_) {
        LOGE("openStream falhou: %s", oboe::convertToText(r));
        stream_.reset();
        return false;
    }

    // Buffer de 2 bursts: bom equilíbrio entre latência e estabilidade.
    stream_->setBufferSizeInFrames(stream_->getFramesPerBurst() * 2);
    sampleRate_.store(stream_->getSampleRate());

    {
        std::lock_guard<std::mutex> sl(sfMutex_);
        if (sf_) tsf_set_output(sf_, TSF_STEREO_INTERLEAVED, sampleRate_.load(), 0.0f);
    }

    r = stream_->requestStart();
    if (r != oboe::Result::OK) {
        LOGE("requestStart falhou: %s", oboe::convertToText(r));
        stream_->close();
        stream_.reset();
        return false;
    }
    LOGI("stream ok: %d Hz, burst=%d frames, buffer=%d frames",
         stream_->getSampleRate(), stream_->getFramesPerBurst(),
         stream_->getBufferSizeInFrames());
    return true;
}

void AudioEngine::stop() {
    std::shared_ptr<oboe::AudioStream> s;
    {
        std::lock_guard<std::mutex> lk(streamMutex_);
        s = std::move(stream_);
        stream_.reset();
    }
    if (s) {
        s->requestStop();
        s->close();
    }
}

void AudioEngine::onErrorAfterClose(oboe::AudioStream*, oboe::Result error) {
    // Ex.: fone de ouvido plugado/desplugado -> o stream desconecta.
    LOGE("stream fechou com erro: %s. Reabrindo...", oboe::convertToText(error));
    {
        std::lock_guard<std::mutex> lk(streamMutex_);
        stream_.reset();  // também desfaz o ciclo shared_ptr engine<->stream
    }
    start();
}

int AudioEngine::loadSoundFont(const std::string& path) {
    tsf* nf = tsf_load_filename(path.c_str());
    if (!nf) {
        LOGE("tsf_load_filename falhou: %s", path.c_str());
        return -1;
    }
    const int count = tsf_get_presetcount(nf);
    if (count <= 0) {
        tsf_close(nf);
        return -1;
    }

    tsf_set_output(nf, TSF_STEREO_INTERLEAVED, sampleRate_.load(), 0.0f);
    tsf_set_max_voices(nf, kMaxVoices);          // pré-aloca (evita malloc na thread de áudio)
    tsf_channel_set_presetindex(nf, 0, 0);       // inicializa o canal 0 já no load

    // Cache dos nomes (sanitizados pra JNI/UTF-8).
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
        std::lock_guard<std::mutex> lk(sfMutex_);
        old = sf_;
        sf_ = nf;
    }
    {
        std::lock_guard<std::mutex> lk(namesMutex_);
        presetNames_ = std::move(names);
    }
    if (old) tsf_close(old);

    LOGI("SoundFont carregado: %d presets", count);
    return count;
}

std::string AudioEngine::presetName(int index) {
    std::lock_guard<std::mutex> lk(namesMutex_);
    if (index < 0 || index >= static_cast<int>(presetNames_.size())) return "";
    return presetNames_[index];
}

bool AudioEngine::setPreset(int channel, int presetIndex) {
    int count;
    {
        std::lock_guard<std::mutex> lk(namesMutex_);
        count = static_cast<int>(presetNames_.size());
    }
    if (presetIndex < 0 || presetIndex >= count) return false;
    push(EventType::Preset, channel, presetIndex, 0);
    return true;
}

void AudioEngine::noteOn(int ch, int key, int vel) { push(EventType::NoteOn, ch, key, vel); }
void AudioEngine::noteOff(int ch, int key) { push(EventType::NoteOff, ch, key, 0); }
void AudioEngine::control(int ch, int cc, int value) { push(EventType::Control, ch, cc, value); }
void AudioEngine::pitchBend(int ch, int v14) { push(EventType::PitchBend, ch, v14, 0); }
void AudioEngine::allNotesOff() { push(EventType::AllNotesOff, 0, 0, 0); }

void AudioEngine::push(EventType type, int channel, int a, int b) {
    std::lock_guard<std::mutex> lk(eventMutex_);
    events_.push_back(Event{type, channel, a, b});
}

void AudioEngine::apply(const Event& e) {
    switch (e.type) {
        case EventType::NoteOn:
            if (e.b <= 0) tsf_channel_note_off(sf_, e.channel, e.a);
            else tsf_channel_note_on(sf_, e.channel, e.a, std::min(e.b, 127) / 127.0f);
            break;
        case EventType::NoteOff:
            tsf_channel_note_off(sf_, e.channel, e.a);
            break;
        case EventType::Control:
            tsf_channel_midi_control(sf_, e.channel, e.a, e.b);
            break;
        case EventType::PitchBend:
            tsf_channel_set_pitchwheel(sf_, e.channel, e.a);
            break;
        case EventType::AllNotesOff:
            tsf_note_off_all(sf_);
            break;
        case EventType::Preset:
            tsf_channel_set_presetindex(sf_, e.channel, e.a);
            break;
    }
}

oboe::DataCallbackResult AudioEngine::onAudioReady(oboe::AudioStream*, void* audioData,
                                                   int32_t numFrames) {
    auto* out = static_cast<float*>(audioData);
    const int samples = numFrames * 2;

    // Nunca bloqueia na thread de áudio: se o SF2 está sendo trocado, devolve silêncio.
    std::unique_lock<std::mutex> sfLock(sfMutex_, std::try_to_lock);
    if (!sfLock.owns_lock()) {
        std::memset(out, 0, sizeof(float) * samples);
        return oboe::DataCallbackResult::Continue;
    }

    {
        std::unique_lock<std::mutex> ql(eventMutex_, std::try_to_lock);
        if (ql.owns_lock()) rtEvents_.swap(events_);
    }

    if (!sf_) {
        rtEvents_.clear();
        std::memset(out, 0, sizeof(float) * samples);
        return oboe::DataCallbackResult::Continue;
    }

    for (const Event& e : rtEvents_) apply(e);
    rtEvents_.clear();

    tsf_render_float(sf_, out, numFrames, 0);

    const float vol = volume_.load();
    for (int i = 0; i < samples; i++) {
        out[i] = std::max(-1.0f, std::min(1.0f, out[i] * vol));
    }
    return oboe::DataCallbackResult::Continue;
}
