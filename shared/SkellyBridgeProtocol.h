#pragma once

#include <atomic>
#include <cstdint>

namespace skelly::bridge
{
    static constexpr uint32_t kProtocolMagic     = 0x534B434Eu; // "SKCN"
    static constexpr uint32_t kProtocolVersion   = 1u;
    static constexpr uint32_t kMaxChannels       = 8u;
    static constexpr uint32_t kMaxBufferFrames   = 4096u;
    static constexpr uint32_t kNumDoubleBuffers  = 2u;

    static constexpr wchar_t kSharedMemoryName[] = L"Local\\SkellyConsole_SharedAudio_v1";
    static constexpr wchar_t kHostReadyEvent[]   = L"Local\\SkellyConsole_Evt_HostReady_v1";
    static constexpr wchar_t kDawDoneEvent[]     = L"Local\\SkellyConsole_Evt_DawDone_v1";

    // Fixed-layout shared memory block mapped by both SkellyConsole.exe and SkellyASIO64.dll.
    // All cross-process fields use lock-free atomics (standard-layout, trivially copyable).
    struct alignas(64) SharedAudioBlock
    {
        uint32_t magic;
        uint32_t version;

        std::atomic<uint32_t> hostActive;        // 1 while SkellyConsole audio engine is running
        std::atomic<uint32_t> dawConnected;      // 1 while SkellyASIO64.dll is active in a DAW
        std::atomic<uint64_t> hostHeartbeatMs;   // GetTickCount64() updated by host

        std::atomic<uint32_t> sampleRate;        // e.g. 44100, 48000, 96000
        std::atomic<uint32_t> bufferFrames;      // Active block size (e.g. 128, 256)
        std::atomic<uint32_t> numInputChannels;  // Up to kMaxChannels
        std::atomic<uint32_t> numOutputChannels; // Up to kMaxChannels

        std::atomic<uint32_t> activeBufferIndex; // 0 or 1 (flipped each hardware callback)
        std::atomic<uint64_t> frameCounter;      // Monotonic buffer counter
        std::atomic<uint32_t> xrunCount;         // Missed deadline counter for diagnostics

        // Processed inputs (post-Print VST3 Inserts) -> sent to DAW inputs
        alignas(32) float hostToDaw[kNumDoubleBuffers][kMaxChannels][kMaxBufferFrames];

        // DAW playback outputs -> returned to Skelly Console Monitor Bus
        alignas(32) float dawToHost[kNumDoubleBuffers][kMaxChannels][kMaxBufferFrames];
    };
} // namespace skelly::bridge
