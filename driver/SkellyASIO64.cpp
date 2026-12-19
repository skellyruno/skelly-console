#include "SkellyASIO64.h"

#include <avrt.h>
#include <mmsystem.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>

namespace
{
    HMODULE g_moduleHandle = nullptr;
    std::atomic<long> g_dllRefCount { 0 };

    constexpr wchar_t kAsioRegPath[]  = L"SOFTWARE\\ASIO\\Skelly Console";
    constexpr wchar_t kClsidString[]  = L"{8F4A9C12-6E3B-4D7A-9B21-534B454C4C59}";
    constexpr wchar_t kDriverDesc[]   = L"Skelly Console";

    uint64_t nowNanoseconds() noexcept
    {
        LARGE_INTEGER freq{}, counter{};
        ::QueryPerformanceFrequency(&freq);
        ::QueryPerformanceCounter(&counter);
        if (freq.QuadPart <= 0) return 0;
        return static_cast<uint64_t>((static_cast<double>(counter.QuadPart) * 1e9) / static_cast<double>(freq.QuadPart));
    }

    class SkellyClassFactory final : public IClassFactory
    {
    public:
        SkellyClassFactory()  { g_dllRefCount.fetch_add(1); }
        ~SkellyClassFactory() { g_dllRefCount.fetch_sub(1); }

        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
        {
            if (ppv == nullptr) return E_POINTER;
            if (riid == IID_IUnknown || riid == IID_IClassFactory)
            {
                *ppv = static_cast<IClassFactory*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;
            return E_NOINTERFACE;
        }

        ULONG STDMETHODCALLTYPE AddRef() override { return refCount.fetch_add(1) + 1; }
        ULONG STDMETHODCALLTYPE Release() override
        {
            const ULONG c = refCount.fetch_sub(1) - 1;
            if (c == 0) delete this;
            return c;
        }

        HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppv) override
        {
            if (pUnkOuter != nullptr) return CLASS_E_NOAGGREGATION;
            auto* drv = new (std::nothrow) SkellyAsioDriver();
            if (drv == nullptr) return E_OUTOFMEMORY;
            const HRESULT hr = drv->QueryInterface(riid, ppv);
            drv->Release();
            return hr;
        }

        HRESULT STDMETHODCALLTYPE LockServer(BOOL fLock) override
        {
            if (fLock) g_dllRefCount.fetch_add(1);
            else       g_dllRefCount.fetch_sub(1);
            return S_OK;
        }

    private:
        std::atomic<ULONG> refCount { 1 };
    };
} // namespace

// ============================================================================
// SkellyAsioDriver implementation
// ============================================================================
SkellyAsioDriver::SkellyAsioDriver()
{
    g_dllRefCount.fetch_add(1);
    std::snprintf(lastError, sizeof(lastError), "No error");
}

SkellyAsioDriver::~SkellyAsioDriver()
{
    stop();
    disposeBuffers();
    bridge.close();
    g_dllRefCount.fetch_sub(1);
}

HRESULT STDMETHODCALLTYPE SkellyAsioDriver::QueryInterface(REFIID riid, void** ppvObject)
{
    if (ppvObject == nullptr) return E_POINTER;
    if (riid == IID_IUnknown || riid == CLSID_SkellyConsoleASIO)
    {
        *ppvObject = static_cast<IASIO*>(this);
        AddRef();
        return S_OK;
    }
    *ppvObject = nullptr;
    return E_NOINTERFACE;
}

ULONG STDMETHODCALLTYPE SkellyAsioDriver::AddRef()  { return refCount.fetch_add(1) + 1; }
ULONG STDMETHODCALLTYPE SkellyAsioDriver::Release()
{
    const ULONG c = refCount.fetch_sub(1) - 1;
    if (c == 0) delete this;
    return c;
}

ASIOBool SkellyAsioDriver::init(void* /*sysHandle*/)
{
    if (!bridge.openOrCreate(false))
    {
        std::snprintf(lastError, sizeof(lastError), "Failed to open Skelly Console shared audio bridge");
        return ASIOFalse;
    }

    if (auto* blk = bridge.get())
    {
        const uint32_t sr = blk->sampleRate.load(std::memory_order_acquire);
        const uint32_t bs = blk->bufferFrames.load(std::memory_order_acquire);
        if (sr >= 44100 && sr <= 192000) currentSampleRate = static_cast<double>(sr);
        if (bs >= 32 && bs <= skelly::bridge::kMaxBufferFrames) currentBufferSize = static_cast<long>(bs);
        blk->dawConnected.store(1u, std::memory_order_release);
    }
    return ASIOTrue;
}

