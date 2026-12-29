#include "core/broadcaster.hpp"
#include "utils/logger.hpp"
#include <cstring>
#include <memory>

static const ma_format kFormat = ma_format_f32;
static const ma_uint32 kChannels = 2;
static const ma_uint32 kSampleRate = 48000;
static const ma_uint32 kCapturePeriod = 480;
static const ma_uint32 kRingFrames = kSampleRate / 2;
static const ma_uint32 kMaxLatencyFrames = kSampleRate / 5;
static const ma_uint32 kTargetLatencyFrames = kSampleRate / 20;

struct Broadcaster::Sink
{
    ma_device device;
    ma_pcm_rb rb;
    std::string name;
    bool deviceInited = false;
    bool rbInited = false;
};

struct Broadcaster::Impl
{
    ma_context context;
    ma_device captureDevice;
    bool contextInited = false;
    bool captureInited = false;
    std::vector<ma_device_info> playback;
    std::vector<ma_device_info> capture;
    std::vector<std::unique_ptr<Sink>> sinks;
    std::string captureName;

    int lastDefaultIndex = -1;
    std::string lastFingerprint;
};

static void rb_write(ma_pcm_rb *rb, const float *src, ma_uint32 frames)
{
    while (frames > 0)
    {
        ma_uint32 n = frames;
        void *dst = nullptr;
        if (ma_pcm_rb_acquire_write(rb, &n, &dst) != MA_SUCCESS || n == 0)
            break;
        std::memcpy(dst, src, (size_t)n * kChannels * sizeof(float));
        ma_pcm_rb_commit_write(rb, n);
        src += (size_t)n * kChannels;
        frames -= n;
    }
}

static void capture_callback(ma_device *pDevice, void *pOutput,
                             const void *pInput, ma_uint32 frameCount)
{
    (void)pOutput;
    if (!pInput || frameCount == 0)
        return;
    auto *sinks = (std::vector<std::unique_ptr<Broadcaster::Sink>> *)pDevice->pUserData;
    for (auto &s : *sinks)
        rb_write(&s->rb, (const float *)pInput, frameCount);
}

static void playback_callback(ma_device *pDevice, void *pOutput,
                              const void *pInput, ma_uint32 frameCount)
{
    (void)pInput;
    auto *s = (Broadcaster::Sink *)pDevice->pUserData;
    float *out = (float *)pOutput;

    ma_uint32 avail = ma_pcm_rb_available_read(&s->rb);
    if (avail > kMaxLatencyFrames)
        ma_pcm_rb_seek_read(&s->rb, avail - kTargetLatencyFrames);

    ma_uint32 done = 0;
    while (done < frameCount)
    {
        ma_uint32 n = frameCount - done;
        void *src = nullptr;
        if (ma_pcm_rb_acquire_read(&s->rb, &n, &src) != MA_SUCCESS || n == 0)
            break;
        std::memcpy(out + (size_t)done * kChannels, src,
                    (size_t)n * kChannels * sizeof(float));
        ma_pcm_rb_commit_read(&s->rb, n);
        done += n;
    }
    if (done < frameCount)
        std::memset(out + (size_t)done * kChannels, 0,
                    (size_t)(frameCount - done) * kChannels * sizeof(float));
}

#if !defined(_WIN32)
static int find_monitor_source(const std::vector<ma_device_info> &capture,
                               const ma_device_info &sink)
{
    std::string wantId = std::string(sink.id.pulse) + ".monitor";
    for (size_t i = 0; i < capture.size(); ++i)
        if (wantId == capture[i].id.pulse)
            return (int)i;
    std::string wantName = std::string("Monitor of ") + sink.name;
    for (size_t i = 0; i < capture.size(); ++i)
        if (wantName == capture[i].name)
            return (int)i;
    return -1;
}
#endif

Broadcaster::Broadcaster() : m_impl(std::make_unique<Impl>()) {}
Broadcaster::~Broadcaster()
{
    stop();
    if (m_impl->contextInited)
        ma_context_uninit(&m_impl->context);
}

bool Broadcaster::initContext()
{
    ma_result r;
#if defined(_WIN32)
    r = ma_context_init(NULL, 0, NULL, &m_impl->context);
#else
    ma_backend backends[] = {ma_backend_pulseaudio};
    r = ma_context_init(backends, 1, NULL, &m_impl->context);
#endif
    if (r != MA_SUCCESS)
    {
        BLogger::cli()->error("Failed to initialize audio context");
        return false;
    }
    m_impl->contextInited = true;
    BLogger::cli()->info("Backend: {}", ma_get_backend_name(m_impl->context.backend));
    return true;
}

