#pragma once
#include <algorithm>
#include <cmath>

// Параметры «кривой» компрессии. Всё в децибелах.
struct GainParams
{
    float upThresh = -48.0f, upRatio = 1.5f;   // Upward: подтягивает то, что тише порога
    float dnThresh = -24.0f, dnRatio = 4.0f;   // Downward: прижимает то, что громче порога
    float knee = 6.0f;                         // ширина мягкого колена, дБ
};

// Возвращает добавку усиления (дБ) для входного уровня xDb (дБ).
inline float computeGainDb (float xDb, const GainParams& p)
{
    const float W = p.knee;

    // --- Downward ---
    float down = 0.0f;
    {
        const float over  = xDb - p.dnThresh;
        const float slope = 1.0f / p.dnRatio - 1.0f;          // <= 0
        if (W <= 0.01f)               down = over > 0.0f ? slope * over : 0.0f;
        else if (2.0f * over < -W)    down = 0.0f;
        else if (2.0f * over > W)     down = slope * over;
        else { const float t = over + W * 0.5f; down = slope * t * t / (2.0f * W); }
    }

    // --- Upward ---
    float up = 0.0f;
    {
        const float under = p.upThresh - xDb;
        const float slope = 1.0f - 1.0f / p.upRatio;          // >= 0
        if (W <= 0.01f)               up = under > 0.0f ? slope * under : 0.0f;
        else if (2.0f * under < -W)   up = 0.0f;
        else if (2.0f * under > W)    up = slope * under;
        else { const float t = under + W * 0.5f; up = slope * t * t / (2.0f * W); }

        up = std::min (up, 18.0f);                            // потолок подъёма
        const float t = std::clamp ((xDb + 90.0f) / 20.0f, 0.0f, 1.0f);
        up *= t * t * (3.0f - 2.0f * t);                      // тишину/шум ниже -90 дБ не поднимаем
    }
    return up + down;
}
