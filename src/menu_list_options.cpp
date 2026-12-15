/***************************************************************************
                          menu_list_options.cpp  -  description
                             -------------------
    begin                : Jun 13 2007
    copyright            : (C) 2007 by Giuseppe D'Aqui'
    email                : kumber@tiscalinet.it
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License, Version 2,      *
 *   as published by the Free Software Foundation.                         *
 *                                                                         *
 ***************************************************************************/

#include "dephine.h"
#include "menu_list_options.h"
#include "menu_entry.h"
#include "menu_entry_simple.h"
#include "menu_entry_ranged.h"
#ifdef SF3500
#include "menu_entry_season.h"
#endif
#include "sfx.h"
#include "music_manager.h"
#include <vector>
#include <cassert>




Menu_List_Options::Menu_List_Options()
{
	m_return_action = Menu_List_Options::MENU_NONE;
	
	m_selected = 0;
	
	m_reset_armed = false;
	m_reset_requested = false;
	
	m_entries_list.push_back(new Menu_Entry_Ranged(0, Sample_Manager::instance()->get_max_volume(), "Sound Volume: ", Sample_Manager::instance()->get_volume()));
	
	//TODO insert music volume control
	m_entries_list.push_back(new Menu_Entry_Ranged(0, Music_Manager::instance()->get_max_volume(), "Music Volume: ", Music_Manager::instance()->get_volume()));
	
#ifdef SF3500
	m_entries_list.push_back(new Menu_Entry_Season(Epiconfig::instance()->get_theme()));
	
	m_entries_list.push_back(new Menu_Entry_Simple("Reset Game"));
#endif
	
	m_entries_list.push_back(new Menu_Entry_Simple("Back"));
	
}




Menu_List_Options::~Menu_List_Options()
{
	for(Uint32 i=0; i<m_entries_list.size(); i++)
	{
		delete m_entries_list[i];
	}
}




void Menu_List_Options::disarm_reset()
{
#ifdef SF3500
	if(m_reset_armed)
	{
		m_reset_armed = false;
		static_cast<Menu_Entry_Simple*>(m_entries_list[m_entries_list.size()-2])->set_string("Reset Game");
	}
#endif
}

void Menu_List_Options::action_press()
{
#ifdef SF3500
	// "Reset Game" (the row before Back): the first press asks, the second one confirms
	if(m_selected == m_entries_list.size()-2)
	{
		if(m_reset_armed)
		{
			m_reset_requested = true;
			m_reset_armed = false;
			static_cast<Menu_Entry_Simple*>(m_entries_list[m_selected])->set_string("Back to level 0 - done");
		}
		else
		{
			m_reset_armed = true;
			static_cast<Menu_Entry_Simple*>(m_entries_list[m_selected])->set_string("Reset to level 0? Press A");
		}
		m_return_action = MENU_NONE;
		return;
	}
	disarm_reset();
#endif
	m_entries_list[m_selected]->action_press();
	
	// the last entry is Back (SF3500: the Season row sits before it)
	if(m_selected == m_entries_list.size()-1)
	{
		m_return_action = MENU_OK;
		Sample_Manager::instance()->set_volume(m_entries_list[0]->get_value());
		Music_Manager::instance()->set_volume(m_entries_list[1]->get_value());
	}
	else
	{
		m_return_action = MENU_NONE;
	}
	
}





void Menu_List_Options::action_down()
{
	
	if(m_selected<m_entries_list.size()-1)
	{
		disarm_reset();

		m_selected++;

	}

}




void Menu_List_Options::action_up()
{
	
	if(m_selected>0)
	{
		disarm_reset();

		m_selected--;

	}

}




void Menu_List_Options::action_right()
{
	disarm_reset();
	m_entries_list[m_selected]->action_right();
}




void Menu_List_Options::action_left()
{
	disarm_reset();
	m_entries_list[m_selected]->action_left();
}




const char* Menu_List_Options::get_menu_entry_string(Uint32 entry)
{
	assert(entry<m_entries_list.size() && "Fatal: Accessing menu_entry outside limits");

	return m_entries_list[entry]->get_string();
}




Uint32 Menu_List_Options::get_list_size()
{
	return m_entries_list.size();
		
}




Uint32 Menu_List_Options::get_return_action()
{
	return m_return_action;
}


