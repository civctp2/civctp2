#ifndef CTP2_ARMY_LABEL_H
#define CTP2_ARMY_LABEL_H

#include "../fileio/Utf8.h"
#include <cstdint>
#include <string>

class ArmyLabel
{
public:
	// Counted strings in earlier UTF-8 saves are always literal. Never
	// guess from a prefix whether a player chose a default-looking name.
	// Positive tag = byte count, negative = generated ordinal, zero = ID.
	enum { Capacity = 1024 };

	int32_t Tag() const
	{
		return m_ordinal ? -m_ordinal : static_cast<int32_t>(m_custom.size());
	}

	const std::string &Custom() const { return m_custom; }

	bool Assign(int32_t tag, const std::string &text)
	{
		if (tag == INT32_MIN || text.size() >= Capacity ||
		    (tag > 0 ? static_cast<size_t>(tag) : 0) != text.size() || !Utf8::Valid(text))
			return false;

		m_ordinal = tag < 0 ? -tag : 0;
		m_custom = text;
		m_display.clear();
		return true;
	}

	const char *Display(const char *prefix, uint32_t id) const
	{
		if (!m_custom.empty()) return m_custom.c_str();
		if (m_display.empty())
			m_display = std::string(prefix) + std::to_string(m_ordinal ? static_cast<uint32_t>(m_ordinal) : id);
		return m_display.c_str();
	}

private:
	int32_t m_ordinal = 0;
	std::string m_custom;
	mutable std::string m_display;
};

#endif
