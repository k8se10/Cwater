// Plays sound.hpp's mixer on Windows, through XAudio2
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#pragma comment(lib, "xaudio2.lib")
#pragma comment(lib, "ole32.lib")
#include <windows.h>
#include <xaudio2.h>
#include "sound.hpp"
namespace cwater::sound {
class Player : IXAudio2VoiceCallback
{
public:
    bool Open() { if (voice_) return true; CoInitializeEx(nullptr, COINIT_MULTITHREADED); if (FAILED(XAudio2Create(&x_))) return false; WAVEFORMATEX f{ WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0 }; if (FAILED(x_->CreateMasteringVoice(&out_)) || FAILED(x_->CreateSourceVoice(&voice_, &f, 0, 2, this))) { Close(); return false; } for (int i = 0; i < 3; ++i) Next(i); return SUCCEEDED(voice_->Start()); }
    void Close() { if (voice_) voice_->DestroyVoice(); voice_ = nullptr; if (out_) out_->DestroyVoice(); out_ = nullptr; if (x_) x_->Release(); x_ = nullptr; }
private:
    static constexpr int kFrames = 480; IXAudio2* x_ = nullptr; IXAudio2MasteringVoice* out_ = nullptr; IXAudio2SourceVoice* voice_ = nullptr; float ring_[3][kFrames * 2] = {};
    void Next(size_t i) { memset(ring_[i], 0, sizeof ring_[i]); g_mixer.Mix(ring_[i], kFrames, 48000); XAUDIO2_BUFFER b{}; b.AudioBytes = sizeof ring_[i]; b.pAudioData = reinterpret_cast<const BYTE*>(ring_[i]); b.pContext = reinterpret_cast<void*>(i); if (voice_) voice_->SubmitSourceBuffer(&b); }
    void STDMETHODCALLTYPE OnBufferEnd(void* i) override { Next(reinterpret_cast<size_t>(i)); } void STDMETHODCALLTYPE OnBufferStart(void*) override {} void STDMETHODCALLTYPE OnLoopEnd(void*) override {} void STDMETHODCALLTYPE OnStreamEnd() override {} void STDMETHODCALLTYPE OnVoiceError(void*, HRESULT) override {} void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) override {} void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() override {}
};
} // namespace cwater::sound
