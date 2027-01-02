#ifndef CTP2_TEXT_FORMAT_H
#define CTP2_TEXT_FORMAT_H

#include <cstdarg>
#include <cstdio>
#include <string>

namespace TextFormat
{
	// Format a trusted printf-style template without clipping substitutions.
	inline std::string VFormat(const char *format, va_list args)
	{
		va_list measure;
		va_copy(measure, args);
		const int length = std::vsnprintf(nullptr, 0, format, measure);
		va_end(measure);
		if (length < 0) return format;

		std::string message(static_cast<size_t>(length) + 1, '\0');
		std::vsnprintf(&message[0], message.size(), format, args);
		message.resize(length);
		return message;
	}

	inline std::string Format(const char *format, ...)
	{
		va_list args;
		va_start(args, format);
		std::string result = VFormat(format, args);
		va_end(args);
		return result;
	}
}

#endif
