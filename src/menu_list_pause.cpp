// SF3500 port: see menu_list_pause.h.
#include "menu_list_pause.h"
#include "menu_entry_simple.h"
#include "menu_entry_ranged.h"
#include "sfx.h"
#include "music_manager.h"
#include <cassert>

enum { ENTRY_RESUME, ENTRY_SOUND, ENTRY_MUSIC, ENTRY_RESTART, ENTRY_EXIT };

Menu_List_Pause::Menu_List_Pause()
{
	m_return_action = MENU_NONE;

	m_selected = 0;

	m_entries_list.push_back(new Menu_Entry_Simple("Resume"));

	m_entries_list.push_back(new Menu_Entry_Ranged(0, Sample_Manager::instance()->get_max_volume(), "Sound Volume: ", Sample_Manager::instance()->get_volume()));

	m_entries_list.push_back(new Menu_Entry_Ranged(0, Music_Manager::instance()->get_max_volume(), "Music Volume: ", Music_Manager::instance()->get_volume()));

	m_entries_list.push_back(new Menu_Entry_Simple("Restart Level"));

	m_entries_list.push_back(new Menu_Entry_Simple("Exit to Main Menu"));
}

Menu_List_Pause::~Menu_List_Pause()
{
	for(Uint32 i=0; i<m_entries_list.size(); i++)
	{
		delete m_entries_list[i];
	}
}

void Menu_List_Pause::apply_volumes()
{
	Sample_Manager::instance()->set_volume(m_entries_list[ENTRY_SOUND]->get_value());
	Music_Manager::instance()->set_volume(m_entries_list[ENTRY_MUSIC]->get_value());
}

void Menu_List_Pause::action_press()
{
	switch(m_selected)
	{
		case ENTRY_RESUME:
			m_return_action = MENU_RESUME;
			break;
		case ENTRY_RESTART:
			m_return_action = MENU_RESTART;
			break;
		case ENTRY_EXIT:
			m_return_action = MENU_EXIT;
			break;
		default:
			break;
	}
}

void Menu_List_Pause::action_down()
{
	if(m_selected<m_entries_list.size()-1)
	{
		m_selected++;
	}
}

void Menu_List_Pause::action_up()
{
	if(m_selected>0)
	{
		m_selected--;
	}
}

void Menu_List_Pause::action_right()
{
	m_entries_list[m_selected]->action_right();
	apply_volumes();
}

void Menu_List_Pause::action_left()
{
	m_entries_list[m_selected]->action_left();
	apply_volumes();
}

const char* Menu_List_Pause::get_menu_entry_string(Uint32 entry)
{
	assert(entry<m_entries_list.size() && "Fatal: Accessing menu_entry outside limits");

	return m_entries_list[entry]->get_string();
}
