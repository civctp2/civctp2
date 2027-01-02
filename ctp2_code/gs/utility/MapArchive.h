#ifndef CTP2_MAP_ARCHIVE_H
#define CTP2_MAP_ARCHIVE_H

#include "MapText.h"
#include <utility>

// SLIC Export / Import, inside the U8M2 envelope. The tag is the value
// of the historical multi-character constant, stored little-endian.
namespace MapArchive
{
	constexpr uint32_t Tag(const char (&id)[5])
	{
		return uint32_t(id[0]) << 24 | uint32_t(id[1]) << 16 |
		       uint32_t(id[2]) << 8  | uint32_t(id[3]);
	}

	struct Limits
	{
		size_t players, civilisations, terrainTypes, nameBytes;
		int minimumSide;
	};

	template<typename T> struct PlayerData
	{
		uint8_t player;
		std::vector<T> values;
	};

	struct Piece
	{
		int16_t x, y;
		int32_t type;
		uint8_t owner;
	};

	struct Data
	{
		int16_t width, height;
		std::vector<uint8_t> terrain, huts;
		std::vector<uint32_t> environment;
		std::vector<PlayerData<uint16_t>> vision;
		std::vector<PlayerData<uint8_t>> advances;
		std::vector<std::string> unitTypes, improvementTypes, advanceTypes;
		std::vector<Piece> units, improvements;
		std::vector<MapText::City> cities;
		std::vector<MapText::Civilisation> civilisations;

		bool Contains(int16_t x, int16_t y) const
		{
			return x >= 0 && x < width && y >= 0 && y < height;
		}

		template<typename T> bool ReadGrid(MapText::Reader &block, std::vector<T> &values) const
		{
			int16_t w, h;
			return block.Get(w) && w == width && block.Get(h) && h == height &&
			       block.Values(terrain.size(), values) && block.Done();
		}

		// UNIT groups have a 32-bit count and an owner on each unit.
		// IMPS groups have an 8-bit count and no owners.
		bool ReadPieces(MapText::Reader block, size_t players, bool isUnit)
		{
			const size_t types = isUnit ? unitTypes.size() : improvementTypes.size();
			std::vector<Piece> &pieces = isUnit ? units : improvements;
			int32_t count;
			if (!block.Get(count) || count < 0 || size_t(count) > terrain.size()) return false;
			std::vector<bool> used(terrain.size());
			for (int32_t i = 0; i < count; ++i)
			{
				Piece piece = {};
				if (!block.Get(piece.x) || !block.Get(piece.y) || !Contains(piece.x, piece.y))
					return false;
				const size_t cell = piece.y * width + piece.x;
				if (used[cell]) return false;
				used[cell] = true;
				int32_t entries;
				if (isUnit)
				{
					if (!block.Get(entries) || entries < 0) return false;
				}
				else
				{
					uint8_t n;
					if (!block.Get(n)) return false;
					entries = n;
				}
				for (int32_t j = 0; j < entries; ++j)
				{
					if (isUnit && (!block.Get(piece.owner) || piece.owner >= players)) return false;
					if (!block.Get(piece.type) || piece.type < 0 || size_t(piece.type) >= types)
						return false;
					pieces.push_back(piece);
				}
			}
			return block.Done();
		}

		bool Read(MapText::Reader input, const Limits &limits)
		{
			*this = Data();
			MapText::Reader block(nullptr, 0);
			if (!input.Block(Tag("TERR"), block) ||
			    !block.Get(width) || width < limits.minimumSide ||
			    !block.Get(height) || height < limits.minimumSide ||
			    !block.Values(size_t(width) * height, terrain) || !block.Done()) return false;
			for (uint8_t type : terrain)
				if (type >= limits.terrainTypes) return false;

			std::vector<bool> visible(limits.players);
			while (input.NextIs(Tag("VISN")))
			{
				PlayerData<uint16_t> view;
				if (!input.Block(Tag("VISN"), block) || !block.Get(view.player) ||
				    view.player >= limits.players || visible[view.player] ||
				    !ReadGrid(block, view.values)) return false;
				visible[view.player] = true;
				vision.push_back(std::move(view));
			}
			if (!input.Block(Tag("TENV"), block) || !ReadGrid(block, environment) ||
			    !input.Block(Tag("UTYP"), block) ||
			    !MapText::Identifiers(block, limits.nameBytes, unitTypes) ||
			    !input.Block(Tag("UNIT"), block) || !ReadPieces(block, limits.players, true))
				return false;

			if (input.NextIs(Tag("NCTY")))
			{
				if (!input.Block(Tag("NCTY"), block) ||
				    !MapText::Cities(block, limits.players, limits.nameBytes, cities)) return false;
				std::vector<bool> occupied(terrain.size());
				for (const MapText::City &city : cities)
				{
					if (!Contains(city.x, city.y) || city.population < 0) return false;
					const size_t cell = city.y * width + city.x;
					if (occupied[cell]) return false;
					occupied[cell] = true;
				}
			}
			if (!input.Block(Tag("ITYP"), block) ||
			    !MapText::Identifiers(block, limits.nameBytes, improvementTypes) ||
			    !input.Block(Tag("IMPS"), block) || !ReadPieces(block, limits.players, false) ||
			    !input.Block(Tag("ATYP"), block) ||
			    !MapText::Identifiers(block, limits.nameBytes, advanceTypes)) return false;

			std::vector<bool> researched(limits.players);
			while (input.NextIs(Tag("PADV")))
			{
				PlayerData<uint8_t> list;
				uint16_t n;
				if (!input.Block(Tag("PADV"), block) || !block.Get(list.player) ||
				    list.player >= limits.players || researched[list.player] ||
				    !block.Get(n) || n != advanceTypes.size() ||
				    !block.Values(n, list.values) || !block.Done()) return false;
				researched[list.player] = true;
				advances.push_back(std::move(list));
			}
			return input.Block(Tag("HUTS"), block) && ReadGrid(block, huts) &&
			       input.Block(Tag("CIVS"), block) &&
			       MapText::Civilisations(block, limits.players, limits.civilisations,
			                              limits.nameBytes, civilisations) && input.Done();
		}
	};
}

#endif
