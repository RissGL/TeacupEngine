#include <Teacup.h>
#include <iostream>

class Sandbox :public Teacup::Application
{
public:
	Sandbox()
	{
		std::cout << "Sandbox created!" << std::endl;
	}
	~Sandbox() {}

    void Run() override
    {
        std::cout << "Sandbox running!" << std::endl;
        Teacup::Application::Run();
	}
protected:
};

Teacup::Application* Teacup::CreateApplication()
{
	return new Sandbox();
}
