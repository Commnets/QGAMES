/** \ingroup SDL */
/*@{*/

/**
 *	@file
 *	File: sdlcore.hpp \n
 *	Framework: Commty Game Library (CGL) \n
 *	Description: Selects the SDL core header for the configured major version. \n
 */

#ifndef __QGAMES_SDLCORE__
#define __QGAMES_SDLCORE__

#ifndef QGAMES_SDL_VERSION
#error QGAMES_SDL_VERSION must be defined as 2 or 3.
#elif QGAMES_SDL_VERSION == 2
#include <SDL.h>
#elif QGAMES_SDL_VERSION == 3
#include <SDL3/SDL.h>
#else
#error Unsupported QGAMES_SDL_VERSION. Expected 2 or 3.
#endif

#endif

/*@}*/
