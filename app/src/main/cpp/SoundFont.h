#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <vector>

// Interface de backend de SoundFont.
// Permite trocar entre SF2 (TinySoundFont) e SFZ (libsfz) sem alterar o AudioEngine.
class SoundFont {
public:
    virtual ~SoundFont() = default;

    // Carrega o arquivo de sound font. Retorna quantidade de presets, ou <= 0 se falhar.
    virtual int load(const std::string& path, int sampleRate) = 0;

    virtual int getPresetCount() const = 0;
    virtual std::string getPresetName(int index) const = 0;

    // Eventos MIDI (chamados na thread de áudio, já com o lock do backend segurado).
    virtual void noteOn(int channel, int key, float velocity) = 0;
    virtual void noteOff(int channel, int key) = 0;
    virtual void control(int channel, int cc, int value) = 0;
    virtual void pitchBend(int channel, int value14) = 0;
    virtual void allNotesOff() = 0;
    virtual void setPreset(int channel, int presetIndex) = 0;

    // Renderiza numFrames quadros estéreo interleaved para out (float*).
    virtual void render(float* out, int numFrames) = 0;

    virtual void setMaxVoices(int n) = 0;
    virtual void setSampleRate(int sampleRate) = 0;

    // Se verdadeiro, o backend não está pronto para renderizar (ex: trocando de arquivo).
    virtual bool isLoading() const = 0;
};
