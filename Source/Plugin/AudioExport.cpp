#include "AudioExport.h"

#if JUCE_WINDOWS
 #include <windows.h>
 #include <mfapi.h>
 #include <mfidl.h>
 #include <mfreadwrite.h>
 #include <mferror.h>
#endif

namespace AudioExport
{
static bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& buffer, double sr, juce::String& error)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    if (os == nullptr) { error = "Cannot write " + f.getFullPathName(); return false; }
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), sr, (unsigned) buffer.getNumChannels(), 24, {}, 0));
    if (w == nullptr) { error = "WAV writer failed"; return false; }
    os.release();
    return w->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

#if JUCE_WINDOWS
template <typename T> struct ComPtr
{
    T* p = nullptr;
    ~ComPtr() { if (p) p->Release(); }
    T** operator&() { return &p; }
    T* operator->() { return p; }
};

static bool writeMp3MediaFoundation (const juce::File& f, const juce::AudioBuffer<float>& src, double sr, juce::String& error)
{
    // The Windows MP3 encoder accepts 32/44.1/48 kHz, 16-bit PCM input.
    juce::AudioBuffer<float> buffer;
    double outRate = sr;
    if (sr != 44100.0 && sr != 48000.0 && sr != 32000.0)
    {
        outRate = 44100.0;
        const double ratio = sr / outRate;
        const int outLen = (int) (src.getNumSamples() / ratio);
        buffer.setSize (2, outLen);
        for (int ch = 0; ch < 2; ++ch)
        {
            juce::LagrangeInterpolator interp;
            interp.process (ratio, src.getReadPointer (juce::jmin (ch, src.getNumChannels() - 1)), buffer.getWritePointer (ch), outLen);
        }
    }
    else
    {
        buffer.makeCopyOf (src);
        if (buffer.getNumChannels() == 1) { buffer.setSize (2, buffer.getNumSamples(), true); buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples()); }
    }

    // Media Foundation is loaded at run time so the plugin still loads on Windows "N" editions
    HMODULE plat = LoadLibraryW (L"mfplat.dll"), rw = LoadLibraryW (L"mfreadwrite.dll");
    if (plat == nullptr || rw == nullptr)
    {
        error = "Windows Media Foundation is not installed";
        return false;
    }
    using StartupFn = HRESULT (WINAPI*) (ULONG, DWORD);
    using ShutdownFn = HRESULT (WINAPI*) ();
    using SinkWriterFn = HRESULT (WINAPI*) (LPCWSTR, IMFByteStream*, IMFAttributes*, IMFSinkWriter**);
    using MediaTypeFn = HRESULT (WINAPI*) (IMFMediaType**);
    using MemBufferFn = HRESULT (WINAPI*) (DWORD, IMFMediaBuffer**);
    using SampleFn = HRESULT (WINAPI*) (IMFSample**);
    auto pMFStartup = (StartupFn) (void*) GetProcAddress (plat, "MFStartup");
    auto pMFShutdown = (ShutdownFn) (void*) GetProcAddress (plat, "MFShutdown");
    auto pMFCreateMediaType = (MediaTypeFn) (void*) GetProcAddress (plat, "MFCreateMediaType");
    auto pMFCreateMemoryBuffer = (MemBufferFn) (void*) GetProcAddress (plat, "MFCreateMemoryBuffer");
    auto pMFCreateSample = (SampleFn) (void*) GetProcAddress (plat, "MFCreateSample");
    auto pMFCreateSinkWriterFromURL = (SinkWriterFn) (void*) GetProcAddress (rw, "MFCreateSinkWriterFromURL");
    if (! pMFStartup || ! pMFShutdown || ! pMFCreateMediaType || ! pMFCreateMemoryBuffer || ! pMFCreateSample || ! pMFCreateSinkWriterFromURL)
    {
        error = "Windows Media Foundation is incomplete on this system";
        return false;
    }

    HRESULT coHr = CoInitializeEx (nullptr, COINIT_APARTMENTTHREADED);
    bool ok = false;
    if (SUCCEEDED (pMFStartup (MF_VERSION, MFSTARTUP_FULL)))
    {
        f.deleteFile();
        ComPtr<IMFSinkWriter> writer;
        ComPtr<IMFMediaType> outType, inType;
        DWORD stream = 0;
        const UINT32 rate = (UINT32) outRate;
        HRESULT hr = pMFCreateSinkWriterFromURL (f.getFullPathName().toWideCharPointer(), nullptr, nullptr, &writer);
        if (SUCCEEDED (hr)) hr = pMFCreateMediaType (&outType);
        if (SUCCEEDED (hr)) hr = outType->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio);
        if (SUCCEEDED (hr)) hr = outType->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_MP3);
        if (SUCCEEDED (hr)) hr = outType->SetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
        if (SUCCEEDED (hr)) hr = outType->SetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, 2);
        if (SUCCEEDED (hr)) hr = outType->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 320000 / 8);
        if (SUCCEEDED (hr)) hr = writer->AddStream (outType.p, &stream);
        if (SUCCEEDED (hr)) hr = pMFCreateMediaType (&inType);
        if (SUCCEEDED (hr)) hr = inType->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio);
        if (SUCCEEDED (hr)) hr = inType->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_PCM);
        if (SUCCEEDED (hr)) hr = inType->SetUINT32 (MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
        if (SUCCEEDED (hr)) hr = inType->SetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
        if (SUCCEEDED (hr)) hr = inType->SetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, 2);
        if (SUCCEEDED (hr)) hr = inType->SetUINT32 (MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
        if (SUCCEEDED (hr)) hr = inType->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, rate * 4);
        if (SUCCEEDED (hr)) hr = writer->SetInputMediaType (stream, inType.p, nullptr);
        if (SUCCEEDED (hr)) hr = writer->BeginWriting();

        const int chunk = 4096;
        const int total = buffer.getNumSamples();
        for (int pos = 0; SUCCEEDED (hr) && pos < total; pos += chunk)
        {
            const int n = juce::jmin (chunk, total - pos);
            ComPtr<IMFMediaBuffer> mb;
            ComPtr<IMFSample> sample;
            hr = pMFCreateMemoryBuffer ((DWORD) (n * 4), &mb);
            BYTE* data = nullptr;
            if (SUCCEEDED (hr)) hr = mb->Lock (&data, nullptr, nullptr);
            if (SUCCEEDED (hr))
            {
                auto* out = reinterpret_cast<int16_t*> (data);
                for (int i = 0; i < n; ++i)
                    for (int ch = 0; ch < 2; ++ch)
                        *out++ = (int16_t) juce::jlimit (-32768, 32767, (int) std::lround (buffer.getSample (ch, pos + i) * 32767.0f));
                mb->Unlock();
                hr = mb->SetCurrentLength ((DWORD) (n * 4));
            }
            if (SUCCEEDED (hr)) hr = pMFCreateSample (&sample);
            if (SUCCEEDED (hr)) hr = sample->AddBuffer (mb.p);
            if (SUCCEEDED (hr)) hr = sample->SetSampleTime ((LONGLONG) (pos * 10000000.0 / outRate));
            if (SUCCEEDED (hr)) hr = sample->SetSampleDuration ((LONGLONG) (n * 10000000.0 / outRate));
            if (SUCCEEDED (hr)) hr = writer->WriteSample (stream, sample.p);
        }
        if (SUCCEEDED (hr)) hr = writer->Finalize();
        ok = SUCCEEDED (hr);
        if (! ok) error = "Media Foundation MP3 encoder error 0x" + juce::String::toHexString ((int) hr);
        pMFShutdown();
    }
    else error = "Media Foundation is not available";
    if (SUCCEEDED (coHr)) CoUninitialize();
    return ok;
}
#endif

