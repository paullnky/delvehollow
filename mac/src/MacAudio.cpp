// Mac: AAudio (so wie das Spiel es benutzt) mit Core Audio. Eine Ausgabe-Einheit auf dem Standard-Ausgabegerät, 16 Bit, mit
// der vom Spiel gewünschten Rate und Kanalzahl; an das Gerät passt Core Audio selbst an und folgt auch einem Wechsel der
// Ausgabe (Kopfhörer, Lautsprecher). Der Daten-Callback des Spiels füllt die Puffer im Audio-Thread von Core Audio, so wie
// AAudio ihn auf Android im eigenen Audio-Thread aufruft.
#include <AudioToolbox/AudioToolbox.h>
#include <AudioUnit/AudioUnit.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>

#include "MacPlatform.h"
#include "aaudio/AAudio.h"

struct AAudioStreamBuilder {
    int32_t channels = 2, rate = 48000;
    AAudioStream_dataCallback data = nullptr;
    void* dataUser = nullptr;
    AAudioStream_errorCallback error = nullptr;
    void* errorUser = nullptr;
};

struct AAudioStream {
    static constexpr int32_t BURST = 512;  // übliche Blockgröße von Core Audio (das Spiel mischt jede Länge)
    AudioUnit unit = nullptr;
    bool initialized = false;
    int32_t channels = 2, rate = 48000;
    AAudioStream_dataCallback data = nullptr;
    void* dataUser = nullptr;
    AAudioStream_errorCallback error = nullptr;
    void* errorUser = nullptr;
    std::atomic<int32_t> state{AAUDIO_STREAM_STATE_OPEN};
    std::atomic<int64_t> frames{0};
};

#ifdef DVH_DEV
// Testhilfen (nur Entwickler-Builds): mit der Umgebungsvariablen DVH_MUTE=1 läuft die ganze Kette, aber es kommt kein Ton aus
// dem Rechner; dvhMacAudioStat liefert, wie viele Abtastwerte Core Audio abgeholt hat und den lautesten Wert seit der
// letzten Abfrage (zeigt, dass das Spiel wirklich Ton liefert).
static std::atomic<long long> g_devFrames{0};
static std::atomic<int> g_devPeak{0};
static const bool g_devMute = std::getenv("DVH_MUTE") != nullptr;
void dvhMacAudioStat(long long* frames, int* peak) { *frames = g_devFrames.load(); *peak = g_devPeak.exchange(0); }
#endif

