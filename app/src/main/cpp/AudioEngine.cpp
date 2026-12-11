#include "AudioEngine.h"

#include "SoundFont.h"
#include "SoundFontSf2.h"
#include "SoundFontSfzz.h"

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
    std::unique_ptr<SoundFont> old = nullptr;
    {
        std::lock_guard<std::mutex> lk(sfMutex_);
        old = std::move(sf_);
    }
}

bool AudioEngine::start() {
    std::lock_guard<std::mutex> lk(streamMutex_);
    if (stream_) return true;

    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Output)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setSharingMode(oboe::SharingMode::Shared)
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

    if (sf_) sf_->setSampleRate(sampleRate_.load());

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
    // Escolhe o backend pela extensão do arquivo.
    bool isSfz = false;
    if (path.size() >= 4) {
        const char* ext = path.c_str() + path.size() - 4;
        isSfz = std::tolower(static_cast<unsigned char>(ext[0])) == '.' &&
                std::tolower(static_cast<unsigned char>(ext[1])) == 's' &&
                std::tolower(static_cast<unsigned char>(ext[2])) == 'f' &&
                std::tolower(static_cast<unsigned char>(ext[3])) == 'z';
    }

    auto backend = isSfz ? static_cast<std::unique_ptr<SoundFont>>(std::make_unique<SoundFontSfzz>())
                         : static_cast<std::unique_ptr<SoundFont>>(std::make_unique<SoundFontSf2>());

    const int count = backend->load(path, sampleRate_.load());
    if (count <= 0) {
        LOGE("falha ao carregar sound font: %s", path.c_str());
        return -1;
    }

    std::unique_ptr<SoundFont> old = nullptr;
    {
        std::lock_guard<std::mutex> lk(sfMutex_);
        old = std::move(sf_);
        sf_ = std::move(backend);
    }

    LOGI("SoundFont carregado: %d presets (%s)", count, isSfz ? "SFZ" : "SF2");
    return count;
}

std::string AudioEngine::presetName(int index) {
    std::lock_guard<std::mutex> lk(sfMutex_);
    if (!sf_) return "";
    return sf_->getPresetName(index);
}

bool AudioEngine::setPreset(int channel, int presetIndex) {
    int count;
    {
        std::lock_guard<std::mutex> lk(sfMutex_);
        if (!sf_) return false;
        count = sf_->getPresetCount();
    }
    if (presetIndex < 0 || presetIndex >= count) return false;
    push(EventType::Preset, channel, presetIndex, 0);
    return true;
}

void AudioEngine::noteOn(int ch, int key, int vel) {
    push(EventType::NoteOn, ch, key, vel);
}

void AudioEngine::noteOff(int ch, int key) {
    push(EventType::NoteOff, ch, key, 0);
}

void AudioEngine::control(int ch, int cc, int value) {
    push(EventType::Control, ch, cc, value);
}

void AudioEngine::pitchBend(int ch, int value14) {
    push(EventType::PitchBend, ch, value14, 0);
}

void AudioEngine::allNotesOff() {
    push(EventType::AllNotesOff, 0, 0, 0);
}

void AudioEngine::push(EventType type, int channel, int a, int b) {
    Event e{type, channel, a, b};
    std::lock_guard<std::mutex> lk(eventMutex_);
    events_.push_back(std::move(e));
}

void AudioEngine::apply(const Event& e) {
    switch (e.type) {
        case EventType::NoteOn: {
            const float vel = static_cast<float>(e.a) / 127.0f;
            sf_->noteOn(e.channel, e.b, vel);
            break;
        }
        case EventType::NoteOff:
            sf_->noteOff(e.channel, e.b);
            break;
        case EventType::Control:
            sf_->control(e.channel, e.a, e.b);
            break;
        case EventType::PitchBend:
            sf_->pitchBend(e.channel, e.a);
            break;
        case EventType::AllNotesOff:
            sf_->allNotesOff();
            break;
        case EventType::Preset:
            sf_->setPreset(e.channel, e.a);
            break;
    }
}

oboe::DataCallbackResult AudioEngine::onAudioReady(oboe::AudioStream*, void* audioData,
                                                   int32_t numFrames) {
    auto* out = static_cast<float*>(audioData);
    const int samples = numFrames * 2;

    // Nunca bloqueia na thread de áudio: se o backend está sendo trocado, devolve silêncio.
    std::unique_lock<std::mutex> sfLock(sfMutex_, std::try_to_lock);
    if (!sfLock.owns_lock()) {
        std::memset(out, 0, sizeof(float) * samples);
        return oboe::DataCallbackResult::Continue;
    }

    if (!sf_) {
        rtEvents_.clear();
        std::memset(out, 0, sizeof(float) * samples);
        return oboe::DataCallbackResult::Continue;
    }

    {
        std::unique_lock<std::mutex> ql(eventMutex_, std::try_to_lock);
        if (ql.owns_lock()) rtEvents_.swap(events_);
    }

    for (const Event& e : rtEvents_) apply(e);
    rtEvents_.clear();

    sf_->render(out, numFrames);

    const float vol = volume_.load();
    for (int i = 0; i < samples; i++) {
        out[i] = std::max(-1.0f, std::min(1.0f, out[i] * vol));
    }
    return oboe::DataCallbackResult::Continue;
}
