// Xbox: AAudio (so wie das Spiel es benutzt) mit XAudio2. Eine Quellstimme, 16 Bit, mit der vom Spiel gewünschten Rate und
// Kanalzahl; die Mischung passt XAudio2 an die Ausgabe an. Der Daten-Callback des Spiels füllt die Puffer im Audio-Thread von
// XAudio2, so wie AAudio ihn auf Android im eigenen Audio-Thread aufruft.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <xaudio2.h>

#include <algorithm>
#include <atomic>
#include <mutex>
#include <cstring>
#include <vector>

#include "UwpPlatform.h"
#include "aaudio/AAudio.h"

struct AAudioStreamBuilder {
    int32_t channels = 2, rate = 48000;
    AAudioStream_dataCallback data = nullptr;
    void* dataUser = nullptr;
    AAudioStream_errorCallback error = nullptr;
    void* errorUser = nullptr;
};

struct AAudioStream : public IXAudio2VoiceCallback, public IXAudio2EngineCallback {
    static constexpr int NBUF = 4;        // Puffer in der Warteschlange
    static constexpr int BURST_MS = 10;   // Länge eines Puffers
    IXAudio2* xa = nullptr;
    IXAudio2MasteringVoice* master = nullptr;
    IXAudio2SourceVoice* voice = nullptr;
    int32_t channels = 2, rate = 48000, burst = 480;
    AAudioStream_dataCallback data = nullptr;
    void* dataUser = nullptr;
    AAudioStream_errorCallback error = nullptr;
    void* errorUser = nullptr;
    std::atomic<int32_t> state{AAUDIO_STREAM_STATE_OPEN};
    std::vector<int16_t> buf[NBUF];
    int next = 0;
    std::mutex mu;  // Puffer: Audio-Thread (Nachfüllen) und Hauptthread (Start)

    bool submitOne() {  // nächsten Puffer vom Spiel füllen lassen und anstellen
        std::lock_guard<std::mutex> lk(mu);
        std::vector<int16_t>& b = buf[next];
        next = (next + 1) % NBUF;
        b.assign(size_t(burst) * size_t(channels), 0);
        if (data) data(this, dataUser, b.data(), burst);
        XAUDIO2_BUFFER xb{};
        xb.AudioBytes = UINT32(b.size() * sizeof(int16_t));
        xb.pAudioData = reinterpret_cast<const BYTE*>(b.data());
        return SUCCEEDED(voice->SubmitSourceBuffer(&xb));
    }
    // IXAudio2VoiceCallback
    void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) override {}
    void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnStreamEnd() override {}
    void STDMETHODCALLTYPE OnBufferStart(void*) override {}
    void STDMETHODCALLTYPE OnBufferEnd(void*) override {
        if (state.load() == AAUDIO_STREAM_STATE_STARTED) submitOne();
    }
    void STDMETHODCALLTYPE OnLoopEnd(void*) override {}
    void STDMETHODCALLTYPE OnVoiceError(void*, HRESULT) override { lost(); }
    // IXAudio2EngineCallback
    void STDMETHODCALLTYPE OnProcessingPassStart() override {}
    void STDMETHODCALLTYPE OnProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnCriticalError(HRESULT) override { lost(); }  // z. B. Ausgabegerät weg: das Spiel öffnet neu
    void lost() {
        state.store(AAUDIO_STREAM_STATE_DISCONNECTED);
        if (error) error(this, errorUser, AAUDIO_ERROR_DISCONNECTED);
    }
};

aaudio_result_t AAudio_createStreamBuilder(AAudioStreamBuilder** builder) { *builder = new AAudioStreamBuilder(); return AAUDIO_OK; }
aaudio_result_t AAudioStreamBuilder_delete(AAudioStreamBuilder* b) { delete b; return AAUDIO_OK; }
void AAudioStreamBuilder_setChannelCount(AAudioStreamBuilder* b, int32_t n) { b->channels = n > 0 ? n : 2; }
void AAudioStreamBuilder_setDataCallback(AAudioStreamBuilder* b, AAudioStream_dataCallback cb, void* u) { b->data = cb; b->dataUser = u; }
void AAudioStreamBuilder_setErrorCallback(AAudioStreamBuilder* b, AAudioStream_errorCallback cb, void* u) { b->error = cb; b->errorUser = u; }
void AAudioStreamBuilder_setDirection(AAudioStreamBuilder*, aaudio_direction_t) {}
void AAudioStreamBuilder_setFormat(AAudioStreamBuilder*, aaudio_format_t) {}   // immer 16 Bit
void AAudioStreamBuilder_setPerformanceMode(AAudioStreamBuilder*, aaudio_performance_mode_t) {}
void AAudioStreamBuilder_setSampleRate(AAudioStreamBuilder* b, int32_t r) { b->rate = r > 0 ? r : 48000; }
void AAudioStreamBuilder_setSharingMode(AAudioStreamBuilder*, aaudio_sharing_mode_t) {}

