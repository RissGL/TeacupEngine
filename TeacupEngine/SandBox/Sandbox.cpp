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
			std::cout << "Sandbox running!" << std::endl;
			// Update and render logic here
		}
	}
};

Teacup::Application* Teacup::CreateApplication()
{
	return new Sandbox();
}

