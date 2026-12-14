/***************************************************************************
                          resource_factory.cpp  -  description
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

#include "resource_factory.h"
#include "dephine.h"
#include <cstdio>
#include <cassert>



void Resource_Factory::init()
{
	//portability "quick hack" :)
	#ifdef _WIN32
	m_resource_path=".";
	#else
	m_resource_path=RESOURCE_PATH;
	#endif
	DEBWARN("Resource_path: "<<m_resource_path<<"\n");

	FILE * pFile;
	
	std::string res_path_string(m_resource_path);
	
	
  	pFile = fopen ((res_path_string+"/epiphany.scr").c_str(),"r");
 	 if (pFile==NULL)
  	{
   		DEBWARN("Warning: "<<res_path_string<<" not found.\n");
		res_path_string="./data";
		pFile = fopen ((res_path_string+"/epiphany.scr").c_str(),"r");
 	 	if (pFile==NULL)
  		{
   			DEBWARN("Warning: "<<res_path_string<<" not found.\n");
			res_path_string="../data";
			pFile = fopen ((res_path_string+"/epiphany.scr").c_str(),"r");
 	 		if (pFile==NULL)
  			{
   				DEBWARN("Warning: "<<res_path_string<<" not found.\n");
				assert(!"Error: epiphany.scr not found.\n");
  			}
  		}
  	}
  	
  	if(pFile!=NULL)
  	{
  		fclose(pFile);
  	}
  	else
  	{
  		assert(!"Error: sprites.scr not found.\n");
  	}
  	
  	m_resource_path = res_path_string.c_str();

	DEBOUT("Using "<<m_resource_path<<"/epiphany.scr"<<" as resource script.\n");
}

std::string Resource_Factory::themed_path(const std::string& path)
{
	Uint32 theme = Epiconfig::instance()->get_theme();
	std::string prefix = m_resource_path + "/gfx/";
	if(theme == 0 || path.compare(0, prefix.size(), prefix) != 0)
	{
		return path;
	}
	std::string themed = m_resource_path + "/themes/" + Epiconfig::theme_dir(theme) + "/gfx/" + path.substr(prefix.size());
	FILE* f = fopen(themed.c_str(), "rb");
	if(f == NULL)
	{
		return path;
	}
	fclose(f);
	return themed;
}

void Resource_Factory::deinit()
{
	
}

// begin Singleton stuff

Resource_Factory* Resource_Factory::_instance = 0;

Resource_Factory* Resource_Factory::instance()
{
	if (_instance == 0)
	{
		_instance = new Resource_Factory();
		_instance->init();
	}
	return _instance;
}

//end Singleton stuff
