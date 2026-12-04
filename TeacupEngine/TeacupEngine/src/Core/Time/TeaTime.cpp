//
// Created by 30205 on 2026/12/4.
//

#include "TeaTime.h"
#include <SDL3/SDL.h>

namespace Teacup
{
    int TeaTime::m_DeltaTime = 0;
    int TeaTime::m_LastFrameTime = 0;
    int TeaTime::m_Time = 0;

    void TeaTime::OnUpdate()
    {
        int currentTime = SDL_GetTicks();
        m_DeltaTime = currentTime - m_LastFrameTime;
        m_LastFrameTime = currentTime;
        m_Time += m_DeltaTime;
    }

    int TeaTime::GetDeltaTime()
    {
        return m_DeltaTime;
    }

    int TeaTime::GetTime()
    {
        return m_Time;
    }

    TeaTime::HourMinSS TeaTime::MsToHourMinSS(int msTime)
    {
        int seconds = msTime / 1000;
        int minutes = seconds / 60;
        int hours = minutes / 60;
        minutes = minutes % 60;
        seconds = seconds-hours*3600-minutes*60;
        msTime=msTime-seconds*1000;
        return HourMinSS(hours,minutes,seconds,msTime);
    }
} // Teacup