aaudio_result_t AAudioStreamBuilder_openStream(AAudioStreamBuilder* b, AAudioStream** out) {
    *out = nullptr;
    AAudioStream* s = new AAudioStream();
    s->channels = b->channels; s->rate = b->rate;
    s->burst = std::max<int32_t>(64, b->rate * AAudioStream::BURST_MS / 1000);
    s->data = b->data; s->dataUser = b->dataUser; s->error = b->error; s->errorUser = b->errorUser;
    HRESULT hr = XAudio2Create(&s->xa, 0, XAUDIO2_DEFAULT_PROCESSOR);
    if (SUCCEEDED(hr)) { s->xa->RegisterForCallbacks(s); hr = s->xa->CreateMasteringVoice(&s->master); }
    WAVEFORMATEX wf{};
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = WORD(s->channels);
    wf.nSamplesPerSec = DWORD(s->rate);
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = WORD(wf.nChannels * 2);
    wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;
    if (SUCCEEDED(hr)) hr = s->xa->CreateSourceVoice(&s->voice, &wf, 0, XAUDIO2_DEFAULT_FREQ_RATIO, s);
    if (FAILED(hr)) {
        uwp::log("XAudio2 konnte nicht geöffnet werden (0x%08lx)", (unsigned long)hr);
        AAudioStream_close(s);
        return AAUDIO_ERROR_UNAVAILABLE;
    }
    *out = s;
    return AAUDIO_OK;
}
aaudio_result_t AAudioStream_close(AAudioStream* s) {
    if (!s) return AAUDIO_OK;
    s->state.store(AAUDIO_STREAM_STATE_CLOSING);
    if (s->voice) { s->voice->DestroyVoice(); s->voice = nullptr; }  // wartet, bis kein Callback mehr läuft
    if (s->master) { s->master->DestroyVoice(); s->master = nullptr; }
    if (s->xa) { s->xa->UnregisterForCallbacks(s); s->xa->Release(); s->xa = nullptr; }
    delete s;
    return AAUDIO_OK;
}
aaudio_result_t AAudioStream_requestStart(AAudioStream* s) {
    if (!s || !s->voice) return AAUDIO_ERROR_INTERNAL;
    if (s->state.load() == AAUDIO_STREAM_STATE_STARTED) return AAUDIO_OK;
    s->voice->FlushSourceBuffers();
    s->state.store(AAUDIO_STREAM_STATE_STARTED);
    for (int i = 0; i < AAudioStream::NBUF; ++i) s->submitOne();  // Vorlauf
    if (FAILED(s->voice->Start(0))) { s->state.store(AAUDIO_STREAM_STATE_STOPPED); return AAUDIO_ERROR_INTERNAL; }
    return AAUDIO_OK;
}
aaudio_result_t AAudioStream_requestStop(AAudioStream* s) {
    if (!s || !s->voice) return AAUDIO_OK;
    s->state.store(AAUDIO_STREAM_STATE_STOPPED);
    s->voice->Stop(0);
    s->voice->FlushSourceBuffers();
    return AAUDIO_OK;
}
aaudio_stream_state_t AAudioStream_getState(AAudioStream* s) { return s ? s->state.load() : AAUDIO_STREAM_STATE_CLOSED; }
int64_t AAudioStream_getFramesRead(AAudioStream* s) {
    if (!s || !s->voice) return 0;
    XAUDIO2_VOICE_STATE st{};
    s->voice->GetState(&st, 0);
    return int64_t(st.SamplesPlayed);
}
int32_t AAudioStream_getSampleRate(AAudioStream* s) { return s ? s->rate : 48000; }
int32_t AAudioStream_getChannelCount(AAudioStream* s) { return s ? s->channels : 2; }
int32_t AAudioStream_getFramesPerBurst(AAudioStream* s) { return s ? s->burst : 480; }
int32_t AAudioStream_getBufferCapacityInFrames(AAudioStream* s) { return s ? s->burst * AAudioStream::NBUF : 0; }
aaudio_result_t AAudioStream_setBufferSizeInFrames(AAudioStream*, int32_t) { return AAUDIO_OK; }
