
//
// Created by 30205 on 2026/12/4.
//

#ifndef TEACUPENGINE_TEATIME_H
#define TEACUPENGINE_TEATIME_H
#include "Tcpch.h"


namespace Teacup
{
    class TeaTime
    {
        public:
        struct HourMinSS
        {
            HourMinSS(int hour=0, int minute=0,int second=0.0f,int millisecond=0)
                :hour(hour),minute(minute),second(second),ms(millisecond)
            {
            }

            int hour;
            int minute;
            int second;
            int ms;

            std::string ToString()
            {
                std::stringstream ss;
                ss << hour << "h:" << minute << "m:" << second<<"s:"<<ms<<"ms";
                return ss.str();
            }
        };

        static void OnUpdate();
        static int GetDeltaTime();
        static int GetTime();
        static HourMinSS MsToHourMinSS(int msTime);
        private:
        static int m_DeltaTime;
        static int m_Time;
        static int m_LastFrameTime;
    };


} // Teacup

#endif //TEACUPENGINE_TEATIME_H
