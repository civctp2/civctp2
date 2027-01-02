#ifndef CTP2_GRAPHEMES_H
#define CTP2_GRAPHEMES_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Utf8
{
	// An index for a short edit field. Offsets refer to its original storage:
	// UTF-8 bytes for SDL, wchar_t units for a native edit control.
	class Graphemes
	{
	public:
		explicit Graphemes(const char *text);
		explicit Graphemes(const std::wstring &text);

		size_t Count() const { return m_stops.size() - 1; }
		size_t Offset(size_t index) const { return m_stops.at(index).offset; }
		size_t Floor(size_t offset) const;
		size_t Ceil(size_t offset) const;
		bool IsWord(size_t offset) const;
		size_t Left(size_t offset, bool word = false) const;
		size_t Right(size_t offset, bool word = false) const;

	private:
		struct Stop
		{
			size_t offset;
			bool word;
		};
		std::vector<Stop> m_stops;
		void Build(const char *text, bool wide);
		size_t Index(size_t offset) const;
	};

	// Round a byte limit down to a grapheme boundary. Wrapping must advance
	// by at least one grapheme, even if the row is too narrow for it.
	enum class Overflow { Wrap, Truncate };
	size_t FitGraphemes(const char *begin, const char *end, size_t limit, Overflow mode);

	bool DefaultIgnorable(uint32_t code);

	// If consecutive scalars compose to one glyph, measure and paint it
	// together, keeping all cursor and selection positions in the source.
	uint32_t NextGlyph(const char *&cursor, const char *end);
}

#endif
