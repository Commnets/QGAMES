#include "stdafx.h"

#if QGAMES_SDL_VERSION == 3 && defined (_CONSOLE)
#define SDL_MAIN_HANDLED
#endif

#include <SDL/sdlcore.hpp>

#if QGAMES_SDL_VERSION == 3
#include <SDL3/SDL_main.h>
#endif
#include "Game.hpp"

#if defined (_CONSOLE)
int _tmain (int argc, _TCHAR* argv [])
#elif QGAMES_SDL_VERSION == 2
#if _MSC_VER >= 1900
extern "C" FILE __iob_func [3] = { *stdin, *stdout, *stderr };
#endif
extern "C" int main (int argc, char* argv [])
#else
int main (int argc, char* argv [])
#endif
{
#if QGAMES_SDL_VERSION == 3 && defined (_CONSOLE)
	SDL_SetMainReady ();
#endif

#ifdef NDEBUG
	// In the release version, the resources are in a zip file
	// This instruction reads them and store in temporaly files when needed!
	// The resource reader is deleted at the end, and all the temporal file with them!
	QGAMES::InZipResourceReader rR 
		(QGAMES::ConfigurationFile (std::string (__GAME_CONFIGURATIONFILE__)).
			property (std::string (__GAME_DATADIRPROPERTYNAME__)));
#endif

	// Initialize the generic data...
	General::_e.initialize ();

	AticAtacGame game;
	game.setLinkDrawToFrameRate (true); 
	// The normal thing is to draw at the same pace than the frame rate...
	game.setPreLoad (true); 
	// The normal thing is to preload all componenets...
	game.exec ();
	return (0);
}