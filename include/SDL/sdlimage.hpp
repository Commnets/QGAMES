/** \ingroup SDL */
/*@{*/

/**
 *	@file
 *	File: sdlimage.hpp \n
 *	Framework: Commty Game Library (CGL) \n
 *	Description: Selects SDL_image and manages the lifetime of loaded surfaces. \n
 */

#ifndef __QGAMES_SDLIMAGE__
#define __QGAMES_SDLIMAGE__

#include <SDL/sdlcore.hpp>
#include <memory>

#if QGAMES_SDL_VERSION == 2
#include <SDL_image.h>
#else
#include <SDL3_image/SDL_image.h>
#endif

struct SDLImageSurfaceDeleter
{
	void operator () (SDL_Surface* surface) const
	{
#if QGAMES_SDL_VERSION == 2
		SDL_FreeSurface (surface);
#else
		SDL_DestroySurface (surface);
#endif
	}
};

using SDLImageSurface = std::unique_ptr <SDL_Surface, SDLImageSurfaceDeleter>;

#endif

/*@}*/
