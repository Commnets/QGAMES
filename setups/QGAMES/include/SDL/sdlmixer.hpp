/** \ingroup SDL */
/*@{*/

/**
 *	@file
 *	File: sdlmixer.hpp \n
 *	Framework: Commty Game Library (CGL) \n
 *	Description: Selects the SDL_mixer header for the configured SDL version. \n
 */

#ifndef __QGAMES_SDLMIXER__
#define __QGAMES_SDLMIXER__

#include <SDL/sdlcore.hpp>

#if QGAMES_SDL_VERSION == 2
#include <SDL_mixer.h>
#elif QGAMES_SDL_VERSION == 3
#include <SDL3_mixer/SDL_mixer.h>
#endif

#endif

/*@}*/
