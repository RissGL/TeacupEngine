//
// Created by 30205 on 2026/12/5.
//

#ifndef TEACUPENGINE_MOUSECODE_H
#define TEACUPENGINE_MOUSECODE_H

namespace Teacup
{


    enum class MouseCode
    {
        None=      0,
        Left=      1,
        Middle =   2,
        Right =    3,
        X1=        4,
        X2 =       5,
    };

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


#endif //TEACUPENGINE_MOUSECODE_H
