/** \ingroup SDL */
/*@{*/

/**
 *	@file
 *	File: sdlgfx.hpp \n
 *	Framework: Commty Game Library (CGL) \n
 *	Description: Selects the SDL_gfx header for the configured major version. \n
 */

#ifndef __QGAMES_SDLGFX__
#define __QGAMES_SDLGFX__

#include <SDL/sdlcore.hpp>

#if QGAMES_SDL_VERSION == 2
#include <SDL2_gfxPrimitives.h>
#elif QGAMES_SDL_VERSION == 3
#include <SDL3_gfxPrimitives.h>
#endif

#endif

/*@}*/