void SkellyAsioDriver::getDriverName(char* name)
{
    if (name != nullptr) std::strncpy(name, "Skelly Console", 31);
}

long SkellyAsioDriver::getDriverVersion() { return 100; }

void SkellyAsioDriver::getErrorMessage(char* string)
{
    if (string != nullptr) std::strncpy(string, lastError, 123);
}

ASIOError SkellyAsioDriver::getChannels(long* numInputChannels, long* numOutputChannels)
{
    if (numInputChannels)  *numInputChannels  = static_cast<long>(skelly::bridge::kMaxChannels);
    if (numOutputChannels) *numOutputChannels = static_cast<long>(skelly::bridge::kMaxChannels);
    return ASE_OK;
}

ASIOError SkellyAsioDriver::getLatencies(long* inputLatency, long* outputLatency)
{
    if (inputLatency)  *inputLatency  = currentBufferSize;
    if (outputLatency) *outputLatency = currentBufferSize;
    return ASE_OK;
}

ASIOError SkellyAsioDriver::getBufferSize(long* minSize, long* maxSize, long* preferredSize, long* granularity)
{
    if (auto* blk = bridge.get())
    {
        const uint32_t bs = blk->bufferFrames.load(std::memory_order_acquire);
        if (bs >= 32 && bs <= skelly::bridge::kMaxBufferFrames)
            currentBufferSize = static_cast<long>(bs);
    }
    if (minSize)       *minSize       = 32;
    if (maxSize)       *maxSize       = static_cast<long>(skelly::bridge::kMaxBufferFrames);
    if (preferredSize) *preferredSize = currentBufferSize;
    if (granularity)   *granularity   = 32;
    return ASE_OK;
}

ASIOError SkellyAsioDriver::canSampleRate(ASIOSampleRate sr)
{
    const long r = static_cast<long>(sr + 0.5);
    if (r == 44100 || r == 48000 || r == 88200 || r == 96000 || r == 192000)
        return ASE_OK;
    return ASE_NoClock;
}

ASIOError SkellyAsioDriver::getSampleRate(ASIOSampleRate* sr)
{
    if (auto* blk = bridge.get())
    {
        const uint32_t hostSr = blk->sampleRate.load(std::memory_order_acquire);
        if (hostSr >= 44100 && hostSr <= 192000)
            currentSampleRate = static_cast<double>(hostSr);
    }
    if (sr) *sr = currentSampleRate;
    return ASE_OK;
}

ASIOError SkellyAsioDriver::setSampleRate(ASIOSampleRate sr)
{
    if (canSampleRate(sr) != ASE_OK) return ASE_NoClock;
    currentSampleRate = sr;
    return ASE_OK;
}

ASIOError SkellyAsioDriver::getClockSources(ASIOClockSource* clocks, long* numSources)
{
    if (clocks && numSources && *numSources > 0)
    {
        clocks[0].index             = 0;
        clocks[0].associatedChannel = -1;
        clocks[0].associatedGroup   = -1;
        clocks[0].isCurrentSource   = ASIOTrue;
        std::strncpy(clocks[0].name, "Skelly Console Sync", 31);
        *numSources = 1;
    }
    return ASE_OK;
}

ASIOError SkellyAsioDriver::setClockSource(long reference)
{
    return (reference == 0) ? ASE_OK : ASE_InvalidParameter;
}

ASIOError SkellyAsioDriver::getSamplePosition(ASIOSamples* sPos, ASIOTimeStamp* tStamp)
{
    const uint64_t pos = samplePosition.load(std::memory_order_relaxed);
    const uint64_t ts  = lastTimestampNs.load(std::memory_order_relaxed);
    if (sPos)   { sPos->hi   = static_cast<unsigned long>(pos >> 32); sPos->lo   = static_cast<unsigned long>(pos & 0xFFFFFFFFull); }
    if (tStamp) { tStamp->hi = static_cast<unsigned long>(ts >> 32);  tStamp->lo = static_cast<unsigned long>(ts & 0xFFFFFFFFull); }
    return ASE_OK;
}

ASIOError SkellyAsioDriver::getChannelInfo(ASIOChannelInfo* info)
{
    if (info == nullptr) return ASE_InvalidParameter;
    if (info->channel < 0 || info->channel >= static_cast<long>(skelly::bridge::kMaxChannels))
        return ASE_InvalidParameter;

    info->isActive     = ASIOTrue;
    info->channelGroup = 0;
    info->type         = ASIOSTFloat32LSB;
    std::snprintf(info->name, sizeof(info->name),
                  info->isInput ? "Skelly In %ld" : "Skelly Out %ld",
                  info->channel + 1);
    return ASE_OK;
}

