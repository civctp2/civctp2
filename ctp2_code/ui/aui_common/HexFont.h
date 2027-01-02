#ifndef CTP2_HEX_FONT_H
#define CTP2_HEX_FONT_H

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

// Optional fallback for glyphs absent from the game's TrueType faces.
// GNU Unifont HEX records are sorted by scalar, with 8x16 or 16x16 ink.
class HexFont
{
public:
	struct Glyph
	{
		uint32_t code;
		uint16_t width;
		uint16_t row[16];

		// Area coverage in the destination pixel. Use a common integer grid
		// so thin strokes survive at sizes below the native 16 pixels.
		void Draw(uint8_t *out, int pitch, int w, int h) const
		{
			for (int y = 0; y < h; ++y)
			{
				const int top = y * 16;
				const int bottom = top + 16;
				for (int x = 0; x < w; ++x)
				{
					const int left = x * width;
					const int right = left + width;
					int ink = 0;
					for (int j = top / h; j * h < bottom; ++j)
					{
						const int dy = std::min<int>(bottom, (j+1)*h) - std::max<int>(top, j*h);
						for (int i = left / w; i * w < right; ++i)
							if (row[j] & (1u << (width-1-i)))
								ink += dy * (std::min<int>(right, (i+1)*w) - std::max<int>(left, i*w));
					}
					out[x] = static_cast<uint8_t>((ink * 255 + width * 8) / (width * 16));
				}
				out += pitch;
			}
		}
	};

	const Glyph *Find(uint32_t code) const
	{
		const auto it = std::lower_bound(m_glyphs.begin(), m_glyphs.end(), code,
			[](const Glyph &g, uint32_t key) { return g.code < key; });
		return it != m_glyphs.end() && it->code == code ? &*it : nullptr;
	}

	bool Load(std::FILE *file)
	{
		if (!file) return false;
		std::vector<Glyph> glyphs;
		char line[80];
		while (std::fgets(line, sizeof(line), file))
		{
			const size_t length = std::strcspn(line, "\r\n");
			const size_t digits = std::strcspn(line, ":");
			if (digits < 4 || digits > 6 || line[digits] != ':' || length <= digits ||
			    (!line[length] && !std::feof(file))) return false;
			const size_t ink = length - digits - 1;
			if (ink != 32 && ink != 64) return false;
			Glyph g;
			if (!ReadHex(line, digits, g.code) || g.code > 0x10ffff ||
			    (!glyphs.empty() && g.code <= glyphs.back().code)) return false;
			g.width = static_cast<uint16_t>(ink / 4);
			for (size_t y = 0; y < 16; ++y)
			{
				uint32_t bits;
				if (!ReadHex(line + digits + 1 + y * (ink / 16), ink / 16, bits)) return false;
				g.row[y] = static_cast<uint16_t>(bits);
			}
			glyphs.push_back(g);
		}
		if (std::ferror(file) || glyphs.empty()) return false;
		m_glyphs.swap(glyphs);
		return true;
	}

private:
	static bool ReadHex(const char *s, size_t count, uint32_t &value)
	{
		value = 0;
		for (size_t i = 0; i < count; ++i)
		{
			const char c = s[i];
			value *= 16;
			if (c >= '0' && c <= '9') value += c - '0';
			else if (c >= 'A' && c <= 'F') value += c - 'A' + 10;
			else if (c >= 'a' && c <= 'f') value += c - 'a' + 10;
			else return false;
		}
		return true;
	}

	std::vector<Glyph> m_glyphs;
};

#endif
