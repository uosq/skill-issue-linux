workspace "SkillIssue"
	configurations {"Debug", "Release"}
	toolset "gcc"
	warnings "Extra"

filter "configurations:Debug"
	defines { "DEBUG" }
	symbols "On"

filter "configurations:Release"
	defines { "NDEBUG" }
	optimize "On"

filter "" -- reset filter
---

project "ThirdPartyC"
	kind "StaticLib"
	language "C"
	cdialect "C17"
	files { "src/thirdparty/**.c" }
	warnings "Off"
	pic "On"
	defines { "FUNCHOOK_USE_DISTORM", "DISASM_DISTORM" }

project "ThirdPartyCpp"
	kind "StaticLib"
	language "C++"
	cppdialect "C++17"
	warnings "Off"
	pic "On"
	files { "src/thirdparty/**.cpp" }

project "SkillIssue"
	kind "SharedLib"
	language "C++"
	cppdialect "C++17"
	links { "ThirdPartyC", "ThirdPartyCpp", "SDL2", "vulkan", "curl", "dl", "m" }
	files { "src/features/**.cpp", "src/hooks/*.cpp", "src/sdk/**.cpp", "src/main.cpp" }

	filter "configurations:Debug"
	targetdir "build/debug"

	filter "configurations:Release"
	targetdir "build/release"

	filter "" -- reset filter