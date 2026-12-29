#pragma once
#include "miniaudio.h"
#include <memory>
#include <string>
#include <vector>

struct DeviceInfo
{
    std::string name;
    bool isDefault = false;
};

class Broadcaster
{
public:
    Broadcaster();
    ~Broadcaster();

    bool initContext();
    std::vector<DeviceInfo> listPlaybackDevices();
    // Returns a hash/string of the current playback device set.
    // Cheap to call; used by the UI to detect hot-plug changes.
    std::string deviceFingerprint();
    // Index of the default playback device in the last enumeration, or -1.
    int defaultPlaybackIndex()const;
    bool start(int defaultIndex);
    void stop();
    bool isRunning() const { return m_running; }
    std::string captureSourceName() const { return m_captureName; }

    struct Sink;
private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
    bool m_running = false;
    std::string m_captureName;
};