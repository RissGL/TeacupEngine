//
// Created by 30205 on 2026/12/6.
//

#ifndef TEACUPENGINE_TESTLAYER_H
#define TEACUPENGINE_TESTLAYER_H
#include "Layer.h"
#include "Tcpch.h"

namespace Teacup
{
    class TestLayer : public Layer
    {
    public:
        TestLayer(const std::string &name)
            : Layer(name)
        {
        TC_INFO("TestLayer::TestLayer");
        }

        void OnUpdate(float deltaTime) override
        {
            TC_INFO("TestLayer::OnUpdate");
        }
    };
}


#endif //TEACUPENGINE_TESTLAYER_H