static OSStatus dvhRender(void* ref, AudioUnitRenderActionFlags*, const AudioTimeStamp*, UInt32, UInt32 nFrames, AudioBufferList* io) {
    AAudioStream* s = static_cast<AAudioStream*>(ref);
    if (!io || io->mNumberBuffers < 1 || !io->mBuffers[0].mData) return noErr;
    const UInt32 want = nFrames * UInt32(s->channels) * UInt32(sizeof(int16_t));
    const UInt32 have = io->mBuffers[0].mDataByteSize;
    std::memset(io->mBuffers[0].mData, 0, have);
    if (have >= want && s->data && s->state.load(std::memory_order_relaxed) == AAUDIO_STREAM_STATE_STARTED)
        s->data(s, s->dataUser, io->mBuffers[0].mData, int32_t(nFrames));
    s->frames.fetch_add(int64_t(nFrames), std::memory_order_relaxed);
#ifdef DVH_DEV
    {
        const int16_t* p = static_cast<const int16_t*>(io->mBuffers[0].mData);
        int pk = g_devPeak.load(std::memory_order_relaxed);
        for (UInt32 i = 0; i < have / 2; ++i) { const int v = p[i] < 0 ? -int(p[i]) : int(p[i]); if (v > pk) pk = v; }
        g_devPeak.store(pk, std::memory_order_relaxed);
        g_devFrames.fetch_add((long long)nFrames, std::memory_order_relaxed);
        if (g_devMute) std::memset(io->mBuffers[0].mData, 0, have);
    }
#endif
    return noErr;
}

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
    s->data = b->data; s->dataUser = b->dataUser; s->error = b->error; s->errorUser = b->errorUser;

    AudioComponentDescription desc{};
    desc.componentType = kAudioUnitType_Output;
    desc.componentSubType = kAudioUnitSubType_DefaultOutput;
    desc.componentManufacturer = kAudioUnitManufacturer_Apple;
    AudioComponent comp = AudioComponentFindNext(nullptr, &desc);
    OSStatus st = comp ? AudioComponentInstanceNew(comp, &s->unit) : OSStatus(-1);

    AudioStreamBasicDescription fmt{};
    fmt.mSampleRate = double(s->rate);
    fmt.mFormatID = kAudioFormatLinearPCM;
    fmt.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked | kAudioFormatFlagsNativeEndian;
    fmt.mChannelsPerFrame = UInt32(s->channels);
    fmt.mBitsPerChannel = 16;
    fmt.mBytesPerFrame = UInt32(s->channels) * 2;
    fmt.mFramesPerPacket = 1;
    fmt.mBytesPerPacket = fmt.mBytesPerFrame;
    if (st == noErr) st = AudioUnitSetProperty(s->unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt, sizeof fmt);
    AURenderCallbackStruct cb{};
    cb.inputProc = dvhRender;
    cb.inputProcRefCon = s;
    if (st == noErr) st = AudioUnitSetProperty(s->unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb);
    if (st == noErr) { st = AudioUnitInitialize(s->unit); s->initialized = st == noErr; }
    if (st != noErr) {
        mac::log("Core Audio konnte nicht geöffnet werden (%d)", int(st));
        AAudioStream_close(s);
        return AAUDIO_ERROR_UNAVAILABLE;
    }
    *out = s;
    return AAUDIO_OK;
}
aaudio_result_t AAudioStream_close(AAudioStream* s) {
    if (!s) return AAUDIO_OK;
    s->state.store(AAUDIO_STREAM_STATE_CLOSING);
    if (s->unit) {
        AudioOutputUnitStop(s->unit);                       // kehrt zurück, wenn kein Callback mehr läuft
        if (s->initialized) AudioUnitUninitialize(s->unit);
        AudioComponentInstanceDispose(s->unit);
        s->unit = nullptr;
    }
    delete s;
    return AAUDIO_OK;
}
aaudio_result_t AAudioStream_requestStart(AAudioStream* s) {
    if (!s || !s->unit) return AAUDIO_ERROR_INTERNAL;
    if (s->state.load() == AAUDIO_STREAM_STATE_STARTED) return AAUDIO_OK;
    s->state.store(AAUDIO_STREAM_STATE_STARTED);
    const OSStatus st = AudioOutputUnitStart(s->unit);
    if (st != noErr) {
        mac::log("Core Audio: Start fehlgeschlagen (%d)", int(st));
        s->state.store(AAUDIO_STREAM_STATE_STOPPED);
        return AAUDIO_ERROR_INTERNAL;
    }
    return AAUDIO_OK;
}
aaudio_result_t AAudioStream_requestStop(AAudioStream* s) {
    if (!s || !s->unit) return AAUDIO_OK;
    s->state.store(AAUDIO_STREAM_STATE_STOPPED);
    AudioOutputUnitStop(s->unit);
    return AAUDIO_OK;
}
aaudio_stream_state_t AAudioStream_getState(AAudioStream* s) { return s ? s->state.load() : AAUDIO_STREAM_STATE_CLOSED; }
int64_t AAudioStream_getFramesRead(AAudioStream* s) { return s ? s->frames.load() : 0; }
int32_t AAudioStream_getSampleRate(AAudioStream* s) { return s ? s->rate : 48000; }
int32_t AAudioStream_getChannelCount(AAudioStream* s) { return s ? s->channels : 2; }
int32_t AAudioStream_getFramesPerBurst(AAudioStream* s) { return s ? AAudioStream::BURST : 512; }
int32_t AAudioStream_getBufferCapacityInFrames(AAudioStream* s) { return s ? AAudioStream::BURST * 4 : 0; }
aaudio_result_t AAudioStream_setBufferSizeInFrames(AAudioStream*, int32_t) { return AAUDIO_OK; }
