#include "c3.h"
#include "debugmemory.h"
#include "c3debug.h"

sint32 g_check_mem;

#define USING_ASAN false
#if defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    undef USING_ASAN
#    define USING_ASAN true
#  endif
#endif
#if defined(__SANITIZE_ADDRESS__) // GCC/MSVC: __has_feature is clang-only
#  undef USING_ASAN
#  define USING_ASAN true
#endif

// Overriding new() and delete() breaks AddressSanitizer because
// it tries to do the same thing.
#if !USING_ASAN && !defined(_DEBUG_MEMORY) // Some error checking for the final version

void* operator new(const size_t size)
{
	// operator new(0) is legal C++ and must return a valid, distinct,
	// deletable pointer, not crash - standard containers (e.g.
	// valarray::resize) can call it as an implementation detail even when
	// shrinking to nothing, so a bare size==0 request is not a bug.
	void* ptr = malloc(size ? size : 1);
	Assert(ptr != NULL);

	if(ptr == NULL)
	{
#if defined(_AIDLL)
#if defined(_DEBUG)
		MBCHAR s[256];
		sprintf(s, "EXE: Failed to allocate Block of size %ld\n", size);
		c3ai_Log(s);
#endif
#else
		DPRINTF(k_DBG_FIX, ("AI: Failed to allocate block of size %ld\n", size));
#endif
		exit(-1);
	}

#if defined(WIN32)
	if (g_check_mem)
	{
		Assert(_CrtCheckMemory());
	}
#endif

	return ptr;
}

void operator delete(void *ptr)
{
	if(ptr == NULL)
		return;

	free(ptr);
	ptr = NULL;

#if defined(WIN32)
	if (g_check_mem)
	{
		Assert(_CrtCheckMemory());
	}
#endif
}

#endif
