#include <CommonOGRE/ogreinputhandler.hpp>
#include <CommonOGRE/ogrescreen.hpp>
#include <Common/game.hpp>

// ---
OGREInputHandler::Handler::Handler (OGREInputHandler* iH, Ogre::Root* r, Ogre::RenderWindow* w)
		: _inputHandler (iH),
		  _window (w), 
		  _lastFrameEvent (NULL),
		  _root (r)
{
	assert (_window);
	assert (_root);

	_root -> addFrameListener (this);
}

// ---
OGREInputHandler::Handler::~Handler()
{
	_root -> removeFrameListener (this);

	delete (_lastFrameEvent);
	_lastFrameEvent = NULL;
}


// ---
bool OGREInputHandler::Handler::frameRenderingQueued (const Ogre::FrameEvent& evt)
{
	if (_window -> isClosed ())
		return (false); // No more events when the window is closed...

	// Keep a trace of the last frame event...
	delete (_lastFrameEvent);
	_lastFrameEvent = new Ogre::FrameEvent (evt);

	return (true);
}

// ---
bool OGREInputHandler::Handler::frameEnded (const Ogre::FrameEvent& evt)
{
	SDL_Event evnt;

	_inputHandler -> beforeTreatingEvents ();
	while (SDL_PollEvent (&evnt)) 
		_inputHandler -> treatEvent (evnt);
	_inputHandler -> treatKeyboardStatus ();
	_inputHandler -> treatJoystickStatus ();
	_inputHandler -> treatMouseStatus ();
	_inputHandler -> afterTreatingEvents ();

	return (true); // To continue...
}

// ---
OGREInputHandler::OGREInputHandler (Ogre::Root* r, QGAMES::Game* g, QGAMES::InputHandler::Behaviour* bhv)
		: SDLInputHandler (g, bhv),
		  _root (r),
		  _handler (NULL)
{
	assert (r);

	// The input handler is always created over the main screen
	// So this method has always to be invoked after the screens are created
	// This is the normal behaviour in the the default game behaviour

	OGREScreen* scr = dynamic_cast <OGREScreen*> (game () -> mainScreen ());
	assert (scr); // Just in case...
	Ogre::RenderWindow* window = scr -> window ();
	_handler = new OGREInputHandler::Handler (this, r, window);
}

// ---
OGREInputHandler::~OGREInputHandler ()
{
	delete (_handler);
	_handler = NULL;
}

// ---
void OGREInputHandler::treatEvent (SDL_Event& evnt)
{
#if QGAMES_SDL_VERSION == 2
	const bool resized = evnt.type == SDL_WINDOWEVENT && evnt.window.event == SDL_WINDOWEVENT_SIZE_CHANGED;
	const bool closeRequested = evnt.type == SDL_WINDOWEVENT && evnt.window.event == SDL_WINDOWEVENT_CLOSE;
#else
	const bool resized = evnt.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED;
	const bool closeRequested = evnt.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED;
#endif

	if (resized || closeRequested)
	{
		OGREScreen* screen = dynamic_cast <OGREScreen*> (game () -> mainScreen ());
		if (screen != nullptr && screen -> isInitialized () && screen -> SDLWindow () != nullptr &&
			evnt.window.windowID == SDL_GetWindowID (screen -> SDLWindow ()))
		{
			if (closeRequested)
				game () -> exitGame ();
			else
				screen -> window () -> windowMovedOrResized ();
		}
		return;
	}

	treatSDLEvent (evnt);
}

// ---
void OGREInputHandler::mapMouseCoordinates (SDL_Window* window, float& x, float& y) const
{
	if (window == nullptr)
		return;

	const OGREScreen* screen = dynamic_cast <const OGREScreen*> (_game -> mainScreen ());
	if (screen == nullptr || window != screen -> SDLWindow ())
		return;

	int width = 0, height = 0;
#if QGAMES_SDL_VERSION == 2
	SDL_GetWindowSize (window, &width, &height);
#else
	if (!SDL_GetWindowSize (window, &width, &height))
		return;
#endif
	if (width <= 0 || height <= 0)
		return;

	x *= static_cast <float> (screen -> visualWidth ()) / width;
	y *= static_cast <float> (screen -> visualHeight ()) / height;
}
