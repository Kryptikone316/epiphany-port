// SF3500 port: the "Season" row of the options menu (not part of upstream Epiphany).
#ifndef MENU_ENTRY_SEASON_H_
#define MENU_ENTRY_SEASON_H_

#include "menu_entry_ranged.h"

class Menu_Entry_Season : public Menu_Entry_Ranged
{
	public:

		Menu_Entry_Season(Uint32 current_theme);

		const char* get_string();

		void action_left();

		void action_right();

	private:

		void apply();
};

#endif /*MENU_ENTRY_SEASON_H_*/
