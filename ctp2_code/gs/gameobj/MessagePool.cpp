#include "c3.h"
#include "Unit.h"
#include "player.h"
#include "MessageData.h"
#include "message.h"
#include "MessagePool.h"

#include "network.h"
#include "civarchive.h"
#include "Globals.h"









MessagePool::MessagePool() : ObjPool(k_BIT_GAME_OBJ_TYPE_MESSAGE)
	{
	}









MessagePool::MessagePool(CivArchive &archive) : ObjPool(k_BIT_GAME_OBJ_TYPE_MESSAGE)
{
	Serialize(archive) ;
}

void MessagePool::Serialize(CivArchive &archive)
{
	MessageData	*newData;

	sint32 count = 0;

#define MSGPOOL_MAGIC 0xAF439F4E

	CHECKSERIALIZE

	if (archive.IsStoring())
	{
		archive.PerformMagic(MSGPOOL_MAGIC) ;
		ObjPool::Serialize(archive);
		for (size_t i = 0; i < k_OBJ_POOL_TABLE_SIZE; i++)
		{
			if(m_table[i])
			{
				count++;
			}
		}

		archive<<count;
		for(size_t i = 0; i < k_OBJ_POOL_TABLE_SIZE; i++)
		{
			if(m_table[i])
			{
				((MessageData *)(m_table[i]))->Serialize(archive) ;
			}
		}
	}
	else
	{
		archive.TestMagic(MSGPOOL_MAGIC) ;
		ObjPool::Serialize(archive);

		archive>>count;
		for(sint32 i = 0; i < count; i++)
		{
			newData = new MessageData(archive) ;
			Insert(newData) ;
		}
	}
}

Message MessagePool::Create(PLAYER_INDEX owner, PLAYER_INDEX sender, MESSAGE_TYPE type, MBCHAR *msg)
{
	MessageData* newData;

	Message newRequest(NewKey(k_BIT_GAME_OBJ_TYPE_MESSAGE));

	newData = new MessageData(newRequest, owner, sender, type, msg) ;
	Insert(newData) ;

	g_player[owner]->AddMessage(newRequest) ;
	DoNetwork(newData);

	return (newRequest) ;
}

Message MessagePool::Create(PLAYER_INDEX owner, MBCHAR *msg)
{
	MessageData* newData;

	Message newMessage(NewKey(k_BIT_GAME_OBJ_TYPE_MESSAGE));

	newData = new MessageData(newMessage, owner, PLAYER_INDEX_INVALID, 0, msg) ;
	Insert(newData) ;

	g_player[owner]->AddMessage(newMessage) ;

	DoNetwork(newData);

	return (newMessage) ;
}

Message MessagePool::Recreate(PLAYER_INDEX owner, MBCHAR *msg, MBCHAR *title)
{
	MessageData* newData;

	Message newMessage(NewKey(k_BIT_GAME_OBJ_TYPE_MESSAGE));

	newData = new MessageData(newMessage, owner, PLAYER_INDEX_INVALID, 0, msg) ;
	Insert(newData) ;

	if(title)
		newData->SetTitle(title);

	g_player[owner]->AddMessage(newMessage) ;

	DoNetwork(newData);

	return (newMessage) ;
}

Message MessagePool::Create(PLAYER_INDEX owner, MessageData *copy, uint32 ownerOnlyCity)
{
	MessageData *newData;
	Message newMessage(NewKey(k_BIT_GAME_OBJ_TYPE_MESSAGE));
	// One announcement can reach a city's owner and every rival. Only
	// the owner's copy should contain a link to the restricted city.
	const Unit city(ownerOnlyCity);
	const bool isOwner = ownerOnlyCity && city.IsValid() && city.GetOwner() == owner;
	newData = new MessageData(newMessage, copy, isOwner ? 0 : ownerOnlyCity);
	newData->SetOwner(owner);
	Insert(newData);
	g_player[owner]->AddMessage(newMessage);

	return newMessage;
}

Message MessagePool::ServerCreate()
{
	MessageData *newData;
	Message newRequest(NewKey(k_BIT_GAME_OBJ_TYPE_MESSAGE));
	newData = new MessageData(newRequest);
	Insert(newData);
	return newRequest;
}

void MessagePool::DoNetwork(MessageData *newData)
{
	return;
#if 0   // Unreachable
    if(g_network.IsClient()) {
		Assert(newData->GetSender() == g_network.GetPlayerIndex() ||
			   newData->GetSender() == PLAYER_INDEX_INVALID);
		if(newData->GetSender() == g_network.GetPlayerIndex() ||
			newData->GetSender() == PLAYER_INDEX_INVALID) {
			g_network.AddCreatedObject(newData);
			g_network.SendMessage(newData);
		}
	} else if(g_network.IsHost()) {
		if(newData->GetSender() != PLAYER_INDEX_INVALID) {
			g_network.Block(newData->GetSender());
		}
		g_network.Enqueue(newData);
		if(newData->GetSender() != PLAYER_INDEX_INVALID) {
			g_network.Unblock(newData->GetSender());
		}
	}
#endif
}

void MessagePool::NotifySlicReload()
{
	for(size_t i = 0; i < k_OBJ_POOL_TABLE_SIZE; i++) {
		if(m_table[i]) {
			((MessageData *)(m_table[i]))->NotifySlicReload();
		}
	}
}