std::vector<DeviceInfo> Broadcaster::listPlaybackDevices()
{
    std::vector<DeviceInfo> out;
    ma_device_info *pPB = nullptr, *pCap = nullptr;
    ma_uint32 pbCount = 0, capCount = 0;
    if (ma_context_get_devices(&m_impl->context, &pPB, &pbCount, &pCap, &capCount) != MA_SUCCESS)
        return out;
    m_impl->playback.assign(pPB, pPB + pbCount);
    m_impl->capture.assign(pCap, pCap + capCount);

    m_impl->lastDefaultIndex = -1;
    std::string fp;
    for (size_t i = 0; i < m_impl->playback.size(); ++i)
    {
        auto &d = m_impl->playback[i];
        bool isDef = d.isDefault != 0;
        if (isDef) m_impl->lastDefaultIndex = (int)i;
        out.push_back({d.name, isDef});
        fp += d.name;
        fp += isDef ? "|D|" : "|N|";

    }
    m_impl->lastFingerprint = fp;
    return out;
}

std::string Broadcaster::deviceFingerprint()
{
    return m_impl->lastFingerprint;   
}

int Broadcaster::defaultPlaybackIndex()const
{
    return m_impl->lastDefaultIndex;
}

bool Broadcaster::start(int defaultIndex)
{
    if (m_running)
        return true;

    if (defaultIndex < 0 || defaultIndex >= (int)m_impl->playback.size())
        defaultIndex = 0;

    for (size_t i = 0; i < m_impl->playback.size(); ++i)
    {
        if ((int)i == defaultIndex)
            continue;

        auto s = std::make_unique<Sink>();
        s->name = m_impl->playback[i].name;

        if (ma_pcm_rb_init(kFormat, kChannels, kRingFrames, NULL, NULL, &s->rb) != MA_SUCCESS)
        {
            BLogger::cli()->warn("Failed to create ring buffer for: {}", s->name);
            BLogger::gui()->warn("Ring buffer failed: {}", s->name);
            continue;
        }
        s->rbInited = true;

        ma_device_config pc = ma_device_config_init(ma_device_type_playback);
        pc.playback.pDeviceID = &m_impl->playback[i].id;
        pc.playback.format = kFormat;
        pc.playback.channels = kChannels;
        pc.sampleRate = kSampleRate;
        pc.performanceProfile = ma_performance_profile_conservative;
        pc.dataCallback = playback_callback;
        pc.pUserData = s.get();

        if (ma_device_init(&m_impl->context, &pc, &s->device) != MA_SUCCESS)
        {
            BLogger::cli()->warn("Failed to init playback: {}", s->name);
            BLogger::gui()->warn("Playback init failed: {}", s->name);
            ma_pcm_rb_uninit(&s->rb);
            continue;
        }
        s->deviceInited = true;
        BLogger::cli()->info("Initialized playback: {}", s->name);
        BLogger::gui()->info("Playback ready: {}", s->name);
        m_impl->sinks.push_back(std::move(s));
    }

    if (m_impl->sinks.empty())
    {
        BLogger::cli()->error("No other playback devices to multicast to");
        BLogger::gui()->error("No multicast targets");
        return false;
    }

    ma_device_config cc;
#if defined(_WIN32)
    cc = ma_device_config_init(ma_device_type_loopback);
    cc.capture.pDeviceID = &m_impl->playback[defaultIndex].id;
    m_impl->captureName = m_impl->playback[defaultIndex].name;
#else
    int mon = find_monitor_source(m_impl->capture, m_impl->playback[defaultIndex]);
    if (mon < 0)
    {
        BLogger::cli()->error("No monitor source for default device");
        BLogger::gui()->error("No monitor source found");
        stop();
        return false;
    }
    cc = ma_device_config_init(ma_device_type_capture);
    cc.capture.pDeviceID = &m_impl->capture[mon].id;
    m_impl->captureName = m_impl->capture[mon].name;
#endif
    cc.capture.format = kFormat;
    cc.capture.channels = kChannels;
    cc.sampleRate = kSampleRate;
    cc.periodSizeInFrames = kCapturePeriod;
    cc.dataCallback = capture_callback;
    cc.pUserData = &m_impl->sinks;

    if (ma_device_init(&m_impl->context, &cc, &m_impl->captureDevice) != MA_SUCCESS)
    {
        BLogger::cli()->error("Failed to init capture device");
        BLogger::gui()->error("Capture init failed");
        stop();
        return false;
    }
    m_impl->captureInited = true;
    m_captureName = m_impl->captureName;

    for (auto &s : m_impl->sinks)
        ma_device_start(&s->device);
    ma_device_start(&m_impl->captureDevice);

    m_running = true;
    BLogger::cli()->info("Multicasting to {} device(s)", m_impl->sinks.size());
    BLogger::gui()->info("Multicasting to {} device(s)", m_impl->sinks.size());
    return true;
}

void Broadcaster::stop()
{
    if (!m_running && !m_impl->captureInited && m_impl->sinks.empty())
        return;

    if (m_impl->captureInited)
    {
        ma_device_uninit(&m_impl->captureDevice);
        m_impl->captureInited = false;
    }
    for (auto &s : m_impl->sinks)
    {
        if (s->deviceInited)
            ma_device_uninit(&s->device);
        if (s->rbInited)
            ma_pcm_rb_uninit(&s->rb);
    }
    m_impl->sinks.clear();
    m_running = false;
    m_captureName.clear();
    BLogger::cli()->info("Stopped");
    BLogger::gui()->info("Stopped");
}