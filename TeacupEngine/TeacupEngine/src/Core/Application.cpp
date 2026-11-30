#include "Application.h"
#include <iostream>

namespace Teacup
{
	Application::Application()
	{
	}
	Application::~Application()
	{
	}
    void Application::Run()
	{
		while (true)
		{
			std::cout << "runing!" <<std::endl;
			// Update and render logic here
		}
	}
}