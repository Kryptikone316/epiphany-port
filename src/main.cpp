/***************************************************************************
                          main.cpp  -  description
                             -------------------
    begin                : Wed Aug 15 2001
    copyright            : (C) 2001 by Giuseppe "Quobod" D'Aqu�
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
#include <SDL/SDL.h>
#include "surface_manager.h"
#include "resource_factory.h"
#include "music_manager.h"
#include "sfx.h"
#include "input.h"
#include "fonts/font_manager.h"
#include "game.h"
#include "screen.h"




#include "commandline_configuration.h"

#ifdef SF3500
#include <cstdlib>
#include "sf3500_glue.h"
#endif



	const char* get_title()
	{
		
		return PACKAGE;
	
	}

	void init_modules()
	{
	
#ifdef SF3500
		// No SDL audio device on this handheld: video and timers only, sound goes through the
		// glue's own mixer (see Mix_OpenAudio).
		sf3500_init();
		SDL_Init ( SDL_INIT_VIDEO | SDL_INIT_TIMER );
#else
		SDL_Init ( SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER );
		
		SDL_Delay(1000);
#endif

		Input::instance()->init();
		
		Screen::instance();
		
		Resource_Factory::instance();
			
		Sample_Manager::instance();
		
		Music_Manager::instance();

		SDL_WM_SetCaption(get_title(), NULL);
	
	}
	
	void deinit_modules()
	{
		
		Surface_Manager::instance()->deinit();
		
		Music_Manager::instance()->deinit();
		
		Sample_Manager::instance()->deinit();
		
		Font_Manager::instance()->deinit();
		
		Resource_Factory::instance()->deinit();
		
		SDL_Quit();
	
	}	
		

	int main(int argc, char* argv[])
	{
				
		bool disable_frame_limiter = false;
		
		bool using_another_map = false;
		
		bool disable_music = false;
		
		bool print_help = false;
		
		Uint32 frame_skip = 0;
		
		CommandlineConfiguration* cmdconf = new CommandlineConfiguration(argc, argv);
		
		if(cmdconf->get_bool(std::string("cmd"), std::string("help"), print_help))
		{
			printf("Epiphany 0.7.0\n");
			printf("Options:\n");
			printf("\t--help\t\t\t\tprint this help\n");
			printf("\t--frame-skip <n>\t\tskip <n> frames\n");
			printf("\t--disable-frame-limiter\t\tdisable frame limiter\n");
			printf("\t--map <map_path>\t\tplay <map_path> as level\n");
			printf("\t--disable-music\t\tDon't play music\n");
			return 0;
			
		}
		
		init_modules();	

		std::string map_name; 
		
		using_another_map = cmdconf->get_string(std::string("cmd"), std::string("map"), map_name);
			
		
		
		cmdconf->get_bool(std::string("cmd"), std::string("disable-frame-limiter"), disable_frame_limiter);
			
		if(cmdconf->get_int(std::string("cmd"), std::string("frame-skip"), frame_skip) == false)
		{
			frame_skip = 1;
		}
		
		cmdconf->get_bool(std::string("cmd"), std::string("disable-music"), disable_music);
		
		if(disable_music == true)
		{
			Music_Manager::instance()->disable_music();
		}
		
			

		Game* game = Game::instance();
		
		game->set_frame_skip(frame_skip);
		
		if(disable_frame_limiter == true)
		{
			game->set_frame_limiter_enabled(false);
		}
		
		if(using_another_map == true)
		{
			printf("Map name: %s\n", map_name.c_str());
			
			game->play_level(map_name.c_str());
		}
		else
		{
			game->go();
		}
		
		DEBOUT("Exiting game::go().\n");
			
	
		deinit_modules();
		
		delete game;

		
		DEBOUT("\tExiting.\n");
		return 0;
	
	}
	
	


#ifdef SF3500
// Select + Start: keep the settings (volumes, last level) and leave from wherever the game is.
void sf3500_game_exit()
{
	Epiconfig::instance()->set_volume_sound(Sample_Manager::instance()->get_volume());
	Epiconfig::instance()->set_volume_music(Music_Manager::instance()->get_volume());
	delete Game::instance();	// its destructor saves the settings file
	exit(0);	// sf3500_shutdown() runs from atexit
}
#endif
