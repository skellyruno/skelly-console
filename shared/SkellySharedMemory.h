#pragma once

#include "SkellyBridgeProtocol.h"

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#endif

#include <cstring>

namespace skelly::bridge
{
    class SharedAudioBridge
    {
    public:
        SharedAudioBridge() = default;
        ~SharedAudioBridge() { close(); }

        SharedAudioBridge(const SharedAudioBridge&) = delete;
        SharedAudioBridge& operator=(const SharedAudioBridge&) = delete;

        bool openOrCreate(bool isHost)
        {
            close();
            isHostOwner = isHost;

        #ifdef _WIN32
            const DWORD sizeHigh = static_cast<DWORD>((sizeof(SharedAudioBlock) >> 32) & 0xFFFFFFFFull);
            const DWORD sizeLow  = static_cast<DWORD>(sizeof(SharedAudioBlock) & 0xFFFFFFFFull);

            mappingHandle = ::CreateFileMappingW(
                INVALID_HANDLE_VALUE,
                nullptr,
                PAGE_READWRITE,
                sizeHigh,
                sizeLow,
                kSharedMemoryName);

            if (mappingHandle == nullptr)
                return false;

            const bool alreadyExisted = (::GetLastError() == ERROR_ALREADY_EXISTS);

            block = static_cast<SharedAudioBlock*>(::MapViewOfFile(
                mappingHandle,
                FILE_MAP_ALL_ACCESS,
                0, 0,
                sizeof(SharedAudioBlock)));

            if (block == nullptr)
            {
                close();
                return false;
            }

            if (!alreadyExisted || block->magic != kProtocolMagic || block->version != kProtocolVersion)
            {
                std::memset(block, 0, sizeof(SharedAudioBlock));
                block->magic             = kProtocolMagic;
                block->version           = kProtocolVersion;
                block->sampleRate.store(48000u, std::memory_order_relaxed);
                block->bufferFrames.store(128u, std::memory_order_relaxed);
                block->numInputChannels.store(kMaxChannels, std::memory_order_relaxed);
                block->numOutputChannels.store(kMaxChannels, std::memory_order_relaxed);
            }

            hostReadyEvt = ::CreateEventW(nullptr, FALSE, FALSE, kHostReadyEvent);
            dawDoneEvt   = ::CreateEventW(nullptr, FALSE, FALSE, kDawDoneEvent);

            if (isHost)
            {
                block->hostActive.store(1u, std::memory_order_release);
                block->hostHeartbeatMs.store(::GetTickCount64(), std::memory_order_relaxed);
            }
            return true;
        #else
            // Non-Windows fallback (in-process stub for macOS/Linux development)
            localFallback = new SharedAudioBlock{};
            localFallback->magic   = kProtocolMagic;
            localFallback->version = kProtocolVersion;
            localFallback->sampleRate.store(48000u, std::memory_order_relaxed);
            localFallback->bufferFrames.store(128u, std::memory_order_relaxed);
            localFallback->numInputChannels.store(kMaxChannels, std::memory_order_relaxed);
            localFallback->numOutputChannels.store(kMaxChannels, std::memory_order_relaxed);
            block = localFallback;
            return true;
        #endif
        }

        void close()
        {
        #ifdef _WIN32
            if (block != nullptr)
            {
                if (isHostOwner)
                    block->hostActive.store(0u, std::memory_order_release);
                else
                    block->dawConnected.store(0u, std::memory_order_release);

                ::UnmapViewOfFile(block);
                block = nullptr;
            }
            if (hostReadyEvt != nullptr)  { ::CloseHandle(hostReadyEvt);  hostReadyEvt  = nullptr; }
            if (dawDoneEvt != nullptr)    { ::CloseHandle(dawDoneEvt);    dawDoneEvt    = nullptr; }
            if (mappingHandle != nullptr) { ::CloseHandle(mappingHandle); mappingHandle = nullptr; }
        #else
            delete localFallback;
            localFallback = nullptr;
            block = nullptr;
        #endif
        }

        SharedAudioBlock* get() const noexcept { return block; }
        bool isOpen() const noexcept { return block != nullptr; }

        void signalHostReady() const noexcept
        {
        #ifdef _WIN32
            if (hostReadyEvt != nullptr)
                ::SetEvent(hostReadyEvt);
        #endif
        }

        void signalDawDone() const noexcept
        {
        #ifdef _WIN32
            if (dawDoneEvt != nullptr)
                ::SetEvent(dawDoneEvt);
        #endif
        }

        bool waitForHostReady(uint32_t timeoutMs) const noexcept
        {
        #ifdef _WIN32
            if (hostReadyEvt == nullptr) return false;
            return ::WaitForSingleObject(hostReadyEvt, timeoutMs) == WAIT_OBJECT_0;
        #else
            (void) timeoutMs;
            return false;
        #endif
        }

        bool waitForDawDone(uint32_t timeoutMs) const noexcept
        {
        #ifdef _WIN32
            if (dawDoneEvt == nullptr) return false;
            return ::WaitForSingleObject(dawDoneEvt, timeoutMs) == WAIT_OBJECT_0;
        #else
            (void) timeoutMs;
            return false;
        #endif
        }

        void updateHostHeartbeat() const noexcept
        {
        #ifdef _WIN32
            if (block != nullptr)
                block->hostHeartbeatMs.store(::GetTickCount64(), std::memory_order_relaxed);
        #endif
        }

        bool isHostAlive(uint64_t staleMs = 1500ull) const noexcept
        {
            if (block == nullptr) return false;
            if (block->hostActive.load(std::memory_order_acquire) == 0u) return false;
        #ifdef _WIN32
            const uint64_t now = ::GetTickCount64();
            const uint64_t last = block->hostHeartbeatMs.load(std::memory_order_relaxed);
            return (now >= last) && ((now - last) < staleMs);
        #else
            (void) staleMs;
            return true;
        #endif
        }

    private:
        SharedAudioBlock* block = nullptr;
        bool isHostOwner = false;

    #ifdef _WIN32
        HANDLE mappingHandle = nullptr;
        HANDLE hostReadyEvt  = nullptr;
        HANDLE dawDoneEvt    = nullptr;
    #else
        SharedAudioBlock* localFallback = nullptr;
    #endif
    };
} // namespace skelly::bridge
