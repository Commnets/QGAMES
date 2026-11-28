#include "stdafx.h"

#ifndef QGAMES_SDL_VERSION
#error QGAMES_SDL_VERSION must be defined as 2 or 3.
#elif QGAMES_SDL_VERSION == 2
#include <SDL.h>
#include <SDL2_gfxPrimitives.h>
#elif QGAMES_SDL_VERSION == 3
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_gfxPrimitives.h>
#else
#error Unsupported QGAMES_SDL_VERSION. Expected 2 or 3.
#endif

#include <iostream>
#include <string>

SDL_Window* _window;
SDL_Renderer* _renderer;

#define _WIDTHWINDOW	600
#define _HEIGHTWINDOW	480

SDL_Texture* _texture1;
SDL_Texture* _texture2;
SDL_Texture* _texture3;
SDL_Texture* _texture4;
int _txtWidth, _txtHeight;

int _add;

bool initSDL ()
{
#if QGAMES_SDL_VERSION == 2
	if (SDL_Init (SDL_INIT_EVERYTHING) != 0)
#else
	SDL_SetMainReady ();
	if (!SDL_Init (SDL_INIT_VIDEO))
#endif
	{
		std::cout << "SDL_Init Error: " << SDL_GetError () << std::endl;
		return (false);
	}

#if QGAMES_SDL_VERSION == 2
	_window = SDL_CreateWindow ("Hello World!", 100, 100, _WIDTHWINDOW, _HEIGHTWINDOW, SDL_WINDOW_SHOWN);
#else
	_window = SDL_CreateWindow ("Hello World!", _WIDTHWINDOW, _HEIGHTWINDOW, 0);
#endif
	if (_window == nullptr)
	{
		std::cout << "SDL_CreateWindow Error: " << SDL_GetError () << std::endl;
		return (false);
	}

#if QGAMES_SDL_VERSION == 2
	_renderer = SDL_CreateRenderer (_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
#else
	if (!SDL_SetWindowPosition (_window, 100, 100))
		SDL_Log ("Could not position the window: %s", SDL_GetError ());
	_renderer = SDL_CreateRenderer (_window, nullptr);
#endif
	if (_renderer == nullptr)
	{
		std::cout << "SDL_CreateRenderer Error: " << SDL_GetError () << std::endl;
		return (false);
	}

#if QGAMES_SDL_VERSION == 3
	if (!SDL_SetRenderVSync (_renderer, 1))
		SDL_Log ("Could not enable VSync: %s", SDL_GetError ());
#endif

	return (true);
}

static SDL_Texture* loadTexture (const char* fileName, int* width = nullptr, int* height = nullptr)
{
	SDL_Surface* surface = SDL_LoadBMP (fileName);
	if (surface == nullptr)
	{
		SDL_Log ("Could not load %s: %s", fileName, SDL_GetError ());
		return (nullptr);
	}

	if (width != nullptr)
		*width = surface -> w;
	if (height != nullptr)
		*height = surface -> h;

	SDL_Texture* texture = SDL_CreateTextureFromSurface (_renderer, surface);
#if QGAMES_SDL_VERSION == 2
	SDL_FreeSurface (surface);
#else
	SDL_DestroySurface (surface);
#endif
	if (texture == nullptr)
	{
		SDL_Log ("Could not create the texture for %s: %s", fileName, SDL_GetError ());
		return (nullptr);
	}

	SDL_SetTextureBlendMode (texture, SDL_BLENDMODE_BLEND);
#if QGAMES_SDL_VERSION == 3
	SDL_SetTextureScaleMode (texture, SDL_SCALEMODE_NEAREST);
#endif
	return (texture);
}

bool loadElements ()
{
	_texture1 = loadTexture ("image_1.bmp", &_txtWidth, &_txtHeight);
	if (_texture1 == nullptr)
		return (false);

	_texture2 = loadTexture ("image_2.bmp");
	if (_texture2 == nullptr)
		return (false);
	_add = 50;

	return (true);
}

static SDL_Texture* createCompositionTexture ()
{
	SDL_Texture* texture =
		SDL_CreateTexture (_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, _txtWidth, _txtHeight);
#if QGAMES_SDL_VERSION == 3
	if (texture != nullptr)
		SDL_SetTextureScaleMode (texture, SDL_SCALEMODE_NEAREST);
#endif
	return (texture);
}

static void renderFullTexture (SDL_Texture* texture)
{
#if QGAMES_SDL_VERSION == 2
	SDL_RenderCopy (_renderer, texture, nullptr, nullptr);
#else
	SDL_RenderTexture (_renderer, texture, nullptr, nullptr);
#endif
}

void drawExample ()
{
	if ((_add += 5) >= _WIDTHWINDOW)
		_add = _WIDTHWINDOW;

	// Creates the mask for the state A
	_texture3 = createCompositionTexture ();
	SDL_SetTextureBlendMode (_texture3, SDL_BLENDMODE_MOD); 
	// Blending mode to MOD 
	// When writting this texture over a destination. This is the source (dstRGB = srcRGB * dstRGB, dstA = dstA)
	SDL_SetRenderTarget (_renderer, _texture3);
	// At that point the rending system that will be used to draw both the box and the circle is BLEND
	boxRGBA (_renderer, 0, 0, _WIDTHWINDOW, _HEIGHTWINDOW, 255, 255, 255, 255);
	filledEllipseRGBA (_renderer, _WIDTHWINDOW >> 1, _HEIGHTWINDOW >> 1, _add, _add, 0, 0, 0, 255);

	// Creates the visual part of the scene A
	SDL_Texture* partA = createCompositionTexture ();
	// In the zones where the ellipse is going to be drawn: (255, 255) -> (0, 255) that is a dark circle totally opaque!
	SDL_SetRenderTarget (_renderer, partA);
	renderFullTexture (_texture1);
	renderFullTexture (_texture3);
	// When render texture3 (mask: A circle to hide things there)
	// Where the circle is everything it is deleted
	// (txt1 color, 255)-> (0, 255) in the circle (not visible and opaque) and (color, 255) out of it (then visible and opaque)

	// Creates the mask for the state B
	_texture4 = createCompositionTexture ();
	SDL_SetTextureBlendMode (_texture4, SDL_BLENDMODE_MOD); 
	// Blending mode to MOD 
	// When writting this texture over a destination. This is the source (dstRGB = srcRGB * dstRGB, dstA = dstA)
	SDL_SetRenderTarget (_renderer, _texture4);
	// At that point the rending system that will be used to draw both the box and the circle is BLEND
	boxRGBA (_renderer, 0, 0, _WIDTHWINDOW, _HEIGHTWINDOW, 0, 0, 0, 255);
	filledEllipseRGBA (_renderer, _WIDTHWINDOW >> 1, _HEIGHTWINDOW >> 1, _add, _add, 255, 255, 255, 255); 
	
	// Creates the visual part for the state B
	SDL_Texture* partB = createCompositionTexture ();
#if QGAMES_SDL_VERSION == 3
	// Copy the composed background directly, as in SDL2.
	SDL_SetTextureBlendMode (partB, SDL_BLENDMODE_NONE);
#endif
	// In the zones where the ellipse is going to be drawn: (0, 0) -> (255, 255) that is a white circle totally opaque!
	SDL_SetRenderTarget (_renderer, partB);
	renderFullTexture (_texture2);
	renderFullTexture (_texture4);
	// When render texture4 (mask: A circle to show things there)
	// Where the circle is not everything is deleted
	// (txt1 color, 255)-> (txt color, 255) in the circle (visible and opaque) and (0, 255) out of it (not visible and opaque)

	SDL_SetRenderTarget (_renderer, NULL);
	// Now the rendering surface is the normal buffer...

	renderFullTexture (partB);
	SDL_SetTextureBlendMode (partA, SDL_BLENDMODE_ADD);
	// Blending system ADD.
	// That is when PartA is the original one is conserved!

	renderFullTexture (partA);

	SDL_DestroyTexture (_texture3);
	SDL_DestroyTexture (_texture4);
	SDL_DestroyTexture (partA);
	SDL_DestroyTexture (partB);
}

void unLoadElements ()
{
	if (_texture1 != nullptr)
		SDL_DestroyTexture (_texture1);
	if (_texture2 != nullptr)
		SDL_DestroyTexture (_texture2);
}

void finishSDL ()
{
	if (_renderer != nullptr)
		SDL_DestroyRenderer (_renderer);
	if (_window != nullptr)
		SDL_DestroyWindow (_window);
	SDL_Quit ();
}

static void toggleFullscreen ()
{
	const bool fullscreen = (SDL_GetWindowFlags (_window) & SDL_WINDOW_FULLSCREEN) != 0;
#if QGAMES_SDL_VERSION == 2
	SDL_SetWindowFullscreen (_window, fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
#else
	if ((!fullscreen && !SDL_SetWindowFullscreenMode (_window, nullptr)) ||
		!SDL_SetWindowFullscreen (_window, !fullscreen))
		SDL_Log ("Could not change fullscreen mode: %s", SDL_GetError ());
#endif
}

void loopUntilQuit ()
{
	bool done = false;
	while (!done) 
	{
		SDL_Event e;
		while (SDL_PollEvent (&e))
		{
#if QGAMES_SDL_VERSION == 2
			if (e.type == SDL_QUIT)
				done = true;
			else if (e.type == SDL_KEYUP)
#else
			if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
				done = true;
			else if (e.type == SDL_EVENT_KEY_UP)
#endif
			{
#if QGAMES_SDL_VERSION == 2
				const SDL_Keycode sym = e.key.keysym.sym;
				const SDL_Keycode fullscreenKey = SDLK_f;
#else
				const SDL_Keycode sym = e.key.key;
				const SDL_Keycode fullscreenKey = SDLK_F;
#endif
				if (sym == SDLK_ESCAPE)
					done = true;
				else if (sym == fullscreenKey)
					toggleFullscreen ();
			} 
		}

		SDL_SetRenderDrawColor (_renderer, 0, 0, 0, 0); 
		SDL_RenderClear (_renderer);
		drawExample ();
		SDL_RenderPresent (_renderer);
	}
}

int _tmain(int argc, _TCHAR* argv[])
{
	if (!initSDL ())
	{
		finishSDL ();
		return (1);
	}

	if (!loadElements ())
	{
		unLoadElements ();
		finishSDL ();
		return (1);
	}

	loopUntilQuit ();
	unLoadElements ();
	finishSDL ();

	return (0);
}
