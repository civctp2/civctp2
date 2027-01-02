#include "../ctp2_code/gs/gameobj/ArmyLabel.h"
#include <cassert>
#include <cstdio>

int main()
{
	ArmyLabel original, restored;
	assert(original.Tag() == 0);
	assert(std::string(original.Display("Army #", 17)) == "Army #17");
	assert(original.Assign(-2, ""));
	assert(std::string(original.Display("Truppe #", 17)) == "Truppe #2");
	assert(restored.Assign(original.Tag(), original.Custom()));
	assert(std::string(restored.Display(u8"Армія №", 17)) == u8"Армія №2");

	for (const std::string &name : {std::string("Truppe #2"), std::string(u8"Київ Łódź Δ é 雨"),
	                                std::string(ArmyLabel::Capacity - 1, 'a')})
	{
		assert(original.Assign(static_cast<int32_t>(name.size()), name));
		assert(restored.Assign(original.Tag(), original.Custom()));
		assert(restored.Display("Army #", 17) == name);
	}
	const std::string before = restored.Custom();
	assert(!restored.Assign(2, "a"));
	assert(!restored.Assign(-1, "a"));
	assert(!restored.Assign(INT32_MIN, ""));
	assert(!restored.Assign(1, "\xc5"));
	assert(!restored.Assign(3, std::string("a\0b", 3)));
	assert(!restored.Assign(ArmyLabel::Capacity, std::string(ArmyLabel::Capacity, 'a')));
	assert(restored.Custom() == before);
	std::puts("Army label tests passed");
}
