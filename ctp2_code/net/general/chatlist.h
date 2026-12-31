#ifndef xCHAT_LIST_H__
#define xCHAT_LIST_H__

#include "pointerlist.h"
#include <string>

#define k_CHAT_TEXT_TIME 15

class ChatText
{
  public:
	ChatText(sint32 sender, const char *name, const char *text, bool priv)
	:	m_sender(sender),
		m_timeAdded(time(0)),
		m_prefix(priv ? "[P] (" : "["),
		m_text(text)
	{
		m_prefix += name;
		m_prefix += priv ? ") " : "] ";
	}

	// System messages come from the language pack, just like sender names.
	bool IsSystem() const { return m_sender == 0; }

	sint32 m_sender;
	time_t m_timeAdded;
	std::string m_prefix;
	std::string m_text;
};

class ChatList
{
  public:
	PointerList<ChatText> m_list;

	ChatList() {}

	~ChatList() {
		m_list.DeleteAll();
	}

	const ChatText &AddLine(sint32 sender, const char *name, const char *text, bool priv)
	{
		ChatText *line = new ChatText(sender, name, text, priv);
		m_list.AddHead(line);
		return *line;
	}

	void RemoveExpired() {
		while(m_list.GetTail() && (m_list.GetTail()->m_timeAdded + k_CHAT_TEXT_TIME < time(0))) {
			delete m_list.RemoveTail();
		}
	}
};

#endif
