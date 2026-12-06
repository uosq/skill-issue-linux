#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "../../thirdparty/libsigscan/libsigscan.h"

class Sig
{
      public:
	// rip_len: Länge der rip-relativen Instruktion bei match+offset, 0 = nicht auflösen
	Sig(const std::string &name, const std::string &dll, const std::string &pattern, const int32_t offset = 0,
	    const int32_t rip_len = 0)
	{
		this->name    = name;
		this->dll     = dll;
		this->pattern = pattern;
		this->ptr     = nullptr;
		this->offset  = offset;
		this->rip_len = rip_len;

		GetRegistry().emplace_back(this);
	}

	bool Init()
	{
		const auto match = reinterpret_cast<uintptr_t>(sigscan_module(dll.c_str(), pattern.c_str()));
		if (!match)
			return false;

		uintptr_t addr = match + offset;

		if (rip_len)
		{
			int32_t rel = 0;
			std::memcpy(&rel, reinterpret_cast<const void *>(addr + rip_len - 4), sizeof(rel));
			addr += rip_len + rel;
		}

		ptr = reinterpret_cast<void *>(addr);
		return true;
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
	int32_t rip_len	    = 0;
	void *ptr	    = nullptr;
};

#define ADD_SIG(name, dll, pattern)                                                                                    \
	namespace Sigs                                                                                                 \
	{                                                                                                              \
		inline Sig name{#name, dll, pattern};                                                                  \
	}

#define ADD_SIG_OFF(name, dll, pattern, offset)                                                                        \
	namespace Sigs                                                                                                 \
	{                                                                                                              \
		inline Sig name{#name, dll, pattern, offset};                                                          \
	}

#define ADD_SIG_RIP(name, dll, pattern, offset, rip_len)                                                               \
	namespace Sigs                                                                                                 \
	{                                                                                                              \
		inline Sig name{#name, dll, pattern, offset, rip_len};                                                 \
	}

bool Sigs_InitAll();