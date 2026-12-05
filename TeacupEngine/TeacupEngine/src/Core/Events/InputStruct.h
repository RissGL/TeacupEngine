#pragma once
#include "Input/KeyCode.h"
#include "Input/MouseCode.h"

namespace Teacup
{
    struct KeyPressed { KeyCode key; bool repeat; };
    struct MouseButtonPressed 
    {
		MouseCode button; float x; float y;
    };
    struct  MouseButtonReleased
    {
		MouseCode button; float x; float y;
    };
    struct MouseMoved { float x; float y; };

}


/*
#define SDL_BUTTON_LEFT     1
#define SDL_BUTTON_MIDDLE   2
#define SDL_BUTTON_RIGHT    3
#define SDL_BUTTON_X1       4
#define SDL_BUTTON_X2       5

#define SDL_BUTTON_MASK(X)  (1u << ((X)-1))
#define SDL_BUTTON_LMASK    SDL_BUTTON_MASK(SDL_BUTTON_LEFT)
#define SDL_BUTTON_MMASK    SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE)
#define SDL_BUTTON_RMASK    SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)
#define SDL_BUTTON_X1MASK   SDL_BUTTON_MASK(SDL_BUTTON_X1)
#define SDL_BUTTON_X2MASK   SDL_BUTTON_MASK(SDL_BUTTON_X2)*/