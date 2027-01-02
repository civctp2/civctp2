#ifndef CTP2_DISPLAY_TEXT_H
#define CTP2_DISPLAY_TEXT_H

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

// Search and ordering of translated labels only. Never use a display key
// for identity, file names, saved text, or simulation decisions.
namespace DisplayText
{
	// Unicode case folding with canonical composition, preserving accents.
	bool Fold(const char *text, std::string &key);

	// Compare normalized UTF-8 bytes, independently of the OS code page.
	// This gives a common order, without language-specific tailoring.
	std::string SortKey(const char *text);
	int Compare(const char *left, const char *right);

	// Some views group labels by a numeric field, e.g. the trading nation.
	// Text is borrowed only until the key for this row is built.
	struct Label
	{
		Label(const char *name, int group = 0) : text(name), section(group) {}
		const char *text;
		int section;
	};

	// Build both directions of the view without moving the records.
	// Equal display names retain database order, including after reload.
	template<class Index, class Name>
	void BuildIndex(Index count, Index *order, Index *rank, Name name, bool ascending = true)
	{
		if (count <= 0) return;
		std::vector<std::pair<int, std::string>> keys;
		keys.reserve(count);
		for (Index i = 0; i < count; ++i)
		{
			order[i] = i;
			const Label label = name(i);
			keys.emplace_back(label.section, SortKey(label.text));
		}
		std::stable_sort(order, order + count, [&keys, ascending](Index a, Index b)
		{
			return ascending ? keys[a] < keys[b] : keys[b] < keys[a];
		});
		for (Index i = 0; i < count; ++i)
			rank[order[i]] = i;
	}

	// Read each full label before moving any rows. Let the list move its
	// selection together with the items, including in a descending sort.
	template<class Index, class Name, class Swap>
	void SortRows(Index count, bool ascending, Name name, Swap swapRows)
	{
		if (count < 2) return;
		std::vector<Index> order(count), rank(count);
		BuildIndex(count, order.data(), rank.data(), name, ascending);
		for (Index i = 0; i < count; ++i)
		{
			while (rank[i] != i)
			{
				const Index dest = rank[i];
				swapRows(i, dest);
				std::swap(rank[i], rank[dest]);
			}
		}
	}
}

#endif