ASIOError SkellyAsioDriver::createBuffers(ASIOBufferInfo* bufferInfos, long numChannels, long bufferSize, ASIOCallbacks* callbacks)
{
    if (bufferInfos == nullptr || callbacks == nullptr || numChannels <= 0)
        return ASE_InvalidParameter;

    disposeBuffers();

    currentBufferSize = std::clamp<long>(bufferSize, 32, static_cast<long>(skelly::bridge::kMaxBufferFrames));
    dawCallbacks      = callbacks;
    activeChannels.resize(static_cast<size_t>(numChannels));

    for (long i = 0; i < numChannels; ++i)
    {
        auto& ch = activeChannels[static_cast<size_t>(i)];
        ch.isInput      = (bufferInfos[i].isInput == ASIOTrue);
        ch.channelIndex = bufferInfos[i].channelNum;
        ch.buf[0].assign(static_cast<size_t>(currentBufferSize), 0.0f);
        ch.buf[1].assign(static_cast<size_t>(currentBufferSize), 0.0f);

        bufferInfos[i].buffers[0] = ch.buf[0].data();
        bufferInfos[i].buffers[1] = ch.buf[1].data();
    }
    return ASE_OK;
}

ASIOError SkellyAsioDriver::disposeBuffers()
{
    stop();
    activeChannels.clear();
    dawCallbacks = nullptr;
    return ASE_OK;
}

ASIOError SkellyAsioDriver::start()
{
    if (dawCallbacks == nullptr || activeChannels.empty())
        return ASE_NotPresent;
    if (running.exchange(true))
        return ASE_OK;

    samplePosition.store(0, std::memory_order_relaxed);
    if (auto* blk = bridge.get())
        blk->dawConnected.store(1u, std::memory_order_release);

    workerThread = std::thread(&SkellyAsioDriver::audioWorkerLoop, this);
    return ASE_OK;
}

ASIOError SkellyAsioDriver::stop()
{
    if (!running.exchange(false))
        return ASE_OK;

    bridge.signalHostReady();
    if (workerThread.joinable())
        workerThread.join();

    return ASE_OK;
}

ASIOError SkellyAsioDriver::controlPanel()
{
    if (HWND hwnd = ::FindWindowW(nullptr, L"Skelly Console"))
    {
        ::ShowWindow(hwnd, SW_RESTORE);
        ::SetForegroundWindow(hwnd);
    }
    return ASE_OK;
}
ASIOError SkellyAsioDriver::future(long /*selector*/, void* /*opt*/) { return ASE_InvalidParameter; }
ASIOError SkellyAsioDriver::outputReady() { return ASE_OK; }

void SkellyAsioDriver::audioWorkerLoop()
{
    DWORD taskIndex = 0;
    HANDLE mmcss = ::AvSetMmThreadCharacteristicsW(L"Pro Audio", &taskIndex);
    ::timeBeginPeriod(1);

    long doubleBufIdx = 0;

    while (running.load(std::memory_order_acquire))
    {
        auto* blk = bridge.get();
        const uint32_t expectedPeriodMs = std::max<uint32_t>(
            1u, static_cast<uint32_t>((static_cast<double>(currentBufferSize) * 1000.0) / currentSampleRate));

        const bool hostAlive = bridge.isHostAlive();
        if (blk != nullptr && hostAlive)
        {
            const uint32_t hostBs = blk->bufferFrames.load(std::memory_order_acquire);
            if (hostBs >= 32 && static_cast<long>(hostBs) != currentBufferSize && dawCallbacks && dawCallbacks->asioMessage)
                dawCallbacks->asioMessage(kAsioResetRequest, 0, nullptr, nullptr);
        }
        bool signaled = false;

        if (hostAlive)
            signaled = bridge.waitForHostReady(expectedPeriodMs + 8u);
        else
            ::Sleep(expectedPeriodMs);

        if (!running.load(std::memory_order_acquire))
            break;

        const uint32_t slot = (blk != nullptr)
            ? (blk->activeBufferIndex.load(std::memory_order_acquire) & 1u)
            : 0u;
        const uint32_t hostFrames = (blk != nullptr) ? blk->bufferFrames.load(std::memory_order_acquire) : static_cast<uint32_t>(currentBufferSize);
        const size_t frames = static_cast<size_t>(std::min<uint32_t>(
            static_cast<uint32_t>(currentBufferSize),
            std::min<uint32_t>(hostFrames, skelly::bridge::kMaxBufferFrames)));

        // 1. Copy processed Skelly Console inputs -> DAW ASIO input buffers
        for (auto& ch : activeChannels)
        {
            if (ch.isInput)
            {
                float* dst = ch.buf[doubleBufIdx].data();
                if (blk != nullptr && signaled && ch.channelIndex >= 0 &&
                    ch.channelIndex < static_cast<long>(skelly::bridge::kMaxChannels))
                {
                    std::memcpy(dst, blk->hostToDaw[slot][ch.channelIndex], frames * sizeof(float));
                }
                else
                {
                    std::memset(dst, 0, frames * sizeof(float));
                }
            }
        }

        // 2. Notify DAW to process this block
        lastTimestampNs.store(nowNanoseconds(), std::memory_order_relaxed);
        samplePosition.fetch_add(static_cast<uint64_t>(frames), std::memory_order_relaxed);

        if (dawCallbacks && dawCallbacks->bufferSwitch)
            dawCallbacks->bufferSwitch(doubleBufIdx, ASIOTrue);

        // 3. Copy DAW output buffers -> Skelly Console monitor return
        if (blk != nullptr)
        {
            for (auto& ch : activeChannels)
            {
                if (!ch.isInput && ch.channelIndex >= 0 &&
                    ch.channelIndex < static_cast<long>(skelly::bridge::kMaxChannels))
                {
                    const float* src = ch.buf[doubleBufIdx].data();
                    std::memcpy(blk->dawToHost[slot][ch.channelIndex], src, frames * sizeof(float));
                }
            }
            bridge.signalDawDone();
        }

        doubleBufIdx ^= 1;
    }

    ::timeEndPeriod(1);
    if (mmcss != nullptr)
        ::AvRevertMmThreadCharacteristics(mmcss);
}