static bool writeMp3Lame (const juce::File& f, const juce::AudioBuffer<float>& buffer, double sr, juce::String& error)
{
   #if JUCE_USE_LAME_AUDIO_FORMAT
    juce::File lame;
   #if JUCE_WINDOWS
    const char* sep = ";"; const char* exe = "lame.exe";
   #else
    const char* sep = ":"; const char* exe = "lame";
   #endif
    for (auto dir : juce::StringArray::fromTokens (juce::SystemStats::getEnvironmentVariable ("PATH", {}), sep, {}))
    {
        auto c = juce::File (dir).getChildFile (exe);
        if (c.existsAsFile()) { lame = c; break; }
    }
    if (! lame.existsAsFile()) { error = "No 'lame' encoder found on PATH"; return false; }
    juce::LAMEEncoderAudioFormat fmt (lame);
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (os.get(), sr, 2, 16, {}, 10 /* 320 kbps */));
    if (w == nullptr) { error = "LAME writer failed"; return false; }
    os.release();
    return w->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
   #else
    juce::ignoreUnused (f, buffer, sr);
    error = "MP3 encoding is not available on this platform";
    return false;
   #endif
}

juce::File write (const juce::File& target, const juce::AudioBuffer<float>& buffer, double sr, juce::String& error)
{
    if (target.hasFileExtension ("mp3"))
    {
       #if JUCE_WINDOWS
        if (writeMp3MediaFoundation (target, buffer, sr, error)) return target;
       #endif
        if (writeMp3Lame (target, buffer, sr, error)) return target;
        auto wav = target.withFileExtension ("wav");
        juce::String e2;
        if (writeWav (wav, buffer, sr, e2)) { error = error + " - saved as WAV instead."; return wav; }
        error = e2;
        return {};
    }
    auto wav = target.hasFileExtension ("wav") ? target : target.withFileExtension ("wav");
    if (writeWav (wav, buffer, sr, error)) return wav;
    return {};
}
} // namespace AudioExport
