#ifndef CTP2_QUEUE_FILE_H
#define CTP2_QUEUE_FILE_H

#include "SavePath.h"

// Resolve the entire file before changing a city. The preview, custom queue
// and every selected city use the same list of database entries.
struct QueueFile
{
	struct Item { sint32 category; sint32 type; };
	std::vector<Item> items;

	bool Read(const SavePath &path);
	bool Write(const SavePath &path, const SavePath::Stamp &expected) const;
};

#endif
