// SF3500 port: see menu_entry_season.h.
#include "dephine.h"
#include "menu_entry_season.h"
#include "epiconfig.h"
#include "surface_manager.h"
#include "fonts/font_manager.h"

Menu_Entry_Season::Menu_Entry_Season(Uint32 current_theme):
	Menu_Entry_Ranged(0, Epiconfig::THEME_COUNT-1, "Season: ", current_theme)
{
}

const char* Menu_Entry_Season::get_string()
{
	static std::string result;
	result = m_string + Epiconfig::theme_title(m_current_value);
	return result.c_str();
}

// The artwork is swapped at once, so the menu itself shows the new season.
void Menu_Entry_Season::apply()
{
	Epiconfig::instance()->set_theme(m_current_value);
	Surface_Manager::instance()->reload();
	Font_Manager::instance()->reload();
}

void Menu_Entry_Season::action_left()
{
	m_current_value = (m_current_value + Epiconfig::THEME_COUNT - 1) % Epiconfig::THEME_COUNT;
	apply();
}

void Menu_Entry_Season::action_right()
{
	m_current_value = (m_current_value + 1) % Epiconfig::THEME_COUNT;
	apply();
}
