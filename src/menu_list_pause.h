// SF3500 port: the menu shown by Start during a level (not part of upstream Epiphany).
// Resume, the two volumes (applied at once), restart the level, back to the main menu.
#include "dephine.h"
#include "menu_list.h"
#include <vector>

#ifndef MENU_LIST_PAUSE_H_
#define MENU_LIST_PAUSE_H_

class Menu_Entry;

class Menu_List_Pause : public Menu_List
{
private:

	std::vector<Menu_Entry*> m_entries_list;

	Uint32 m_return_action;

public:
	enum{
		MENU_NONE,
		MENU_RESUME,
		MENU_RESTART,
		MENU_EXIT
	};

	Menu_List_Pause();

	~Menu_List_Pause();

	Uint32 get_return_action(){return m_return_action;}

	void action_left();

	void action_right();

	void action_up();

	void action_down();

	void action_press();

	void action_cancel(){m_return_action = MENU_RESUME;}

	Uint32 get_list_size(){return m_entries_list.size();}

	const char* get_menu_entry_string(Uint32 entry);

private:

	void apply_volumes();
};

#endif /*MENU_LIST_PAUSE_H_*/
