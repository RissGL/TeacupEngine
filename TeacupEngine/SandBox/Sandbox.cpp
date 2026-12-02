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
    void OnKeyPressed(Teacup::KeyPressed event) override
    {
        if (event.key == Teacup::KeyCode::Space && !event.repeat)
            TC_INFO("Space pressed\n");
    }

    void OnMouseButtonPressed(Teacup::MouseButtonPressed) override
    {
        TC_INFO("Left button pressed\n");
    }
    
    void OnMouseButtonReleased(Teacup::MouseButtonReleased) override
    {
        TC_INFO("Left button Released\n");
    }

    void OnMouseMoved(Teacup::MouseMoved event) override
    {
		TC_INFO("Mouse moved to: ({0}, {1})\n", event.x, event.y);
    }
};

Teacup::Application* Teacup::CreateApplication()
{
	return new Sandbox();
}
