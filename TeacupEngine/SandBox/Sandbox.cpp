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
		while (true)
		{
			// Update and render logic here
		}
	}
};

Teacup::Application* Teacup::CreateApplication()
{
	return new Sandbox();
}

