#include "../ctp2_code/ui/interface/MessagePreview.h"
#include <cassert>

int main()
{
	using namespace MessagePreview;
	const std::string date = std::string(512, 'x') + u8" <травень>";
	std::string text = Format(date.c_str(), u8"<c:123>Київ</c>\n東");
	assert(text == date + u8": Київ 東");
	const size_t next = BreakLine(text, date.size() + 2);
	assert(text == date + u8":\nКиїв 東" && text.substr(next) == u8"Київ 東");
	std::string word = u8"Łódź風";
	const size_t index = BreakLine(word, std::string(u8"Łódź").size());
	assert(index == word.find(u8"風"));
	assert(word == u8"Łódź\n風");
	assert(Format("1", nullptr) == "1: ");
	assert(Format("2", u8"x < y") == "2: x < y");
}
