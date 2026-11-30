#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "../../thirdparty/libsigscan/libsigscan.h"

class Sig
{
      public:
	Sig(const std::string &name, const std::string &dll, const std::string &pattern, const int32_t offset = 0)
	{
		this->name    = name;
		this->dll     = dll;
		this->pattern = pattern;
		this->ptr     = nullptr;
		this->offset  = offset;

		GetRegistry().emplace_back(this);
	}

	bool Init()
	{
		ptr = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(sigscan_module(dll.c_str(), pattern.c_str())) + offset);
		return ptr != nullptr;
	}

	static std::vector<Sig *> &GetRegistry()
	{
		static std::vector<Sig *> registry;
		return registry;
	}

	void *GetPointer()
	{
		return ptr;
	}

	const std::string &GetDLL()
	{
		return dll;
	}

	const std::string &GetPattern()
	{
		return pattern;
	}

	const std::string &GetName()
	{
		return name;
	}

      private:
	std::string dll	    = "";
	std::string pattern = "";
	std::string name    = "";
	int32_t offset	    = 0;
	void *ptr	    = nullptr;
};

#define ADD_SIG(name, dll, pattern)                                                                                    \
	namespace Sigs                                                                                                 \
	{                                                                                                              \
		inline Sig name{#name, dll, pattern};                                                                  \
	}

#define ADD_SIG_OFF(name, dll, pattern, offset) \
	namespace Sigs \
	{ \
		inline Sig name{#name, dll, pattern, offset}; \
	}

bool Sigs_InitAll();