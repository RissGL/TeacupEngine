workspace "TeacupEngine"
    architecture "x64"
    startproject "SandBox"
    configurations { "Debug", "Release", "Dist" }
    location "."

    systemversion "10.0.26100.0"
    toolset "v143"
    characterset "Unicode"

    outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

project "TeacupEngine"
    location "TeacupEngine"
    kind "SharedLib"
    language "C++"
    cppdialect "C++20"
    staticruntime "off"

    targetdir ("bin/" .. outputdir)
    objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

    files {
        "TeacupEngine/src/**.h",
        "TeacupEngine/src/**.cpp"
    }

    includedirs {
        "TeacupEngine/src",
        "TeacupEngine/vendor/spdlog/include"
    }

    defines {
        "TC_PLATFORM_WINDOWS",
        "TC_BUILD_DLL"
    }

    filter "system:windows"
        buildoptions { "/utf-8", "/MP" }

    filter "configurations:Debug"
        defines { "TC_DEBUG" }
        symbols "On"
        runtime "Debug"

    filter "configurations:Release"
        defines { "TC_RELEASE" }
        optimize "On"
        runtime "Release"

    filter "configurations:Dist"
        defines { "TC_DIST" }
        optimize "On"
        runtime "Release"

    filter {}

project "SandBox"
    location "SandBox"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++20"
    staticruntime "off"

    targetdir ("bin/" .. outputdir)
    objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

    files {
        "SandBox/**.h",
        "SandBox/**.cpp"
    }

    includedirs {
        "TeacupEngine/src",
        "TeacupEngine/vendor/spdlog/include"
    }

    links { "TeacupEngine" }

    defines {
        "TC_PLATFORM_WINDOWS"
    }

    filter "system:windows"
        buildoptions { "/utf-8", "/MP" }

    filter "configurations:Debug"
        defines { "TC_DEBUG" }
        symbols "On"
        runtime "Debug"

    filter "configurations:Release"
        defines { "TC_RELEASE" }
        optimize "On"
        runtime "Release"

    filter "configurations:Dist"
        defines { "TC_DIST" }
        optimize "On"
        runtime "Release"

    filter {}
