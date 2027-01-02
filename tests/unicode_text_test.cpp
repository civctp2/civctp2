// From the repository root, build utf8proc.c with a C compiler, then link
// its object with this file, ui/interface/String_Search.cpp,
// gs/fileio/{Utf8,DisplayText,Graphemes}.cpp in C++11.
// Use -DUTF8PROC_STATIC for C, and /utf-8 for MSVC.
#include "../ctp2_code/ui/interface/String_Search.h"
#include "../ctp2_code/ui/aui_common/TextFit.h"
#include "../ctp2_code/gs/fileio/Graphemes.h"
#include "../ctp2_code/gs/fileio/DisplayText.h"
#include "../ctp2_code/ui/netshell/LobbyText.h"
#include <cassert>
#include <cstring>
#include <cstdio>

int main()
{
	const String_Search energy(u8"эЛЕКТРичествО");
	assert(energy.Search(u8"Электричество открывает"));
	assert(!energy.Search(u8"ЭЛЕКТРО"));
	assert(!energy.Search(nullptr));
	assert(!energy.Search(""));
	assert(String_Search("STRASSE").Search(u8"Die Straße"));
	assert(String_Search(u8"ΚΌΣΜΟΣ").Search(u8"κόσμος"));
	assert(String_Search(u8"E\u0301COLE").Search(u8"École"));
	assert(!String_Search("ecole").Search(u8"école"));
	assert(String_Search(u8"雨😺").Search(u8"Łódź 雨😺"));
	assert(String_Search("").Search("all"));
	assert(!String_Search("\xc0\x80").Search("bad"));
	assert(!String_Search(std::string("abc\0d", 5)).Search("abc"));
	assert(!String_Search("a").Search("a\xd9"));
	assert(!String_Search(std::string(200, 'a')).Search(std::string(199, 'a').c_str()));
	std::puts("Unicode search passed");

	// Same labels that sorted as Zulus, Romans, Russians on CP1251.
	const char *const names[] = {
		u8"Зулусы", u8"Римляне", u8"Русские", u8"Бразильцы",
		u8"Англичане", u8"Австралийцы", u8"американцы", u8"РУССКИЕ"
	};
	const int expected[] = {5, 6, 4, 3, 0, 1, 2, 7};
	int order[8], rank[8], calls = 0;
	auto label = [&](int i) { ++calls; return names[i]; };
	DisplayText::BuildIndex(0, order, rank, label);
	DisplayText::BuildIndex(8, order, rank, label);
	assert(calls == 8);
	for (int i = 0; i < 8; ++i)
	{
		assert(order[i] == expected[i]);
		assert(rank[order[i]] == i);
		if (i) assert(DisplayText::Compare(names[order[i-1]], names[order[i]]) <= 0);
	}
	assert(DisplayText::Compare(u8"Straße", "STRASSE") == 0);
	assert(DisplayText::Compare(u8"e\u0301COLE", u8"École") == 0);
	assert(DisplayText::Compare("ecole", u8"école") != 0);
	assert(DisplayText::Compare(u8"日", u8"月") < 0);
	assert(DisplayText::Compare(nullptr, "") == 0);
	assert(DisplayText::Compare("\xff", u8"風") > 0);
	// Keep equal keys in their original order in both directions. Long
	// city names with the same visible prefix must still sort by the tail.
	const char *const cities[] = {
		u8"Рио-Куарто", u8"Рио-де-Жанейро", u8"МОСКВА", u8"москва", u8"Рио-де-Жанейро 2"
	};
	for (bool ascending : {true, false})
	{
		int rows[] = {0, 1, 2, 3, 4};
		int reads = 0;
		DisplayText::SortRows(5, ascending,
			[&](int i) { ++reads; return cities[rows[i]]; },
			[&](int a, int b) { assert(reads == 5); std::swap(rows[a], rows[b]); });
		const int forward[] = {2, 3, 1, 4, 0};
		const int backward[] = {0, 4, 1, 2, 3};
		assert(reads == 5);
		for (int i = 0; i < 5; ++i) assert(rows[i] == (ascending ? forward[i] : backward[i]));
	}
	// The trading nation remains the primary order. Case folding applies
	// only to the city names within each nation.
	const int nations[] = {3, 3, 5, 5, 1};
	int trade[] = {0, 1, 2, 3, 4};
	DisplayText::SortRows(5, true,
		[&](int i) { return DisplayText::Label(cities[trade[i]], nations[trade[i]]); },
		[&](int a, int b) { std::swap(trade[a], trade[b]); });
	const int grouped[] = {4, 1, 0, 2, 3};
	for (int i = 0; i < 5; ++i) assert(trade[i] == grouped[i]);
	std::puts("UTF-8 display order and inverse index passed");

	// Unit-width graphemes allow exact checks without a platform font.
	std::string storage;
	const auto fit = [&storage](const char *source, size_t count, TextFit::Position position)
	{
		return std::string(TextFit::Label(source, position, storage, [count](const char *value)
		{
			return Utf8::Graphemes(value).Count() <= count;
		}));
	};
	const char *file = u8"e\u0301月11111🇵🇱👩‍🚀";
	assert(fit(file, 9, TextFit::Middle) == file);
	assert(fit(file, 7, TextFit::Middle) == u8"e\u0301月...🇵🇱👩‍🚀");
	assert(fit(file, 6, TextFit::Middle) == u8"e\u0301...🇵🇱👩‍🚀");
	assert(fit(file, 6, TextFit::End) == u8"e\u0301月1...");
	assert(fit(file, 4, TextFit::Middle) == u8"...👩‍🚀");
	assert(fit(file, 3, TextFit::End) == "...");
	assert(fit(file, 2, TextFit::Middle).empty());
	assert(fit("", 0, TextFit::End).empty());
	assert(fit("a", 0, TextFit::Middle).empty());
	assert(fit("a", 1, TextFit::Middle) == "a");
	assert(fit(u8"Κиїв Łódź Δ 水", 8, TextFit::Middle) != fit(u8"Κиїв Łódź Δ 風", 8, TextFit::Middle));
	const char *mixed = u8"Łódź風中";
	auto bytes = [](const char *value) { return std::strlen(value) <= 9; };
	assert(std::string(TextFit::Label(mixed, TextFit::Middle, storage, bytes)) == u8"Ł...中");

	// A measured cut can land inside a multi-byte character or cluster.
	// Compare every byte position with the full index used by edit fields.
	const char row[] = u8"e\u0301Е\u0308👩‍🚀🇵🇱🇨🇿क्ष\r\nX";
	const char *rowEnd = row + sizeof(row) - 1;
	const Utf8::Graphemes index(row);
	for (size_t i = 0; i <= index.Count(); ++i)
	{
		const size_t start = index.Offset(i);
		const char *p = row + start;
		for (size_t limit = 0; limit <= sizeof(row) - start; ++limit)
		{
			const size_t floor = index.Floor(start + limit) - start;
			const size_t wrap = floor ? floor : index.Right(start) - start;
			assert(Utf8::FitGraphemes(p, rowEnd, limit, Utf8::Overflow::Truncate) == floor);
			assert(Utf8::FitGraphemes(p, rowEnd, limit, Utf8::Overflow::Wrap) == wrap);
		}
	}
	assert(Utf8::FitGraphemes(row, row + 1, 0, Utf8::Overflow::Wrap) == 1);

	const Utf8::Graphemes empty("");
	assert(empty.Left(0) == 0 && empty.Right(0) == 0 && empty.Floor(10) == 0);
	const Utf8::Graphemes text(u8"Ae\u0301B 👩‍🚀🇵🇱🇨🇿");
	assert(text.Right(1) == 4 && text.Left(4) == 1);
	assert(text.Floor(2) == 1 && text.Ceil(3) == 4);
	assert(text.Left(6, true) == 0 && text.Right(0, true) == 5);
	assert(text.Left(17) == 6 && text.Right(6) == 17);
	assert(text.Right(17) == 25 && text.Right(25) == 33);
	assert(text.Right(33) == 33 && text.Left(0) == 0);
	const Utf8::Graphemes wide(L"Ae\u0301B \U0001f469\u200d\U0001f680");
	assert(wide.Right(1) == 3 && wide.Left(3) == 1);
	assert(wide.Right(5) == (sizeof(wchar_t) == 2 ? 10 : 8));
	assert(Utf8::Graphemes(u8"Йо́ж Ł").Right(0, true) == 8);
	assert(Utf8::Graphemes(u8"𐐒𐐩").Right(0, true) == 8);
	const char letters[] = u8"e\u0301a\u0306\u0300 Ж";
	const char *cursor = letters, *end = letters + sizeof(letters) - 1;
	assert(Utf8::NextGlyph(cursor, end) == 0xe9 && cursor == letters + 3);
	assert(Utf8::NextGlyph(cursor, end) == 0x1eb1 && cursor == letters + 8);
	assert(Utf8::NextGlyph(cursor, end) == 32);
	assert(Utf8::NextGlyph(cursor, end) == 0x416 && cursor == end);
	// Hangul uses both algorithmic steps. The Bengali vowel uses the
	// composition table even though its second part has combining class zero.
	const char syllables[] = u8"\u1100\u1161\u11a8\u09c7\u09be";
	cursor = syllables;
	end = syllables + sizeof(syllables) - 1;
	assert(Utf8::NextGlyph(cursor, end) == 0xac01 && cursor == syllables + 9);
	assert(Utf8::NextGlyph(cursor, end) == 0x09cb && cursor == end);
	const char player[] = u8"Київ Łódź Δ 風";
	assert(sizeof(player) == 24);
	assert(LobbyText::Room("Spiel von %s", player, 31) == u8"Spiel von Київ Łódź Δ");
	assert(LobbyText::Room("%s's Game", player, 31) == std::string(player) + "'s Game");
	assert(LobbyText::Room("%s's Game", player, 31, 2) == u8"Київ Łódź Δ's Game 2");
	assert(LobbyText::Room("%s!", u8"Ae\u0301B", 4) == "A!");
	assert(LobbyText::Room("%s!", u8"Ł👩‍🚀B", 9) == u8"Ł!");
	assert(LobbyText::Room("no slot", player, 31) == player);
	const std::string line = std::string(236, 'a') + u8"😺";
	assert(LobbyText::Line(player, " (private)", line.c_str()) ==
	       std::string("<") + player + " (private):> " + line + "\n");
	std::puts("Grapheme boundaries and display composition passed");
}
