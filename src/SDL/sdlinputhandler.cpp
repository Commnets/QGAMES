#include <SDL/sdlinputhandler.hpp>
#include <SDL/sdldefinitions.hpp>
#include <Common/game.hpp>
#include <iostream>
#include <map>
#if QGAMES_SDL_VERSION == 2 && defined (_WIN32)
#include <Windows.h> // To get the position of the mouse in the screen...
#endif

// Initialization of the internal conversion variables..
std::map <int, QGAMES::KeyCode> SDLInputHandler::_keyCodes = initKeyCodes ();
std::map <int, QGAMES::MouseButtonCode> SDLInputHandler::_mouseButtonCodes = initMouseButtonCodes ();

//---
void SDLInputHandler::initialize ()
{
	QGAMES::InputHandler::initialize ();
	initializeJoysticks ();
}

//---
void SDLInputHandler::finalize ()
{
	QGAMES::InputHandler::finalize();
	finalizeJoysticks ();
}

//---
QGAMES::Events SDLInputHandler::readEvents ()
{
	return (QGAMES::Events ());
}

// ---
void SDLInputHandler::clearPendingEvents ()
{
#if QGAMES_SDL_VERSION == 2
	SDL_FlushEvents (SDL_FIRSTEVENT, SDL_LASTEVENT);
#else
	SDL_FlushEvents (SDL_EVENT_FIRST, SDL_EVENT_LAST);
#endif
}

