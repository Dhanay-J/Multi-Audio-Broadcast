#include "gui/ui.hpp"
#include "gui/font.hpp"
#include "utils/logger.hpp"
#include "raylib.h"
#include <algorithm>

static const int kWindowW = 900;
static const int kWindowH = 600;

Ui::Ui(Broadcaster &b) : m_broadcaster(b) {}

void Ui::setFont(const unsigned char *data, int dataSize, int fontSize)
{
    if (!data || dataSize <= 0)
    {
        BLogger::cli()->warn("setFont: invalid font data");
        return;
    }
    // raylib expects a file extension hint for the TTF loader.
    const char *ext = ".ttf";
    int codepoints[512];
    int cpCount = 0;
    // Default ASCII range 32..126 is enough for this UI; extend if needed.
    for (int c = 32; c <= 126 && cpCount < 512; ++c)
        codepoints[cpCount++] = c;

    Font f = LoadFontFromMemory(ext, data, dataSize, fontSize, codepoints, cpCount);
    if (f.texture.id == 0)
    {
        BLogger::cli()->error("setFont: LoadFontFromMemory failed");
        return;
    }
    if (m_hasCustomFont)
        UnloadFont(m_font);
    m_font = f;
    m_hasCustomFont = true;
    BLogger::cli()->info("Custom font loaded ({}px)", fontSize);
}

void Ui::drawText(const std::string &text, int x, int y, int size, Color color) const
{
    if (m_hasCustomFont)
    {
        // Scale the pre-rendered font to the requested size.
        float scale = (float)size / (float)m_font.baseSize;
        DrawTextEx(m_font, text.c_str(), Vector2{(float)x, (float)y},
                   (float)size, 1.0f, color);
        (void)scale;
    }
    else
    {
        DrawText(text.c_str(), x, y, size, color);
    }
}

int Ui::textWidth(const std::string &text, int size) const
{
    if (m_hasCustomFont)
        return (int)MeasureTextEx(m_font, text.c_str(), (float)size, 1.0f).x;
    return MeasureText(text.c_str(), size);
}

void Ui::run()
{
    InitWindow(kWindowW, kWindowH, "Multi Audio Broadcast");
    SetTargetFPS(60);
    int FONT_SIZE = 24;
    // Load embedded font automatically
    if (!m_hasCustomFont)
    {
        setFont(font_ttf, (int)font_ttf_len, FONT_SIZE);
    }

    m_devices = m_broadcaster.listPlaybackDevices();
    m_lastFingerprint = m_broadcaster.deviceFingerprint();
    for (size_t i = 0; i < m_devices.size(); ++i)
        if (m_devices[i].isDefault)
            m_defaultIndex = (int)i;
    m_devicesLoaded = true;

    bool running = false;
    std::string status = "Idle";

    while (!WindowShouldClose())
    {

        // ---- live device refresh (every kRefreshInterval seconds) ----
        double now = GetTime();
        if (now - m_lastRefresh >= kRefreshInterval) {
            m_lastRefresh = now;
            m_broadcaster.listPlaybackDevices(); // refreshes internal cache
            std::string fp = m_broadcaster.deviceFingerprint();
            if (fp != m_lastFingerprint){
                m_lastFingerprint = fp;
                m_devices = m_broadcaster.listPlaybackDevices();
                int def = m_broadcaster.defaultPlaybackIndex();
                if (def >= 0) m_defaultIndex = def;
                BLogger::gui()->info("Device list changed ({} device(s))", m_devices.size());
                if (running) m_restartPending = true;
            }
        }
        // ---- deferred restart when devices changed while running ----
        if (m_restartPending && running){
            m_broadcaster.stop();
            running = false;
            m_restartPending = false;
            if (m_broadcaster.start(m_defaultIndex)) {
                running = true;
                status = "Running";
                BLogger::gui()->info("Restarted with updated device list");
                
            } else {
                status = "Restart failed";
            }
        }


        // Handle UI actions
        if (!running && IsKeyPressed(KEY_SPACE))
        {
            if (m_broadcaster.start(m_defaultIndex))
            {
                running = true;
                status = "Running";
            }
            else
            {
                status = "Failed to start";
            }
        }
        if (running && IsKeyPressed(KEY_S))
        {
            m_broadcaster.stop();
            running = false;
            status = "Idle";
        }

        m_logs = BLogger::getGuiLogs();

        BeginDrawing();
        ClearBackground(RAYWHITE);

        drawText("Multi Audio Broadcast", 20, 20, FONT_SIZE, DARKGRAY);
        drawText(TextFormat("Status: %s", status.c_str()), 20, 55, FONT_SIZE, DARKBLUE);
        drawText("SPACE: start   S: stop   ESC: quit", 20, 85, FONT_SIZE, GRAY);

        int y = 120;
        drawText("Playback devices:", 20, y, FONT_SIZE, DARKGRAY);
        y += 26;
        for (size_t i = 0; i < m_devices.size(); ++i)
        {
            bool isDefault = ((int)i == m_defaultIndex);
            Color c = isDefault ? DARKBLUE : BLACK;
            drawText(TextFormat("%zu: %s%s", i, m_devices[i].name.c_str(),
                                isDefault ? "  [default]" : ""),
                     30, y, FONT_SIZE, c);
            y += 20;
            if (y > 300)
                break;
        }

        y = 320;
        drawText("Logs:", 20, y, 24, DARKGRAY);
        y += 24;
        int shown = 0;
        for (auto it = m_logs.rbegin(); it != m_logs.rend() && shown < 12; ++it, ++shown)
        {
            drawText(it->c_str(), 30, y, FONT_SIZE, DARKGRAY);
            y += 18;
        }

        EndDrawing();
    }

    if (running)
        m_broadcaster.stop();
    CloseWindow();
}