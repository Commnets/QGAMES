#include <SDL/sdlgame.hpp>
#include <SDL/sdldefinitions.hpp>
#include <SDL/sdlscreen.hpp>
#include <SDL/sdlinputhandler.hpp>
#include <SDL/sdlformbuilder.hpp>
#include <SDL/sdlsoundbuilder.hpp>
#include <FMOD/fmodsoundbuilder.hpp>
#include <Common/game.hpp>
#include <cstdlib>
#include <iostream>
#include <assert.h>

// ---
SDLGame::~SDLGame ()
{
	shutdownSDL ();
}

// ---
bool SDLGame::initialize ()
{
	if (_initializationState != InitializationState::NotInitialized)
		return (true);

#if QGAMES_SDL_VERSION == 2
	const Uint32 flags = _usingFMOD
		? (SDL_INIT_TIMER | SDL_INIT_VIDEO | SDL_INIT_EVENTS |
		   SDL_INIT_JOYSTICK | SDL_INIT_HAPTIC | SDL_INIT_GAMECONTROLLER)
		: SDL_INIT_EVERYTHING;
	const bool sdlInitialized = (SDL_Init (flags) == 0);
#else
	SDL_InitFlags flags = SDL_INIT_VIDEO | SDL_INIT_EVENTS |
		SDL_INIT_JOYSTICK | SDL_INIT_HAPTIC | SDL_INIT_GAMEPAD;
	if (!_usingFMOD)
		flags |= SDL_INIT_AUDIO;

	const bool sdlInitialized = SDL_Init (flags);
#endif

	if (!sdlInitialized)
	{
#ifndef NDEBUG
		std::cout << "SDL_Init: " << SDL_GetError () << std::endl;
#endif
		SDL_Quit ();

		return (false);
	}

#if QGAMES_SDL_VERSION == 2
	const bool ttfInitialized = (TTF_Init () == 0);
#else
	const bool ttfInitialized = TTF_Init ();
#endif

	if (!ttfInitialized)
	{
#ifndef NDEBUG
		std::cout << "TTF_Init: " << SDL_GetError () << std::endl;
#endif
		SDL_Quit ();

		return (false);
	}

	_initializationState = InitializationState::LibrariesInitialized;

	return (true);
}

// ---
void SDLGame::initializeScreens ()
{
	if (_initializationState == InitializationState::LibrariesInitialized)
		_initializationState = InitializationState::ScreensInitialized;
}

// ---
QGAMES::FormBuilder* SDLGame::createFormBuilder ()
{
	assert (game ()); // It has to be a game linked...

	return (new SDL2DSpriteBuilder (game () -> parameter (__GAME_PROPERTYFORMSFILE__), 
		(SDLScreen*) game () -> mainScreen ()));
}

// ---
QGAMES::SoundBuilder* SDLGame::createSoundBuilder ()
{
	assert (game ()); // It has to be a game linked...

	const std::string soundFile = game () -> parameter (__GAME_PROPERTYSOUNDSFILE__);
	if (_usingFMOD)
		return (new FMODSoundBuilder (soundFile));

	return (new SDLSoundBuilder (soundFile));
}

// ---
QGAMES::InputHandler* SDLGame::createInputHandler (QGAMES::InputHandler::Behaviour* bhv)
{
	assert (bhv);

	return (new SDLInputHandler (game (), bhv));
}

// ---
QGAMES::Screen* SDLGame::createScreen (const std::string& t, const QGAMES::Position& pos, 
		int w, int h, int pX, int pY)
{
#if QGAMES_SDL_VERSION == 2
	// SDL versions older than 2.0.20 need the configured scale.
	SDL_version v;
	SDL_GetVersion (&v);
	const bool scl = SDL_VERSIONNUM (v.major, v.minor, v.patch) < SDL_VERSIONNUM (2, 0, 20);
	const float sX = scl ? (float) std::atof (game () -> parameter (__GAME_XSCALE__).c_str ()) : 1.0f;
	const float sY = scl ? (float) std::atof (game () -> parameter (__GAME_YSCALE__).c_str ()) : 1.0f;
#else
	const float sX = 1.0f;
	const float sY = 1.0f;
#endif

	return (new SDLScreen (t, pos, w, h, pX, pY, sX, sY));
}

// ---
void SDLGame::handleEvents ()
{
	SDL_Event evnt;

	SDLInputHandler* SDLiH = dynamic_cast <SDLInputHandler*> (_game -> inputHandler ());
	assert (SDLiH); // If it is not an SDL Input Handler...makes not sense to continue...

	SDLiH -> beforeTreatingEvents ();
	while (SDL_PollEvent (&evnt)) treatEvent (evnt);
	SDLiH -> treatKeyboardStatus ();
	SDLiH -> treatJoystickStatus ();
	SDLiH -> treatMouseStatus ();
	SDLiH -> afterTreatingEvents ();
}

// ---
void SDLGame::finalize ()
{
	// After screen initialization, Game releases its resources before deleting this implementation.
	if (_initializationState == InitializationState::LibrariesInitialized)
		shutdownSDL ();
}

// ---
void SDLGame::shutdownSDL ()
{
	if (_initializationState == InitializationState::NotInitialized)
		return;

	TTF_Quit ();
	SDL_Quit ();
	_initializationState = InitializationState::NotInitialized;
}

// ---
void SDLGame::treatEvent (const QGAMES::Event& evnt)
{
	// Nothing to do...
	// This method does not apply in the case of SDL library...
}

// ---
void SDLGame::treatEvent (SDL_Event& evnt)
{
	SDLInputHandler* input = static_cast <SDLInputHandler*> (game () -> inputHandler ());
	input -> treatSDLEvent (evnt);
}
