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
		m_displayText(priv ? "[P] (" : "[")
	{
		m_displayText += name;
		m_displayText += priv ? ") " : "] ";
		m_displayText += text;
	}

	sint32 m_sender;
	time_t m_timeAdded;
	std::string m_displayText;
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