// ============================================================================
// COM DLL Exports & Registry Registration
// ============================================================================
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID /*reserved*/)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_moduleHandle = hModule;
        ::DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}

extern "C" HRESULT STDAPICALLTYPE DllCanUnloadNow()
{
    return (g_dllRefCount.load() == 0) ? S_OK : S_FALSE;
}

extern "C" HRESULT STDAPICALLTYPE DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID* ppv)
{
    if (rclsid != CLSID_SkellyConsoleASIO)
        return CLASS_E_CLASSNOTAVAILABLE;

    auto* factory = new (std::nothrow) SkellyClassFactory();
    if (factory == nullptr) return E_OUTOFMEMORY;
    const HRESULT hr = factory->QueryInterface(riid, ppv);
    factory->Release();
    return hr;
}

static bool writeRegString(HKEY root, const wchar_t* subkey, const wchar_t* valueName, const wchar_t* data)
{
    HKEY hKey = nullptr;
    if (::RegCreateKeyExW(root, subkey, 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS)
        return false;
    const DWORD bytes = static_cast<DWORD>((std::wcslen(data) + 1) * sizeof(wchar_t));
    const LONG rc = ::RegSetValueExW(hKey, valueName, 0, REG_SZ, reinterpret_cast<const BYTE*>(data), bytes);
    ::RegCloseKey(hKey);
    return rc == ERROR_SUCCESS;
}

extern "C" HRESULT STDAPICALLTYPE DllRegisterServer()
{
    wchar_t dllPath[MAX_PATH] = {};
    ::GetModuleFileNameW(g_moduleHandle, dllPath, MAX_PATH);

    wchar_t clsidKey[128] = {};
    wchar_t inprocKey[160] = {};
    std::swprintf(clsidKey,  128, L"CLSID\\%ls", kClsidString);
    std::swprintf(inprocKey, 160, L"CLSID\\%ls\\InprocServer32", kClsidString);

    bool ok = true;
    ok &= writeRegString(HKEY_CLASSES_ROOT, clsidKey,  nullptr,           kDriverDesc);
    ok &= writeRegString(HKEY_CLASSES_ROOT, inprocKey, nullptr,           dllPath);
    ok &= writeRegString(HKEY_CLASSES_ROOT, inprocKey, L"ThreadingModel", L"Apartment");
    ok &= writeRegString(HKEY_LOCAL_MACHINE, kAsioRegPath, L"CLSID",       kClsidString);
    ok &= writeRegString(HKEY_LOCAL_MACHINE, kAsioRegPath, L"Description", kDriverDesc);

    return ok ? S_OK : SELFREG_E_CLASS;
}

extern "C" HRESULT STDAPICALLTYPE DllUnregisterServer()
{
    wchar_t clsidKey[128] = {};
    std::swprintf(clsidKey, 128, L"CLSID\\%ls", kClsidString);
    ::RegDeleteTreeW(HKEY_CLASSES_ROOT, clsidKey);
    ::RegDeleteTreeW(HKEY_LOCAL_MACHINE, kAsioRegPath);
    return S_OK;
}
