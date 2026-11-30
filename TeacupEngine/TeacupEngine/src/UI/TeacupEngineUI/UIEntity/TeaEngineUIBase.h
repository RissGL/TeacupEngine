//
// Created by 30205 on 2026/11/30.
//

#ifndef TEACUPENGINE_ENGINEUIBASE_H
#define TEACUPENGINE_ENGINEUIBASE_H


namespace TeacupEngineUI
{
    class TeaEngineUIBase
    {
    public:
        virtual void Show() const=0;
        virtual void Hide() const=0;
        virtual void Update() const=0;
        virtual void Draw() const=0;
    private:
        TeaEngineUIBase();
    };

}


#endif //TEACUPENGINE_ENGINEUIBASE_H
