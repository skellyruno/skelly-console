#pragma once

#ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
  #define NOMINMAX
#endif

#include <windows.h>
#include <unknwn.h>
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

#include "SkellySharedMemory.h"

#if defined(SKELLY_USE_OFFICIAL_ASIO_HEADERS) && SKELLY_USE_OFFICIAL_ASIO_HEADERS
  #include "asio.h"
  #include "iasiodrv.h"
#else
  // ABI-compatible Steinberg ASIO 2.3 types for Windows x64 (allows building SkellyASIO64.dll
  // out of the box without requiring external Steinberg SDK download).
  using ASIOBool       = long;
  using ASIOError      = long;
  using ASIOSampleRate = double;
  using ASIOSampleType = long;

  enum : ASIOBool { ASIOFalse = 0, ASIOTrue = 1 };

  enum : ASIOError
  {
      ASE_OK               = 0,
      ASE_SUCCESS          = 0x3f4847a0,
      ASE_NotPresent       = -1000,
      ASE_HWMalfunction    = -999,
      ASE_InvalidParameter = -998,
      ASE_InvalidMode      = -997,
      ASE_SPNotAdvancing   = -996,
      ASE_NoClock          = -995,
      ASE_NoMemory         = -994
  };

  enum : ASIOSampleType
  {
      ASIOSTInt32LSB   = 18,
      ASIOSTFloat32LSB = 19
  };

  struct ASIOSamples   { unsigned long hi; unsigned long lo; };
  struct ASIOTimeStamp { unsigned long hi; unsigned long lo; };

  struct ASIOClockSource
  {
      long index;
      long associatedChannel;
      long associatedGroup;
      ASIOBool isCurrentSource;
      char name[32];
  };

  struct ASIOChannelInfo
  {
      long channel;
      ASIOBool isInput;
      ASIOBool isActive;
      long channelGroup;
      ASIOSampleType type;
      char name[32];
  };

  struct ASIOBufferInfo
  {
      ASIOBool isInput;
      long channelNum;
      void* buffers[2];
  };

  struct ASIOTime;

  struct ASIOCallbacks
  {
      void (*bufferSwitch)(long doubleBufferIndex, ASIOBool directProcess);
      void (*sampleRateDidChange)(ASIOSampleRate sRate);
      long (*asioMessage)(long selector, long value, void* message, double* opt);
      ASIOTime* (*bufferSwitchTimeInfo)(ASIOTime* params, long doubleBufferIndex, ASIOBool directProcess);
  };

  enum
  {
      kAsioSelectorSupported = 1,
      kAsioEngineVersion     = 2,
      kAsioResetRequest      = 3,
      kAsioBufferSizeChange  = 4,
      kAsioSupportsTimeInfo  = 7
  };

  // Note: Steinberg's IASIO uses __thiscall on x86 / standard C++ vtable on x64.
  interface IASIO : public IUnknown
  {
      virtual ASIOBool init(void* sysHandle) = 0;
      virtual void getDriverName(char* name) = 0;
      virtual long getDriverVersion() = 0;
      virtual void getErrorMessage(char* string) = 0;
      virtual ASIOError start() = 0;
      virtual ASIOError stop() = 0;
      virtual ASIOError getChannels(long* numInputChannels, long* numOutputChannels) = 0;
      virtual ASIOError getLatencies(long* inputLatency, long* outputLatency) = 0;
      virtual ASIOError getBufferSize(long* minSize, long* maxSize, long* preferredSize, long* granularity) = 0;
      virtual ASIOError canSampleRate(ASIOSampleRate sampleRate) = 0;
      virtual ASIOError getSampleRate(ASIOSampleRate* sampleRate) = 0;
      virtual ASIOError setSampleRate(ASIOSampleRate sampleRate) = 0;
      virtual ASIOError getClockSources(ASIOClockSource* clocks, long* numSources) = 0;
      virtual ASIOError setClockSource(long reference) = 0;
      virtual ASIOError getSamplePosition(ASIOSamples* sPos, ASIOTimeStamp* tStamp) = 0;
      virtual ASIOError getChannelInfo(ASIOChannelInfo* info) = 0;
      virtual ASIOError createBuffers(ASIOBufferInfo* bufferInfos, long numChannels, long bufferSize, ASIOCallbacks* callbacks) = 0;
      virtual ASIOError disposeBuffers() = 0;
      virtual ASIOError controlPanel() = 0;
      virtual ASIOError future(long selector, void* opt) = 0;
      virtual ASIOError outputReady() = 0;
  };
#endif

// {8F4A9C12-6E3B-4D7A-9B21-534B454C4C59}
static const CLSID CLSID_SkellyConsoleASIO =
{ 0x8f4a9c12, 0x6e3b, 0x4d7a, { 0x9b, 0x21, 0x53, 0x4b, 0x45, 0x4c, 0x4c, 0x59 } };

class SkellyAsioDriver final : public IASIO
{
public:
    SkellyAsioDriver();
    ~SkellyAsioDriver();

    // IUnknown
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) override;
    ULONG   STDMETHODCALLTYPE AddRef() override;
    ULONG   STDMETHODCALLTYPE Release() override;

    // IASIO
    ASIOBool  init(void* sysHandle) override;
    void      getDriverName(char* name) override;
    long      getDriverVersion() override;
    void      getErrorMessage(char* string) override;
    ASIOError start() override;
    ASIOError stop() override;
    ASIOError getChannels(long* numInputChannels, long* numOutputChannels) override;
    ASIOError getLatencies(long* inputLatency, long* outputLatency) override;
    ASIOError getBufferSize(long* minSize, long* maxSize, long* preferredSize, long* granularity) override;
    ASIOError canSampleRate(ASIOSampleRate sampleRate) override;
    ASIOError getSampleRate(ASIOSampleRate* sampleRate) override;
    ASIOError setSampleRate(ASIOSampleRate sampleRate) override;
    ASIOError getClockSources(ASIOClockSource* clocks, long* numSources) override;
    ASIOError setClockSource(long reference) override;
    ASIOError getSamplePosition(ASIOSamples* sPos, ASIOTimeStamp* tStamp) override;
    ASIOError getChannelInfo(ASIOChannelInfo* info) override;
    ASIOError createBuffers(ASIOBufferInfo* bufferInfos, long numChannels, long bufferSize, ASIOCallbacks* callbacks) override;
    ASIOError disposeBuffers() override;
    ASIOError controlPanel() override;
    ASIOError future(long selector, void* opt) override;
    ASIOError outputReady() override;

private:
    void audioWorkerLoop();

    std::atomic<ULONG> refCount { 1 };
    skelly::bridge::SharedAudioBridge bridge;

    double currentSampleRate = 48000.0;
    long   currentBufferSize = 128;
    char   lastError[128]    = {};

    struct ActiveChannel
    {
        bool isInput = false;
        long channelIndex = 0;
        std::vector<float> buf[2];
    };

    std::vector<ActiveChannel> activeChannels;
    ASIOCallbacks* dawCallbacks = nullptr;

    std::atomic<bool> running { false };
    std::atomic<uint64_t> samplePosition { 0 };
    std::atomic<uint64_t> lastTimestampNs { 0 };
    std::thread workerThread;
};
