#pragma once

#include <cstring>
#include <oboe/Oboe.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

struct tsf;

// Motor de áudio: Oboe (saída de baixa latência) + TinySoundFont (sampler SF2).
// Threads:
//  - UI / MIDI: chamam noteOn/noteOff/etc. (só enfileiram eventos)
//  - Áudio (RT): onAudioReady drena a fila e renderiza o buffer
class AudioEngine : public oboe::AudioStreamDataCallback,
                    public oboe::AudioStreamErrorCallback,
                    public std::enable_shared_from_this<AudioEngine> {
public:
    AudioEngine();
    ~AudioEngine() override;

    bool start();
    void stop();

    // Retorna a quantidade de presets, ou -1 se falhar.
    int loadSoundFont(const std::string& path);
    std::string presetName(int index);
    bool setPreset(int channel, int presetIndex);

    void noteOn(int channel, int key, int velocity);
    void noteOff(int channel, int key);
    void control(int channel, int cc, int value);
    void pitchBend(int channel, int value14);
    void allNotesOff();
    void setVolume(float v) { volume_.store(v); }
    int sampleRate() const { return sampleRate_.load(); }

    // oboe::AudioStreamDataCallback
    oboe::DataCallbackResult onAudioReady(oboe::AudioStream* stream,
                                          void* audioData,
                                          int32_t numFrames) override;
    // oboe::AudioStreamErrorCallback
    void onErrorAfterClose(oboe::AudioStream* stream, oboe::Result error) override;

private:
    enum class EventType : uint8_t { NoteOn, NoteOff, Control, PitchBend, AllNotesOff, Preset };
    struct Event {
        EventType type;
        int channel;
        int a;
        int b;
    };

    void push(EventType type, int channel, int a, int b);
    void apply(const Event& e);

    std::mutex streamMutex_;
    std::shared_ptr<oboe::AudioStream> stream_;

    std::mutex sfMutex_;  // protege sf_ (callback usa try_lock)
    tsf* sf_ = nullptr;

    std::mutex eventMutex_;  // protege events_ (callback usa try_lock)
    std::vector<Event> events_;
    std::vector<Event> rtEvents_;  // só a thread de áudio mexe

    std::mutex namesMutex_;
    std::vector<std::string> presetNames_;

    std::atomic<float> volume_{0.8f};
    std::atomic<int> sampleRate_{48000};
};