// ---
void SDLInputHandler::treatSDLEvent (const SDL_Event& evnt)
{
	switch (evnt.type)
	{
#if QGAMES_SDL_VERSION == 2
		case SDL_QUIT:
#else
		case SDL_EVENT_QUIT:
#endif
			game () -> exitGame ();
			break;

#if QGAMES_SDL_VERSION == 2
		case SDL_JOYAXISMOTION:
#else
		case SDL_EVENT_JOYSTICK_AXIS_MOTION:
#endif
		{
			const int joystick = joystickIndex (evnt.jaxis.which);
			if (joystick == -1)
				break;

			QGAMES::JoystickMovementEventData* dt =
				new QGAMES::JoystickMovementEventData;
			dt -> _numberJoystick = joystick;
			dt -> _numberAxis = evnt.jaxis.axis;
			dt -> _deadLine = evnt.jaxis.value;
			onJoystickAxisMoveEvent (dt);
			delete (dt);

			break;
		}

#if QGAMES_SDL_VERSION == 2
		case SDL_JOYBUTTONDOWN:
		case SDL_JOYBUTTONUP:
#else
		case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
		case SDL_EVENT_JOYSTICK_BUTTON_UP:
#endif
		{
			const int joystick = joystickIndex (evnt.jbutton.which);
			if (joystick == -1)
				break;

			QGAMES::JoystickButtonEventData* dt =
				new QGAMES::JoystickButtonEventData;
			dt -> _numberJoystick = joystick;
			dt -> _numberButton = evnt.jbutton.button;
#if QGAMES_SDL_VERSION == 2
			dt -> _on = (evnt.type == SDL_JOYBUTTONDOWN);
#else
			dt -> _on = (evnt.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN);
#endif
			onJoystickButtonEvent (dt);
			delete (dt);

			break;
		}

#if QGAMES_SDL_VERSION == 2
		case SDL_KEYDOWN:
		case SDL_KEYUP:
#else
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
#endif
		{
			QGAMES::KeyBoardEventData* dt = new QGAMES::KeyBoardEventData;
#if QGAMES_SDL_VERSION == 2
			const bool keyDown = (evnt.type == SDL_KEYDOWN);
			dt -> _key = evnt.key.keysym.scancode;
			dt -> _unicode = evnt.key.keysym.sym;
			dt -> _on = keyDown && evnt.key.state == SDL_PRESSED;
#else
			const bool keyDown = (evnt.type == SDL_EVENT_KEY_DOWN);
			dt -> _key = evnt.key.scancode;
			dt -> _unicode = evnt.key.key;
			dt -> _on = keyDown && evnt.key.down;
#endif
			dt -> _repeat = keyDown && evnt.key.repeat;
			dt -> _internalCode = translateKeyCode (dt -> _key);
			onKeyboardEvent (dt);
			delete (dt);

			break;
		}

#if QGAMES_SDL_VERSION == 2
		case SDL_MOUSEMOTION:
#else
		case SDL_EVENT_MOUSE_MOTION:
#endif
		{
			QGAMES::MouseMovementEventData* dt = new QGAMES::MouseMovementEventData;
			translateMouseMovementEvent (evnt.motion, *dt);
			onMouseMovementEvent (dt);
			delete (dt);

			break;
		}

#if QGAMES_SDL_VERSION == 2
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
#else
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
#endif
		{
			QGAMES::MouseButtonEventData* dt = new QGAMES::MouseButtonEventData;
			dt -> _button = evnt.button.button;
#if QGAMES_SDL_VERSION == 2
			dt -> _on = (evnt.type == SDL_MOUSEBUTTONDOWN);
#else
			dt -> _on = (evnt.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
#endif
			dt -> _internalCode = translateMouseButtonCode (dt -> _button);
			onMouseButtonEvent (dt);
			delete (dt);

			break;
		}

		default:
			break;
	}
}

// ---
void SDLInputHandler::translateMouseMovementEvent (const SDL_MouseMotionEvent& event,
	QGAMES::MouseMovementEventData& data) const
{
	float x = static_cast <float> (event.x);
	float y = static_cast <float> (event.y);
	SDL_Window* window = event.windowID != 0 ? SDL_GetWindowFromID (event.windowID) : nullptr;
	mapMouseCoordinates (window, x, y);
	data._x = static_cast <int> (x);
	data._y = static_cast <int> (y);
}

// ---
void SDLInputHandler::mapMouseCoordinates (SDL_Window* window, float& x, float& y) const
{
#if QGAMES_SDL_VERSION == 3
	windowToRenderCoordinates (window, x, y);
#endif
}

#if QGAMES_SDL_VERSION == 3
// ---
void SDLInputHandler::windowToRenderCoordinates (SDL_Window* window, float& x, float& y) const
{
	if (window == nullptr)
		return;

	SDL_Renderer* renderer = SDL_GetRenderer (window);
	if (renderer == nullptr || SDL_GetRenderTarget (renderer) != nullptr)
		return;

	float renderX, renderY;
	if (SDL_RenderCoordinatesFromWindow (renderer, x, y, &renderX, &renderY))
	{
		x = renderX;
		y = renderY;
	}
}
#endif

// ---
QGAMES::MouseMovementEventData SDLInputHandler::whereIsMouse ()
{
	QGAMES::MouseMovementEventData result;
#if QGAMES_SDL_VERSION == 2
	int windowX = 0, windowY = 0;
	SDL_GetMouseState (&windowX, &windowY);
	float x = static_cast <float> (windowX), y = static_cast <float> (windowY);
#else
	float x = 0.0f, y = 0.0f;
	SDL_GetMouseState (&x, &y);
#endif
	mapMouseCoordinates (SDL_GetMouseFocus (), x, y);
	result._x = static_cast <int> (x);
	result._y = static_cast <int> (y);
	return (result);
}

// ---
QGAMES::MouseStateData SDLInputHandler::mouseState ()
{
	QGAMES::MouseStateData result;

#if QGAMES_SDL_VERSION == 2
	const Uint32 buttons = SDL_GetMouseState (&result._X._rel, &result._Y._rel);
#if defined (_WIN32)
	POINT mP = {};
	GetCursorPos (&mP);
	result._X._abs = mP.x;
	result._Y._abs = mP.y;
#else
	result._X._abs = result._X._rel;
	result._Y._abs = result._Y._rel;
#endif
	float x = static_cast <float> (result._X._rel), y = static_cast <float> (result._Y._rel);
#else
	float x = 0.0f, y = 0.0f;
	const Uint32 buttons = SDL_GetMouseState (&x, &y);

	float desktopX = 0.0f, desktopY = 0.0f;
	SDL_GetGlobalMouseState (&desktopX, &desktopY);
	result._X._abs = static_cast <int> (desktopX);
	result._Y._abs = static_cast <int> (desktopY);
#endif
	mapMouseCoordinates (SDL_GetMouseFocus (), x, y);
	result._X._rel = static_cast <int> (x);
	result._Y._rel = static_cast <int> (y);

	// No data for Z axis for a typical mouse...
	result._Z._abs = result._Z._rel = 0;

	const Uint32 masks [] =
	{
		SDL_BUTTON_LMASK, SDL_BUTTON_MMASK, SDL_BUTTON_RMASK,
		SDL_BUTTON_X1MASK, SDL_BUTTON_X2MASK
	};
	result._numberButtons = sizeof (masks) / sizeof (masks [0]);
	result._buttons.resize (result._numberButtons);
	for (int i = 0; i < result._numberButtons; i++)
		result._buttons [i] = (buttons & masks [i]) != 0;

	return (result);
}

// ---
QGAMES::JoystickStateData SDLInputHandler::joystickState (unsigned int nJ)
{
	QGAMES::JoystickStateData result;
	if (nJ >= (unsigned int) _joysticks.size ())
		return (result); // No state...the joystick doesn't exist at all!

	SDL_Joystick* joystick = _joysticks [nJ];
#if QGAMES_SDL_VERSION == 2
	if (!SDL_JoystickGetAttached (joystick))
		return (result);

	const int axes = SDL_JoystickNumAxes (joystick);
	const int buttons = SDL_JoystickNumButtons (joystick);
#else
	if (!SDL_JoystickConnected (joystick))
		return (result);

	const int axes = SDL_GetNumJoystickAxes (joystick);
	const int buttons = SDL_GetNumJoystickButtons (joystick);
#endif
	if (axes < 0 || buttons < 0)
		return (result);

	result._Axis.resize (axes);
	result._numberButtons = buttons;
	result._buttons.resize (buttons);
#if QGAMES_SDL_VERSION == 2
	for (int i = 0; i < axes; i++)
		result._Axis [i]._abs = result._Axis [i]._rel = SDL_JoystickGetAxis (joystick, i);
	for (int i = 0; i < buttons; i++)
		result._buttons [i] = SDL_JoystickGetButton (joystick, i) != 0;
#else
	for (int i = 0; i < axes; i++)
		result._Axis [i]._abs = result._Axis [i]._rel = SDL_GetJoystickAxis (joystick, i);
	for (int i = 0; i < buttons; i++)
		result._buttons [i] = SDL_GetJoystickButton (joystick, i);
#endif

	return (result);
}

// ---
int SDLInputHandler::joystickIndex (SDL_JoystickID id) const
{
#if QGAMES_SDL_VERSION == 2
	if (id < 0)
#else
	if (id == 0)
#endif
		return (-1);

	for (int i = 0; i < (int) _joysticks.size (); i++)
	{
#if QGAMES_SDL_VERSION == 2
		if (SDL_JoystickInstanceID (_joysticks [i]) == id)
#else
		if (SDL_GetJoystickID (_joysticks [i]) == id)
#endif
			return (i);
	}

	return (-1);
}

// ---
QGAMES::KeyCode SDLInputHandler::translateKeyCode (int kC)
{
	// If the key hasn't been defined, unassigned is returned!
	std::map <int, QGAMES::KeyCode>::const_iterator i = _keyCodes.find (kC);
	return ((i != _keyCodes.end ()) ? (*i).second : QGAMES::KeyCode::QGAMES_KEYUNASSIGNED);
}

// ---
QGAMES::MouseButtonCode SDLInputHandler::translateMouseButtonCode (int bC)
{
	// If the button hasn't been defined, unassigned is returned!
	std::map <int, QGAMES::MouseButtonCode>::const_iterator i = _mouseButtonCodes.find (bC);
	return ((i != _mouseButtonCodes.end ()) ? (*i).second : QGAMES::MouseButtonCode::QGAMES_BUTTONUNASSIGNED);
}

// ---
void SDLInputHandler::treatKeyboardStatus ()
{
	const auto* k = SDL_GetKeyboardState (nullptr);

	// 0x92 positions maximum...initially all are false
	// There are not 0x93 positions in the list, because there are not 0x93 SDL equivalents either!
	// This is the reason to initialize all of them to false...
	std::vector <bool> keyStatus (0x93, false); 
	keyStatus [QGAMES::KeyCode::QGAMES_ESCAPE]			=	(k [SDL_SCANCODE_ESCAPE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_1]				=	(k [SDL_SCANCODE_1] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_2]				=	(k [SDL_SCANCODE_2] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_3]				=	(k [SDL_SCANCODE_3] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_4]				=	(k [SDL_SCANCODE_4] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_5]				=	(k [SDL_SCANCODE_5] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_6]				=	(k [SDL_SCANCODE_6] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_7]				=	(k [SDL_SCANCODE_7] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_8]				=	(k [SDL_SCANCODE_8] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_9]				=	(k [SDL_SCANCODE_9] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_0]				=	(k [SDL_SCANCODE_0] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_MINUS]			=	(k [SDL_SCANCODE_MINUS] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_EQUALS]			=	(k [SDL_SCANCODE_EQUALS] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_BACK]			=	(k [SDL_SCANCODE_BACKSPACE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_TAB]				=	(k [SDL_SCANCODE_TAB] != 0);	
	keyStatus [QGAMES::KeyCode::QGAMES_Q]				=	(k [SDL_SCANCODE_Q] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_W]				=	(k [SDL_SCANCODE_W] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_E]				=	(k [SDL_SCANCODE_E] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_R]				=	(k [SDL_SCANCODE_R] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_T]				=	(k [SDL_SCANCODE_T] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_Y]				=	(k [SDL_SCANCODE_Y] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_U]				=	(k [SDL_SCANCODE_U] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_I]				=	(k [SDL_SCANCODE_I] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_O]				=	(k [SDL_SCANCODE_O] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_P]				=	(k [SDL_SCANCODE_P] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_LBRACKET]		=	(k [SDL_SCANCODE_LEFTBRACKET] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_RBRACKET]		=	(k [SDL_SCANCODE_RIGHTBRACKET] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_RETURN]			=	(k [SDL_SCANCODE_RETURN] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_LCONTROL]		=	(k [SDL_SCANCODE_LCTRL] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_A]				=	(k [SDL_SCANCODE_A] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_S]				=	(k [SDL_SCANCODE_S] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_D]				=	(k [SDL_SCANCODE_D] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F]				=	(k [SDL_SCANCODE_F] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_G]				=	(k [SDL_SCANCODE_G] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_H]				=	(k [SDL_SCANCODE_H] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_J]				=	(k [SDL_SCANCODE_J] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_K]				=	(k [SDL_SCANCODE_K] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_L]				=	(k [SDL_SCANCODE_L] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_SEMICOLON]		=	(k [SDL_SCANCODE_SEMICOLON] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_APOSTROPHE]		=	(k [SDL_SCANCODE_APOSTROPHE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_GRAVE]			=	(k [SDL_SCANCODE_GRAVE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_LSHIFT]			=	(k [SDL_SCANCODE_LSHIFT] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_BACKSLASH]		=	(k [SDL_SCANCODE_BACKSLASH] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_Z]				=	(k [SDL_SCANCODE_Z] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_X]				=	(k [SDL_SCANCODE_X] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_C]				=	(k [SDL_SCANCODE_C] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_V]				=	(k [SDL_SCANCODE_V] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_B]				=	(k [SDL_SCANCODE_B] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_N]				=	(k [SDL_SCANCODE_N] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_M]				=	(k [SDL_SCANCODE_M] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_COMMA]			=	(k [SDL_SCANCODE_COMMA] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_PERIOD]			=	(k [SDL_SCANCODE_PERIOD] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_SLASH]			=	(k [SDL_SCANCODE_SLASH] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_RSHIFT]			=	(k [SDL_SCANCODE_RSHIFT] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_MULTIPLY]		=	(k [SDL_SCANCODE_KP_MULTIPLY] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_LMENU]			=	(k [SDL_SCANCODE_MENU] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_SPACE]			=	(k [SDL_SCANCODE_SPACE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F1]				=	(k [SDL_SCANCODE_F1] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F2]				=	(k [SDL_SCANCODE_F2] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F3]				=	(k [SDL_SCANCODE_F3] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F4]				=	(k [SDL_SCANCODE_F4] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F5]				=	(k [SDL_SCANCODE_F5] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F6]				=	(k [SDL_SCANCODE_F6] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F7]				=	(k [SDL_SCANCODE_F7] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F8]				=	(k [SDL_SCANCODE_F8] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F9]				=	(k [SDL_SCANCODE_F9] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F10]				=	(k [SDL_SCANCODE_F10] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMLOCK]			=	(k [SDL_SCANCODE_NUMLOCKCLEAR] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_SCROLL]			=	(k [SDL_SCANCODE_SCROLLLOCK] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD7]			=	(k [SDL_SCANCODE_KP_7] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD8] 		=	(k [SDL_SCANCODE_KP_8] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD9] 		=	(k [SDL_SCANCODE_KP_9] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_SUBTRACT]		=	(k [SDL_SCANCODE_MINUS] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD4] 		=	(k [SDL_SCANCODE_KP_4] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD5] 		=	(k [SDL_SCANCODE_KP_5] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD6] 		=	(k [SDL_SCANCODE_KP_6] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_ADD]     		=	(k [SDL_SCANCODE_KP_PLUS] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD1] 		=	(k [SDL_SCANCODE_KP_1] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD2] 		=	(k [SDL_SCANCODE_KP_2] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD3] 		=	(k [SDL_SCANCODE_KP_3] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPAD0] 		=	(k [SDL_SCANCODE_KP_0] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_DECIMAL] 		=	(k [SDL_SCANCODE_KP_DECIMAL] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F11]     		=	(k [SDL_SCANCODE_F11] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F12]     		=	(k [SDL_SCANCODE_F12] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F13]     		=	(k [SDL_SCANCODE_F13] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F14]     		=	(k [SDL_SCANCODE_F14] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_F15] 			=	(k [SDL_SCANCODE_F15] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_CAPITAL]			=	(k [SDL_SCANCODE_CAPSLOCK] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPADEQUALS]	=	(k [SDL_SCANCODE_KP_EQUALS] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_AT]          	=	(k [SDL_SCANCODE_KP_AT] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_COLON]       	=	(k [SDL_SCANCODE_KP_COLON] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_STOP]        	=	(k [SDL_SCANCODE_STOP] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPADENTER] 	=	(k [SDL_SCANCODE_KP_ENTER] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_RCONTROL] 		=	(k [SDL_SCANCODE_RCTRL] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_MUTE]        	=	(k [SDL_SCANCODE_MUTE] != 0);
#if QGAMES_SDL_VERSION == 2
	keyStatus [QGAMES::KeyCode::QGAMES_CALCULATOR]  	=	(k [SDL_SCANCODE_CALCULATOR] != 0);
#endif
	keyStatus [QGAMES::KeyCode::QGAMES_PLAYPAUSE]   	=	(k [SDL_SCANCODE_PAUSE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_MEDIASTOP]   	=	(k [SDL_SCANCODE_STOP] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_VOLUMEDOWN]  	=	(k [SDL_SCANCODE_VOLUMEDOWN] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_VOLUMEUP]   		=	(k [SDL_SCANCODE_VOLUMEUP] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_WEBHOME]     	=	(k [SDL_SCANCODE_HOME] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_NUMPADCOMMA] 	=	(k [SDL_SCANCODE_KP_COMMA] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_DIVIDE]      	=	(k [SDL_SCANCODE_KP_DIVIDE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_SYSRQ]       	=	(k [SDL_SCANCODE_SYSREQ] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_RMENU]       	=	(k [SDL_SCANCODE_MENU] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_PAUSE]       	=	(k [SDL_SCANCODE_PAUSE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_HOME]        	=	(k [SDL_SCANCODE_HOME] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_UP]          	=	(k [SDL_SCANCODE_UP] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_PGUP]        	=	(k [SDL_SCANCODE_PAGEUP] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_LEFT]        	=	(k [SDL_SCANCODE_LEFT] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_RIGHT]       	=	(k [SDL_SCANCODE_RIGHT] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_END]				=	(k [SDL_SCANCODE_END] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_DOWN]			=	(k [SDL_SCANCODE_DOWN] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_PGDOWN]      	=	(k [SDL_SCANCODE_PAGEDOWN] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_INSERT]      	=	(k [SDL_SCANCODE_INSERT] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_DELETE]      	=	(k [SDL_SCANCODE_DELETE] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_LWIN]        	=	(k [SDL_SCANCODE_LGUI] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_RWIN]        	=	(k [SDL_SCANCODE_RGUI] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_APPS]        	=	(k [SDL_SCANCODE_APPLICATION] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_POWER]			=	(k [SDL_SCANCODE_POWER] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_SLEEP]       	=	(k [SDL_SCANCODE_SLEEP] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_WEBSEARCH]  		=	(k [SDL_SCANCODE_AC_SEARCH] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_WEBFAVORITES]	=	(k [SDL_SCANCODE_AC_BOOKMARKS] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_WEBREFRESH]  	=	(k [SDL_SCANCODE_AC_REFRESH] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_WEBSTOP]     	=	(k [SDL_SCANCODE_AC_STOP] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_WEBFORWARD]  	=	(k [SDL_SCANCODE_AC_FORWARD] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_WEBBACK]     	=	(k [SDL_SCANCODE_AC_BACK] != 0);
#if QGAMES_SDL_VERSION == 2
	keyStatus [QGAMES::KeyCode::QGAMES_MYCOMPUTER]  	=	(k [SDL_SCANCODE_COMPUTER] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_MAIL] 			=	(k [SDL_SCANCODE_MAIL] != 0);
	keyStatus [QGAMES::KeyCode::QGAMES_MEDIASELECT] 	=	(k [SDL_SCANCODE_MEDIASELECT] != 0);
#else
	keyStatus [QGAMES::KeyCode::QGAMES_MEDIASELECT] 	=	(k [SDL_SCANCODE_MEDIA_SELECT] != 0);
#endif
	
	onKeyboardStatus (keyStatus);
}

// ---
void SDLInputHandler::treatJoystickStatus ()
{
	std::vector <QGAMES::JoystickStateData> st;
	for (int i = 0; i < (int) _joysticks.size (); i++)
		st.push_back (joystickState (i));
	onJoystickStatus (st); // Treat the full status...
}

//---
void SDLInputHandler::initializeJoysticks ()
{
	if (_joystickSubsystemInitialized)
		return;

#if QGAMES_SDL_VERSION == 2
	_joystickSubsystemInitialized = (SDL_InitSubSystem (SDL_INIT_JOYSTICK) == 0);
#else
	_joystickSubsystemInitialized = SDL_InitSubSystem (SDL_INIT_JOYSTICK);
#endif
	if (!_joystickSubsystemInitialized)
	{
#ifndef NDEBUG
		std::cout << SDL_GetError () << std::endl;
#endif

		return;
	}

#if QGAMES_SDL_VERSION == 2
	const int count = SDL_NumJoysticks ();
	for (int i = 0; i < count; i++)
	{
		SDL_Joystick* joystick = SDL_JoystickOpen (i);
		if (joystick != nullptr)
			_joysticks.push_back (joystick);
	}

	SDL_JoystickEventState (SDL_ENABLE);
#else
	int count = 0;
	SDL_JoystickID* ids = SDL_GetJoysticks (&count);
	if (ids != nullptr)
	{
		for (int i = 0; i < count; i++)
		{
			SDL_Joystick* joystick = SDL_OpenJoystick (ids [i]);
			if (joystick != nullptr)
				_joysticks.push_back (joystick);
		}

		SDL_free (ids);
	}

	SDL_SetJoystickEventsEnabled (true);
#endif
}

//---
void SDLInputHandler::finalizeJoysticks ()
{
	for (SDL_Joystick* joystick : _joysticks)
#if QGAMES_SDL_VERSION == 2
		SDL_JoystickClose (joystick);
#else
		SDL_CloseJoystick (joystick);
#endif
	_joysticks.clear ();

	if (_joystickSubsystemInitialized)
	{
		SDL_QuitSubSystem (SDL_INIT_JOYSTICK);
		_joystickSubsystemInitialized = false;
	}
}

// ---
std::map <int, QGAMES::KeyCode> SDLInputHandler::initKeyCodes ()
{
	std::map <int, QGAMES::KeyCode> result;
	// Inpuyt key code...					// Translated key code...
	result [SDL_SCANCODE_ESCAPE]			=	QGAMES::KeyCode::QGAMES_ESCAPE;
	result [SDL_SCANCODE_1]					=	QGAMES::KeyCode::QGAMES_1;
	result [SDL_SCANCODE_2]					=	QGAMES::KeyCode::QGAMES_2;
	result [SDL_SCANCODE_3]					=	QGAMES::KeyCode::QGAMES_3;
	result [SDL_SCANCODE_4]					=	QGAMES::KeyCode::QGAMES_4;
	result [SDL_SCANCODE_5]					=	QGAMES::KeyCode::QGAMES_5;
	result [SDL_SCANCODE_6]					=	QGAMES::KeyCode::QGAMES_6;
	result [SDL_SCANCODE_7]					=	QGAMES::KeyCode::QGAMES_7;
	result [SDL_SCANCODE_8]					=	QGAMES::KeyCode::QGAMES_8;
	result [SDL_SCANCODE_9]					=	QGAMES::KeyCode::QGAMES_9;
	result [SDL_SCANCODE_0]					=	QGAMES::KeyCode::QGAMES_0;
	result [SDL_SCANCODE_MINUS] 			=	QGAMES::KeyCode::QGAMES_MINUS;
	result [SDL_SCANCODE_EQUALS] 			=	QGAMES::KeyCode::QGAMES_EQUALS;
	result [SDL_SCANCODE_BACKSPACE] 		=	QGAMES::KeyCode::QGAMES_BACK;
	result [SDL_SCANCODE_TAB] 				=	QGAMES::KeyCode::QGAMES_TAB;
	result [SDL_SCANCODE_Q] 				=	QGAMES::KeyCode::QGAMES_Q;
	result [SDL_SCANCODE_W] 				=	QGAMES::KeyCode::QGAMES_W;
	result [SDL_SCANCODE_E] 				=	QGAMES::KeyCode::QGAMES_E;
	result [SDL_SCANCODE_R] 				=	QGAMES::KeyCode::QGAMES_R;
	result [SDL_SCANCODE_T] 				=	QGAMES::KeyCode::QGAMES_T;
	result [SDL_SCANCODE_Y] 				=	QGAMES::KeyCode::QGAMES_Y;
	result [SDL_SCANCODE_U] 				=	QGAMES::KeyCode::QGAMES_U;
	result [SDL_SCANCODE_I] 				=	QGAMES::KeyCode::QGAMES_I;
	result [SDL_SCANCODE_O] 				=	QGAMES::KeyCode::QGAMES_O;
	result [SDL_SCANCODE_P] 				=	QGAMES::KeyCode::QGAMES_P;
	result [SDL_SCANCODE_LEFTBRACKET] 		=	QGAMES::KeyCode::QGAMES_LBRACKET;
	result [SDL_SCANCODE_RIGHTBRACKET] 		=	QGAMES::KeyCode::QGAMES_RBRACKET;
	result [SDL_SCANCODE_RETURN] 			=	QGAMES::KeyCode::QGAMES_RETURN;
	result [SDL_SCANCODE_LCTRL] 			=	QGAMES::KeyCode::QGAMES_LCONTROL;
	result [SDL_SCANCODE_A] 				=	QGAMES::KeyCode::QGAMES_A;
	result [SDL_SCANCODE_S] 				=	QGAMES::KeyCode::QGAMES_S;
	result [SDL_SCANCODE_D] 				=	QGAMES::KeyCode::QGAMES_D;
	result [SDL_SCANCODE_F] 				=	QGAMES::KeyCode::QGAMES_F;
	result [SDL_SCANCODE_G] 				=	QGAMES::KeyCode::QGAMES_G;
	result [SDL_SCANCODE_H] 				=	QGAMES::KeyCode::QGAMES_H;
	result [SDL_SCANCODE_J] 				=	QGAMES::KeyCode::QGAMES_J;
	result [SDL_SCANCODE_K] 				=	QGAMES::KeyCode::QGAMES_K;
	result [SDL_SCANCODE_L] 				=	QGAMES::KeyCode::QGAMES_L;
	result [SDL_SCANCODE_SEMICOLON] 		=	QGAMES::KeyCode::QGAMES_SEMICOLON;
	result [SDL_SCANCODE_APOSTROPHE]		=	QGAMES::KeyCode::QGAMES_APOSTROPHE;
	result [SDL_SCANCODE_GRAVE] 			=	QGAMES::KeyCode::QGAMES_GRAVE;
	result [SDL_SCANCODE_LSHIFT] 			=	QGAMES::KeyCode::QGAMES_LSHIFT;
	result [SDL_SCANCODE_BACKSLASH] 		=	QGAMES::KeyCode::QGAMES_BACKSLASH;
	result [SDL_SCANCODE_Z] 				=	QGAMES::KeyCode::QGAMES_Z;
	result [SDL_SCANCODE_X] 				=	QGAMES::KeyCode::QGAMES_X;
	result [SDL_SCANCODE_C] 				=	QGAMES::KeyCode::QGAMES_C;
	result [SDL_SCANCODE_V] 				=	QGAMES::KeyCode::QGAMES_V;
	result [SDL_SCANCODE_B] 				=	QGAMES::KeyCode::QGAMES_B;
	result [SDL_SCANCODE_N] 				=	QGAMES::KeyCode::QGAMES_N;
	result [SDL_SCANCODE_M] 				=	QGAMES::KeyCode::QGAMES_M;
	result [SDL_SCANCODE_COMMA] 			=	QGAMES::KeyCode::QGAMES_COMMA;
	result [SDL_SCANCODE_PERIOD] 			=	QGAMES::KeyCode::QGAMES_PERIOD;
	result [SDL_SCANCODE_SLASH] 			=	QGAMES::KeyCode::QGAMES_SLASH;
	result [SDL_SCANCODE_RSHIFT]			=	QGAMES::KeyCode::QGAMES_RSHIFT;
	result [SDL_SCANCODE_KP_MULTIPLY] 		=	QGAMES::KeyCode::QGAMES_MULTIPLY;
	result [SDL_SCANCODE_MENU] 				=	QGAMES::KeyCode::QGAMES_LMENU;
	result [SDL_SCANCODE_SPACE] 			=	QGAMES::KeyCode::QGAMES_SPACE;
	result [SDL_SCANCODE_F1] 				=	QGAMES::KeyCode::QGAMES_F1;
	result [SDL_SCANCODE_F2] 				=	QGAMES::KeyCode::QGAMES_F2;
	result [SDL_SCANCODE_F3] 				=	QGAMES::KeyCode::QGAMES_F3;
	result [SDL_SCANCODE_F4] 				=	QGAMES::KeyCode::QGAMES_F4;
	result [SDL_SCANCODE_F5] 				=	QGAMES::KeyCode::QGAMES_F5;
	result [SDL_SCANCODE_F6] 				=	QGAMES::KeyCode::QGAMES_F6;
	result [SDL_SCANCODE_F7] 				=	QGAMES::KeyCode::QGAMES_F7;
	result [SDL_SCANCODE_F8] 				=	QGAMES::KeyCode::QGAMES_F8;
	result [SDL_SCANCODE_F9] 				=	QGAMES::KeyCode::QGAMES_F9;
	result [SDL_SCANCODE_F10] 				=	QGAMES::KeyCode::QGAMES_F10;    
	result [SDL_SCANCODE_NUMLOCKCLEAR] 		=	QGAMES::KeyCode::QGAMES_NUMLOCK; 
	result [SDL_SCANCODE_SCROLLLOCK] 		=	QGAMES::KeyCode::QGAMES_SCROLL; 
	result [SDL_SCANCODE_KP_7] 				=	QGAMES::KeyCode::QGAMES_NUMPAD7; 
	result [SDL_SCANCODE_KP_8] 				=	QGAMES::KeyCode::QGAMES_NUMPAD8; 
	result [SDL_SCANCODE_KP_9] 				=	QGAMES::KeyCode::QGAMES_NUMPAD9; 
	result [SDL_SCANCODE_MINUS] 			=	QGAMES::KeyCode::QGAMES_SUBTRACT;
	result [SDL_SCANCODE_KP_4] 				=	QGAMES::KeyCode::QGAMES_NUMPAD4; 
	result [SDL_SCANCODE_KP_5] 				=	QGAMES::KeyCode::QGAMES_NUMPAD5; 
	result [SDL_SCANCODE_KP_6] 				=	QGAMES::KeyCode::QGAMES_NUMPAD6; 
	result [SDL_SCANCODE_KP_PLUS] 			=	QGAMES::KeyCode::QGAMES_ADD;     
	result [SDL_SCANCODE_KP_1] 				=	QGAMES::KeyCode::QGAMES_NUMPAD1; 
	result [SDL_SCANCODE_KP_2] 				=	QGAMES::KeyCode::QGAMES_NUMPAD2; 
	result [SDL_SCANCODE_KP_3] 				=	QGAMES::KeyCode::QGAMES_NUMPAD3; 
	result [SDL_SCANCODE_KP_0] 				=	QGAMES::KeyCode::QGAMES_NUMPAD0; 
	result [SDL_SCANCODE_KP_DECIMAL] 		=	QGAMES::KeyCode::QGAMES_DECIMAL; 
	result [SDL_SCANCODE_F11] 				=	QGAMES::KeyCode::QGAMES_F11;     
	result [SDL_SCANCODE_F12] 				=	QGAMES::KeyCode::QGAMES_F12;     
	result [SDL_SCANCODE_F13] 				=	QGAMES::KeyCode::QGAMES_F13;     
	result [SDL_SCANCODE_F14] 				=	QGAMES::KeyCode::QGAMES_F14;     
	result [SDL_SCANCODE_F15] 				=	QGAMES::KeyCode::QGAMES_F15; 
	result [SDL_SCANCODE_CAPSLOCK]			=	QGAMES::KeyCode::QGAMES_CAPITAL;
	result [SDL_SCANCODE_KP_EQUALS] 		=	QGAMES::KeyCode::QGAMES_NUMPADEQUALS;
	result [SDL_SCANCODE_KP_AT] 			=	QGAMES::KeyCode::QGAMES_AT;          
	result [SDL_SCANCODE_KP_COLON]			=	QGAMES::KeyCode::QGAMES_COLON;       
	result [SDL_SCANCODE_STOP] 				=	QGAMES::KeyCode::QGAMES_STOP;        
	result [SDL_SCANCODE_KP_ENTER] 			=	QGAMES::KeyCode::QGAMES_NUMPADENTER; 
	result [SDL_SCANCODE_RCTRL] 			=	QGAMES::KeyCode::QGAMES_RCONTROL;    
	result [SDL_SCANCODE_MUTE] 				=	QGAMES::KeyCode::QGAMES_MUTE;        
#if QGAMES_SDL_VERSION == 2
	result [SDL_SCANCODE_CALCULATOR] 		=	QGAMES::KeyCode::QGAMES_CALCULATOR;
#endif
	result [SDL_SCANCODE_PAUSE] 			=	QGAMES::KeyCode::QGAMES_PLAYPAUSE;   
	result [SDL_SCANCODE_STOP] 				=	QGAMES::KeyCode::QGAMES_MEDIASTOP;   
	result [SDL_SCANCODE_VOLUMEDOWN] 		=	QGAMES::KeyCode::QGAMES_VOLUMEDOWN;  
	result [SDL_SCANCODE_VOLUMEUP] 			=	QGAMES::KeyCode::QGAMES_VOLUMEUP;    
	result [SDL_SCANCODE_HOME] 				=	QGAMES::KeyCode::QGAMES_WEBHOME;     
	result [SDL_SCANCODE_KP_COMMA] 			=	QGAMES::KeyCode::QGAMES_NUMPADCOMMA; 
	result [SDL_SCANCODE_KP_DIVIDE] 		=	QGAMES::KeyCode::QGAMES_DIVIDE;      
	result [SDL_SCANCODE_SYSREQ] 			=	QGAMES::KeyCode::QGAMES_SYSRQ;       
	result [SDL_SCANCODE_MENU] 				=	QGAMES::KeyCode::QGAMES_RMENU;       
	result [SDL_SCANCODE_PAUSE] 			=	QGAMES::KeyCode::QGAMES_PAUSE;       
	result [SDL_SCANCODE_HOME] 				=	QGAMES::KeyCode::QGAMES_HOME;        
	result [SDL_SCANCODE_UP] 				=	QGAMES::KeyCode::QGAMES_UP;          
	result [SDL_SCANCODE_PAGEUP] 			=	QGAMES::KeyCode::QGAMES_PGUP;        
	result [SDL_SCANCODE_LEFT] 				=	QGAMES::KeyCode::QGAMES_LEFT;        
	result [SDL_SCANCODE_RIGHT] 			=	QGAMES::KeyCode::QGAMES_RIGHT;       
	result [SDL_SCANCODE_END] 				=	QGAMES::KeyCode::QGAMES_END;         
	result [SDL_SCANCODE_DOWN] 				=	QGAMES::KeyCode::QGAMES_DOWN;        
	result [SDL_SCANCODE_PAGEDOWN] 			=	QGAMES::KeyCode::QGAMES_PGDOWN;      
	result [SDL_SCANCODE_INSERT] 			=	QGAMES::KeyCode::QGAMES_INSERT;      
	result [SDL_SCANCODE_DELETE] 			=	QGAMES::KeyCode::QGAMES_DELETE;      
	result [SDL_SCANCODE_LGUI] 				=	QGAMES::KeyCode::QGAMES_LWIN;        
	result [SDL_SCANCODE_RGUI] 				=	QGAMES::KeyCode::QGAMES_RWIN;        
	result [SDL_SCANCODE_APPLICATION] 		=	QGAMES::KeyCode::QGAMES_APPS;        
	result [SDL_SCANCODE_POWER] 			=	QGAMES::KeyCode::QGAMES_POWER;       
	result [SDL_SCANCODE_SLEEP] 			=	QGAMES::KeyCode::QGAMES_SLEEP;       
	result [SDL_SCANCODE_AC_SEARCH] 		=	QGAMES::KeyCode::QGAMES_WEBSEARCH;   
	result [SDL_SCANCODE_AC_BOOKMARKS] 		=	QGAMES::KeyCode::QGAMES_WEBFAVORITES;
	result [SDL_SCANCODE_AC_REFRESH] 		=	QGAMES::KeyCode::QGAMES_WEBREFRESH;  
	result [SDL_SCANCODE_AC_STOP] 			=	QGAMES::KeyCode::QGAMES_WEBSTOP;     
	result [SDL_SCANCODE_AC_FORWARD] 		=	QGAMES::KeyCode::QGAMES_WEBFORWARD;  
	result [SDL_SCANCODE_AC_BACK] 			=	QGAMES::KeyCode::QGAMES_WEBBACK;     
#if QGAMES_SDL_VERSION == 2
	result [SDL_SCANCODE_COMPUTER] 			=	QGAMES::KeyCode::QGAMES_MYCOMPUTER;
	result [SDL_SCANCODE_MAIL]				=	QGAMES::KeyCode::QGAMES_MAIL;
	result [SDL_SCANCODE_MEDIASELECT]		=	QGAMES::KeyCode::QGAMES_MEDIASELECT;
#else
	result [SDL_SCANCODE_MEDIA_SELECT]		=	QGAMES::KeyCode::QGAMES_MEDIASELECT;
#endif
	return (result);
}

// ---
std::map <int, QGAMES::MouseButtonCode> SDLInputHandler::initMouseButtonCodes ()
{
	std::map <int, QGAMES::MouseButtonCode> result;
	// Input button code...			// Translated button code...
	result [SDL_BUTTON_LEFT]				=	QGAMES::MouseButtonCode::QGAMES_BUTTONLEFT;
	result [SDL_BUTTON_RIGHT]				=	QGAMES::MouseButtonCode::QGAMES_BUTTONRIGHT;
	result [SDL_BUTTON_MIDDLE]				=	QGAMES::MouseButtonCode::QGAMES_BUTTONMIDDLE;
	return (result);
}
