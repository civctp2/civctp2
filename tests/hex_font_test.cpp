#include "../ctp2_code/ui/aui_common/HexFont.h"

#include <cassert>
#include <string>

static bool Load(HexFont &font, const std::string &data)
{
	std::FILE *file = std::tmpfile();
	assert(file && std::fwrite(data.data(), 1, data.size(), file) == data.size());
	std::rewind(file);
	const bool ok = font.Load(file);
	std::fclose(file);
	return ok;
}

int main(int argc, char **argv)
{
	HexFont font;
	const std::string a = "0030:" + std::string(32, 'f') + "\r\n";
	const std::string b = "01F030:8" + std::string(63, '0') + "\n";
	assert(!Load(font, ""));
	assert(!Load(font, a + a));
	assert(!Load(font, b + a));
	assert(!Load(font, a + "INVALID\n"));
	assert(!Load(font, "110000:" + std::string(32, 'F') + "\n"));
	assert(!Load(font, "0030:" + std::string(32, 'Z') + "\n"));
	assert(!Load(font, "0030:AA\n"));
	assert(Load(font, a + b));
	assert(!Load(font, "oops"));
	assert(!font.Find(0xf030));
	const auto *narrow = font.Find(0x30);
	const auto *wide = font.Find(0x1f030);
	assert(narrow && narrow->width == 8 && wide && wide->width == 16);
	uint8_t pixels[33 * 32 + 2];
	for (int height = 1; height <= 32; ++height)
	{
		std::memset(pixels, 7, sizeof(pixels));
		const int w = (height + 1) / 2;
		narrow->Draw(pixels + 1, 33, w, height);
		assert(pixels[0] == 7 && pixels[height * 33 + 1] == 7);
		for (int i = 0; i < height; ++i)
		{
			for (int j = 0; j < w; ++j) assert(pixels[i * 33 + 1 + j] == 255);
			assert(pixels[i * 33 + 1 + w] == 7);
		}
	}
	wide->Draw(pixels, 33, 16, 16);
	assert(pixels[0] == 255 && !pixels[1] && !pixels[33]);
	wide->Draw(pixels, 33, 8, 8);
	assert(pixels[0] == 64 && !pixels[1]);
	if (argc == 2)
	{
		std::FILE *file = std::fopen(argv[1], "rb");
		assert(file && font.Load(file));
		std::fclose(file);
		assert(font.Find(0x96e8) && font.Find(0x1f63a) && font.Find(0x1f344));
	}
	std::puts("HEX font passed");
}
