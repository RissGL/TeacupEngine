#include <Teacup.h>
#include <iostream>
#include <Core/Events/ApplicationEvent.h>

namespace Teacup {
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
			WindowResizeEvent e(1080, 1920);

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

}