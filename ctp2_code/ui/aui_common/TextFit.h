#ifndef CTP2_TEXT_FIT_H
#define CTP2_TEXT_FIT_H

#include "../../gs/fileio/Graphemes.h"

namespace TextFit
{
	enum Position : uint8_t { End, Middle };

	// Measure complete candidates. Graphemes can have different advances,
	// and a byte count gives no information about the available pixels.
	template<class Fits>
	const char *Label(const char *text, Position position, std::string &storage, Fits fits)
	{
		if (fits(text)) return text;
		if (!fits("...")) return "";

		const Utf8::Graphemes stops(text);
		storage = "...";
		std::string candidate;
		size_t low = 0;
		size_t high = stops.Count();
		while (low + 1 < high)
		{
			const size_t keep = low + (high - low) / 2;
			// A file name often differs only at the end. Prefer the
			// suffix when only one extra character fits.
			const size_t tail = position == Middle ? (keep + 1) / 2 : 0;
			candidate.assign(text, stops.Offset(keep - tail));
			candidate += "...";
			candidate += text + stops.Offset(stops.Count() - tail);
			if (fits(candidate.c_str()))
			{
				storage.swap(candidate);
				low = keep;
			}
			else
				high = keep;
		}
		return storage.c_str();
	}
}

#endif
