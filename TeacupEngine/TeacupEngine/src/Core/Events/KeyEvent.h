//
// Created by 30205 on 2026/12/5.
//

/*
#ifndef TEACUPENGINE_KEY_EVENT_H
#define TEACUPENGINE_KEY_EVENT_H

#include "Event.h"
#include "Core/Input/KeyCode.h"
#include "Tcpch.h"

namespace Teacup
{
    class KeyEvent : public Event
    {
    public:
        KeyCode GetKeyCode() const { return m_keyCode; }

        EVENT_CLASS_CATEGORY(EventCategoryKeyboard | EventCategoryInput)

        protected:
        KeyEvent(const KeyCode keycode)
    : m_KeyCode(keycode) {}

        KeyCode m_KeyCode;
    };

    class KeyPressedEvent : public KeyEvent
    {
        public:
        KeyPressedEvent(const KeyCode keycode,bool isRepeat=false): KeyEvent(keycode), m_isRepeat(isRepeat) {};

        bool IsRepeat() const { return m_isRepeat; }

        std::string ToString() const override
        {
            std::stringstream ss;
            ss<<"KeyPressedEvent:"<<m_KeyCode<<" "<<m_isRepeat;
            return ss.str();
        }

        EVENT_CLASS_TYPE(KeyPressed)
    private:
        bool m_isRepeat;
    };

    class KeyReleasedEvent : public KeyEvent
    {
    public:
        KeyReleasedEvent(KeyCode keycode)
            : KeyEvent(keycode)
        {
        }

        std::string ToString() const override
        {
            std::stringstream ss;
            ss<<"KeyReleasedEvent:"<<m_KeyCode;
            return ss.str();
        };
        EVENT_CLASS_TYPE(KeyReleased)
    };

    class KeyTypedEvent : public KeyEvent
    {
    public:
        KeyTypedEvent(KeyCode keycode)
            : KeyEvent(keycode)
        {
        }

        std::string ToString() const override
        {
            std::stringstream ss;
            ss<<"KeyTypedEvent:"<<m_KeyCode;
            return ss.str();
        };
        EVENT_CLASS_TYPE(KeyTyped)
    };
}

#endif //TEACUPENGINE_KEY_EVENT_H
*/
