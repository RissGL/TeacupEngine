#pragma once

#ifdef TC_PLATFORM_WINDOWS

extern Teacup::Application* Teacup::CreateApplication();

int main(int argc,char** argv)
{
	Teacup::Log::Init();

	TC_CORE_WARN("Welcome To Teacup");

	auto app =Teacup::CreateApplication();
	app->Run();
	delete app;
}

#endif