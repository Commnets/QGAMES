#include <SDL/sdlscreen.hpp>
#include <SDL/sdlform.hpp>
#include <SDL/sdlgfx.hpp>
#include <Common/game.hpp>
#include <Common/rectangle.hpp>
#include <Common/color.hpp>
#include <Common/resourcesreader.hpp>
#include <SDL/sdlimage.hpp>
#include <cmath>
#include <limits>
#include <memory>

// ---
SDLZoommerOnScreen::SDLZoommerOnScreen (QGAMES::bdata v, int mW, int mH, 
	SDL_Renderer* r, QGAMES::ZoommerOnScreen::Effect e)
		: QGAMES::ZoommerOnScreen (v, mW, mH, e, true),
		  _render (r)
{ 
	assert (_render); // It can't be null...
}

// ---
void SDLZoommerOnScreen::beforeDrawing ()
{
	if (useSoftware () && value () != 1.0f)
	{
		const float scale = static_cast <float> (_status._value);
#if QGAMES_SDL_VERSION == 2
		SDL_RenderSetScale (_render, scale, scale);
#else
		SDL_SetRenderScale (_render, scale, scale);
#endif
	}
}

// ---
void SDLZoommerOnScreen::afterDrawing ()
{
	if (useSoftware () && value () != 1.0f)
	{
#if QGAMES_SDL_VERSION == 2
		SDL_RenderSetScale (_render, 1.0f, 1.0f);
#else
		SDL_SetRenderScale (_render, 1.0f, 1.0f);
#endif
	}
}

// ---
SDLScreen::SDLBuffer::SDLBuffer (QGAMES::Screen* s, SDL_BlendMode bM, int w, int h)
	: QGAMES::Screen::Buffer (s, w, h),
	  _textureBuffer (NULL)
{
	_textureBuffer = 
		SDL_CreateTexture (((SDLScreen*) _screen) -> _render, 
			SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, _width, _height);
	if (_textureBuffer == nullptr)
	{
		SDL_Log ("Could not create render buffer: %s", SDL_GetError ());

		return;
	}

#if QGAMES_SDL_VERSION == 2
	const bool blendSet = SDL_SetTextureBlendMode (_textureBuffer, bM) == 0;
#else
	const bool blendSet = SDL_SetTextureBlendMode (_textureBuffer, bM);
#endif
	if (!blendSet)
		SDL_Log ("Could not set render buffer blending: %s", SDL_GetError ());
#if QGAMES_SDL_VERSION == 3
	if (!SDL_SetTextureScaleMode (_textureBuffer, SDL_SCALEMODE_NEAREST))
		SDL_Log ("Could not set render buffer filtering: %s", SDL_GetError ());
#endif
}

// ---
SDLScreen::SDLBuffer::~SDLBuffer ()
{
	if (_textureBuffer == nullptr)
		return;

	SDLScreen* screen = static_cast <SDLScreen*> (_screen);
	if (SDL_GetRenderTarget (screen -> _render) == _textureBuffer &&
		!screen -> setRenderTarget (nullptr))
		return; // The renderer will release the texture.

	SDL_DestroyTexture (_textureBuffer);
}

// ---
void SDLScreen::SDLBuffer::open ()
{
	SDLScreen* screen = static_cast <SDLScreen*> (_screen);
	if (_textureBuffer != nullptr && screen -> setRenderTarget (_textureBuffer))
		SDL_RenderClear (screen -> _render);
}

// ---
void SDLScreen::SDLBuffer::close ()
{
	if (_textureBuffer != nullptr)
		static_cast <SDLScreen*> (_screen) -> setRenderTarget (nullptr);
}

// ---
void SDLScreen::SDLBuffer::moveToScreen (int x, int y)
{
	copyToTarget (nullptr, x, y);
}

// ---
void SDLScreen::SDLBuffer::moveToBuffer (QGAMES::Screen::Buffer* b, int x, int y)
{
	SDLBuffer* buffer = dynamic_cast <SDLBuffer*> (b);
	if (buffer != nullptr && buffer -> _screen == _screen && buffer -> _textureBuffer != nullptr)
		copyToTarget (buffer -> _textureBuffer, x, y);
}

// ---
void SDLScreen::SDLBuffer::copyToTarget (SDL_Texture* target, int x, int y)
{
	if (_textureBuffer == nullptr || target == _textureBuffer)
		return;

	SDLScreen* screen = static_cast <SDLScreen*> (_screen);
	SDL_Texture* previous = SDL_GetRenderTarget (screen -> _render);
	if (target != previous && !screen -> setRenderTarget (target))
		return;

	const SDL_Rect source = { 0, 0, _width, _height };
	const SDL_Rect destination = { x, y, _width, _height };
	screen -> copyTexture (_textureBuffer, source, destination);

	if (target != previous)
		screen -> setRenderTarget (previous);
}

//---
SDLScreen::SDLScreen (const std::string& t, const QGAMES::Position& p, int w, int h, int wPX, int wPY, float sX, float sY)
	: QGAMES::Screen (t, w, h), // No camera passed as parameter...
	  _window (NULL),
	  _render (NULL),
	  _windowPositionX (wPX), _windowPositionY (wPY),
	  _scaleX (sX), _scaleY (sY),
	  _fontsLoaded ()
{
	if (!initializeWindow ())
		return;

	// Sets the camera, because none has been created before by default...
	QGAMES::Camera* cm = new QGAMES::Camera (
			std::string (__QGAMES_MAINCAMERAID__), // Main camera...
			QGAMES::Camera::ProjectionType::_ORTHOGONAL, 
			new SDLZoommerOnScreen (__BD 1 /** no zoom. */, w, h, _render, QGAMES::ZoommerOnScreen::_TOUPLEFT), 
			w, h, p);
	addCamera (cm);
	setCurrentCamera (cm); // By default the camera is the current one...
}

// ---
bool SDLScreen::initializeWindow ()
{
#if QGAMES_SDL_VERSION == 2
	SDL_Window* createdWindow = SDL_CreateWindow (_title.c_str (),
		_windowPositionX, _windowPositionY, _visualWidth, _visualHeight, SDL_WINDOW_HIDDEN);
#else
	SDL_Window* createdWindow = SDL_CreateWindow (_title.c_str (),
		_visualWidth, _visualHeight, SDL_WINDOW_HIDDEN);
#endif
	std::unique_ptr <SDL_Window, decltype (&SDL_DestroyWindow)> window (createdWindow, SDL_DestroyWindow);
	if (!window)
		return (recordError ("SDL_CreateWindow", SDL_GetError ()));

#if QGAMES_SDL_VERSION == 3
	if (!SDL_SetWindowPosition (window.get (), _windowPositionX, _windowPositionY) ||
		!SDL_SyncWindow (window.get ()))
		return (recordError ("Setting the initial window position", SDL_GetError ()));

	_initialDisplay = SDL_GetDisplayForWindow (window.get ());
	float scale = SDL_GetWindowDisplayScale (window.get ());
	if (!std::isfinite (scale) || scale <= 0.0f)
	{
		SDL_Log ("Could not determine the display scale: %s", SDL_GetError ());
		scale = 1.0f;
	}

	const double width = std::round (static_cast <double> (_visualWidth) * scale);
	const double height = std::round (static_cast <double> (_visualHeight) * scale);
	const double maxSize = (std::numeric_limits <int>::max) ();
	if (width < 1.0 || height < 1.0 || width > maxSize || height > maxSize)
		return (recordError ("Scaling the window", "Invalid window dimensions"));

	if (!SDL_SetWindowSize (window.get (), static_cast <int> (width), static_cast <int> (height)) ||
		!SDL_SyncWindow (window.get ()))
		return (recordError ("Setting the scaled window size", SDL_GetError ()));
#endif

#if QGAMES_SDL_VERSION == 2
	SDL_Renderer* createdRenderer = SDL_CreateRenderer (window.get (), -1,
		SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
#else
	SDL_Renderer* createdRenderer = SDL_CreateRenderer (window.get (), nullptr);
#endif
	std::unique_ptr <SDL_Renderer, decltype (&SDL_DestroyRenderer)> renderer (
		createdRenderer, SDL_DestroyRenderer);
	if (!renderer)
		return (recordError ("SDL_CreateRenderer", SDL_GetError ()));

#if QGAMES_SDL_VERSION == 3
	if (!SDL_SetRenderVSync (renderer.get (), 1))
		SDL_Log ("Could not enable VSync: %s", SDL_GetError ());

	if (!SDL_SetRenderLogicalPresentation (renderer.get (), _visualWidth, _visualHeight,
			SDL_LOGICAL_PRESENTATION_LETTERBOX))
		return (recordError ("SDL_SetRenderLogicalPresentation", SDL_GetError ()));
#endif

	_window = window.release ();
	_render = renderer.release ();

	return (true);
}

// ---
bool SDLScreen::recordError (const char* operation, const char* detail)
{
	_error = operation;
	if (detail != nullptr && *detail != '\0')
		_error += std::string (": ") + detail;
	SDL_Log ("%s", _error.c_str ());

	return (false);
}

//---
SDLScreen::~SDLScreen ()
{
	if (TTF_WasInit ())
		for (const auto& entry : _fontsLoaded)
			TTF_CloseFont (entry.second);
	_fontsLoaded.clear ();

	if (_render != nullptr)
		SDL_DestroyRenderer (_render);
	_render = nullptr;
	if (_window != nullptr)
		SDL_DestroyWindow (_window);
	_window = nullptr;
}

// ---
void SDLScreen::setIcon (QGAMES::Form* f)
{
	if (!isInitialized ())
		return;

	const QGAMES::Sprite2D* sprite = dynamic_cast <const QGAMES::Sprite2D*> (f);
	if (sprite == nullptr)
		return;

	const std::string path = __RL (sprite -> source ());
	SDLImageSurface surface (IMG_Load (path.c_str ()));
	if (!surface)
	{
		SDL_Log ("Could not load window icon %s: %s", path.c_str (), SDL_GetError ());

		return;
	}

#if QGAMES_SDL_VERSION == 2
	SDL_SetWindowIcon (_window, surface.get ());
#else
	if (!SDL_SetWindowIcon (_window, surface.get ()))
		SDL_Log ("Could not set window icon %s: %s", path.c_str (), SDL_GetError ());
#endif
}

// ---
void SDLScreen::windowAtPosition (int x, int y)
{
	if (!isInitialized ())
		return;

#if QGAMES_SDL_VERSION == 2
	_windowPositionX = x; _windowPositionY = y;
	SDL_SetWindowPosition (_window, x, y);
#else
	if (!SDL_SetWindowPosition (_window, x, y) || !SDL_SyncWindow (_window))
	{
		SDL_Log ("Could not position the window: %s", SDL_GetError ());

		return;
	}

	if (!SDL_GetWindowPosition (_window, &_windowPositionX, &_windowPositionY))
		SDL_Log ("Could not read the window position: %s", SDL_GetError ());
	_initialDisplay = 0;
#endif
}

// ---
void SDLScreen::windowAtCenter ()
{
	if (!isInitialized ())
		return;

#if QGAMES_SDL_VERSION == 2
	SDL_DisplayMode d;
	SDL_GetCurrentDisplayMode (0, &d);
	windowAtPosition (((int) ((float) d.w / _scaleX) - _visualWidth) >> 1, 
		(int) ((int) ((float) d.h / _scaleY) - _visualHeight) >> 1);
#else
	SDL_DisplayID display = _showOnFirstPresent ? _initialDisplay : 0;
	if (display == 0)
		display = SDL_GetDisplayForWindow (_window);

	if (display == 0)
	{
		SDL_Log ("Could not determine the window display: %s", SDL_GetError ());

		return;
	}

	const int center = SDL_WINDOWPOS_CENTERED_DISPLAY (display);
	windowAtPosition (center, center);
#endif
}

//---
void SDLScreen::SDLTransaction::openFirst ()
{
	SDL_SetRenderDrawColor (((SDLScreen*) _screen) -> _render, 0, 0, 0, 255); 
	SDL_RenderClear (((SDLScreen*) _screen) -> _render);
}

//---
void SDLScreen::SDLTransaction::closeLast ()
{
	SDLScreen* screen = static_cast <SDLScreen*> (_screen);
	if (screen -> _showOnFirstPresent)
	{
		SDL_ClearError ();
#if QGAMES_SDL_VERSION == 2
		SDL_ShowWindow (screen -> _window);
		const bool shown = (SDL_GetWindowFlags (screen -> _window) & SDL_WINDOW_HIDDEN) == 0;
#else
		const bool shown = SDL_ShowWindow (screen -> _window);
#endif
		if (!shown)
		{
			screen -> recordError ("SDL_ShowWindow", SDL_GetError ());
			QGAMES::Game::game () -> exitGame ();

			return;
		}

		screen -> _showOnFirstPresent = false;
	}

	SDL_RenderPresent (screen -> _render);
}

//---
void SDLScreen::drawForm (int x, int y, QGAMES::Form* f, int px, int py, int w, int h, int a)
{
	SDL_Rect srcRect, dstRect;
	srcRect.x = px; srcRect.y = py;
	srcRect.w = dstRect.w = w;
	srcRect.h = dstRect.h = h;
	dstRect.x = x; dstRect.y = y;
	SDL_Texture* t = (static_cast <SDLForm*> (f)) -> texture ();
	if (t == nullptr)
		return;

	SDL_SetTextureBlendMode (t, SDL_BLENDMODE_BLEND);
	SDL_SetTextureAlphaMod (t, a); // To fade out/in the image...
	copyTexture (t, srcRect, dstRect);
}

// ---
void SDLScreen::drawPoint (int x, int y, const QGAMES::Color& c)
{
	Sint16 X, Y; 
	convertCoordinatesIntToSInt16 (x, y, X, Y);

	pixelRGBA (_render, X, Y, c.red (), c.green (), c.blue (), c.alpha ());
}

//---
void SDLScreen::drawLine (int x1, int y1, int x2, int y2, const QGAMES::Color& c, int t)
{
	if (t <= 1)
	{
		SDL_SetRenderDrawColor (_render, c.red (), c.green (), c.blue (), c.alpha ());
#if QGAMES_SDL_VERSION == 2
		SDL_RenderDrawLine (_render, x1, y1, x2, y2);
#else
		SDL_RenderLine (_render, static_cast <float> (x1), static_cast <float> (y1),
			static_cast <float> (x2), static_cast <float> (y2));
#endif
	}
	else 
	{
		Sint16 X1, Y1, X2, Y2;
		convertCoordinatesIntToSInt16 (x1, y1, X1, Y1);
		convertCoordinatesIntToSInt16 (x2, y2, X2, Y2);

		thickLineRGBA (_render, X1, Y1, X2, Y2, t, c.red (), c.green (), c.blue (), c.alpha ());
	}
}

//---
void SDLScreen::drawRectangle (int x1, int y1, int x2, int y2, const QGAMES::Color& c, bool f)
{
	Sint16 X1, Y1, X2, Y2;
	convertCoordinatesIntToSInt16 (x1, y1, X1, Y1);
	convertCoordinatesIntToSInt16 (x2, y2, X2, Y2);

	(f)
		? boxRGBA (_render, X1, Y1, X2, Y2, c.red (), c.green (), c.blue (), c.alpha ())
		: rectangleRGBA (_render, X1, Y1, X2, Y2, c.red (), c.green (), c.blue (), c.alpha ());
}

// ---
void SDLScreen::drawRoundRectangle (int x1, int y1, int x2, int y2, int rdx, const QGAMES::Color& c, bool f)
{
	Sint16 X1, Y1, X2, Y2;
	convertCoordinatesIntToSInt16 (x1, y1, X1, Y1);
	convertCoordinatesIntToSInt16 (x2, y2, X2, Y2);

	(f)
		? roundedBoxRGBA (_render, X1, Y1, X2, Y2, rdx, c.red (), c.green (), c.blue (), c.alpha ())
		: roundedRectangleRGBA (_render, X1, Y1, X2, Y2, rdx, c.red (), c.green (), c.blue (), c.alpha ());
}

// ---
void SDLScreen::drawPolygon (int* x, int* y, int np, const QGAMES::Color& c, bool f)
{
	assert (x);
	assert (y);
	assert (np != 0);

	Sint16* X = new Sint16 [np];
	Sint16* Y = new Sint16 [np];
	
	// Coverting (downtyping) types could generate mistakes...
	// when the values are bigger than expected...
	// so take care...
	for (int i = 0; i < np; i++) 
		convertCoordinatesIntToSInt16 (x [i], y [i], X [i], Y [i]);

	(f) 
		? filledPolygonRGBA (_render, X, Y, np, c.red (), c.green (), c.blue (), c.alpha ())
		: polygonRGBA (_render, X, Y, np, c.red (), c.green (), c.blue (), c.alpha ());

	delete [] X;
	delete [] Y;
}

//---
void SDLScreen::drawTriangle (int x1, int y1, int x2, int y2, int x3, int y3, const QGAMES::Color& c, bool f)
{
	Sint16 X1, Y1, X2, Y2, X3, Y3;
	convertCoordinatesIntToSInt16 (x1, y1, X1, Y1);
	convertCoordinatesIntToSInt16 (x2, y2, X2, Y2);
	convertCoordinatesIntToSInt16 (x3, y3, X3, Y3);

	(f) 
		? filledTrigonRGBA (_render, X1, Y1, X2, Y2, X3, Y3, c.red (), c.green (), c.blue (), c.alpha ())
		: trigonRGBA (_render, X1, Y1, X2, Y2, X3, Y3, c.red (), c.green (), c.blue (), c.alpha ());
}

// ---
void SDLScreen::drawImage (int x, int y, const std::string& i, int a)
{
	SDLImageSurface surface (IMG_Load (i.c_str ()));
	if (!surface)
	{
		SDL_Log ("Could not load image %s: %s", i.c_str (), SDL_GetError ());

		return;
	}

	std::unique_ptr <SDL_Texture, decltype (&SDL_DestroyTexture)> texture (
		SDL_CreateTextureFromSurface (_render, surface.get ()), SDL_DestroyTexture);
	if (!texture)
	{
		SDL_Log ("Could not create texture for image %s: %s", i.c_str (), SDL_GetError ());

		return;
	}

#if QGAMES_SDL_VERSION == 3
	if (!SDL_SetTextureScaleMode (texture.get (), SDL_SCALEMODE_NEAREST))
		SDL_Log ("Could not set filtering for image %s: %s", i.c_str (), SDL_GetError ());
#endif

	SDL_Rect srcRect, dstRect;
	srcRect.x = 0; srcRect.y = 0;
	srcRect.w = dstRect.w = surface -> w;
	srcRect.h = dstRect.h = surface -> h;
	dstRect.x = x; dstRect.y = y;

	SDL_SetTextureBlendMode (texture.get (), SDL_BLENDMODE_BLEND);
	SDL_SetTextureAlphaMod (texture.get (), a); // To fade out/in the image...
	copyTexture (texture.get (), srcRect, dstRect);
}

// ---
void SDLScreen::drawCircle (int x, int y, int a1, int a2, const QGAMES::Color& c, bool f)
{
	Sint16 X, Y, A1, A2;
	convertCoordinatesIntToSInt16 (x, y, X, Y);
	convertCoordinatesIntToSInt16 (a1, a2, A1, A2);

	(f) 
		? filledEllipseRGBA (_render, X, Y, A1, A2, c.red (), c.green (), c.blue (), c.alpha ())
		: ellipseRGBA (_render, X, Y, A1, A2, c.red (), c.green (), c.blue (), c.alpha ());
}

// ---
void SDLScreen::drawText (int x, int y, const std::string& s,
	const std::string& f, int w, int h, const QGAMES::Color& c, int lt, int ot)
{
	if (s.empty () || s.front () == '\0')
		return;

	const SDL_Color cl = { (Uint8) c.red (), (Uint8) c.green (), (Uint8) c.blue (), (Uint8) c.alpha () };
	const auto key = std::make_pair (f, w);
	const auto cached = _fontsLoaded.find (key);
	TTF_Font* font = (cached != _fontsLoaded.end ()) ? cached -> second : nullptr;
	if (font == nullptr)
	{
#if QGAMES_SDL_VERSION == 2
		TTF_Font* opened = TTF_OpenFont (f.c_str (), w);
#else
		TTF_Font* opened = TTF_OpenFont (f.c_str (), static_cast <float> (w));
#endif
		std::unique_ptr <TTF_Font, decltype (&TTF_CloseFont)> ownedFont (opened, TTF_CloseFont);
		if (!ownedFont)
		{
			SDL_Log ("Could not open font %s at size %d: %s", f.c_str (), w, SDL_GetError ());

			return;
		}

		font = ownedFont.get ();
		_fontsLoaded.emplace (key, font);
		ownedFont.release ();
	}

	if (TTF_GetFontOutline (font) != ot)
	{
#if QGAMES_SDL_VERSION == 2
		TTF_SetFontOutline (font, ot);
#else
		if (!TTF_SetFontOutline (font, ot))
		{
			SDL_Log ("Could not set outline for font %s: %s", f.c_str (), SDL_GetError ());
			return;
		}
#endif
	}

	// Sets the type of letter...
	int lS = 0;
	if (lt & QGAMES::Screen::_FONTBOLD) lS |= TTF_STYLE_BOLD;
	if (lt & QGAMES::Screen::_FONTITALIC) lS |= TTF_STYLE_ITALIC;
	if (lt & QGAMES::Screen::_FONTNORMAL) lS |= TTF_STYLE_NORMAL;
	if (lt & QGAMES::Screen::_FONTSTRIKETHROUGH) lS |= TTF_STYLE_STRIKETHROUGH;
	if (lt & QGAMES::Screen::_FONTUNDERLINE) lS |= TTF_STYLE_UNDERLINE;
	TTF_SetFontStyle (font, lS);

#if QGAMES_SDL_VERSION == 2
	std::unique_ptr <SDL_Surface, decltype (&SDL_FreeSurface)> surface (
		TTF_RenderText_Blended (font, s.c_str (), cl), SDL_FreeSurface);
#else
	// Keep the Latin-1 input contract of the SDL2 text path.
	std::unique_ptr <char, decltype (&SDL_free)> utf8 (
		SDL_iconv_string ("UTF-8", "ISO-8859-1", s.c_str (), s.size () + 1), SDL_free);
	if (!utf8)
	{
		SDL_Log ("Could not convert text for font %s to UTF-8", f.c_str ());

		return;
	}

	std::unique_ptr <SDL_Surface, decltype (&SDL_DestroySurface)> surface (
		TTF_RenderText_Blended (font, utf8.get (), 0, cl), SDL_DestroySurface);
#endif
	if (!surface)
	{
		SDL_Log ("Could not render text with font %s: %s", f.c_str (), SDL_GetError ());

		return;
	}

	std::unique_ptr <SDL_Texture, decltype (&SDL_DestroyTexture)> texture (
		SDL_CreateTextureFromSurface (_render, surface.get ()), SDL_DestroyTexture);
	if (!texture)
	{
		SDL_Log ("Could not create text texture for font %s: %s", f.c_str (), SDL_GetError ());

		return;
	}

	const SDL_Rect source = { 0, 0, surface -> w, surface -> h };
	const SDL_Rect destination = { x, y, surface -> w, surface -> h };
	copyTexture (texture.get (), source, destination);
}

// ---
QGAMES::Screen::Buffer* SDLScreen::createBuffer (int tp, int w, int h)
{
	SDL_BlendMode bM = SDL_BLENDMODE_NONE;
	if (tp == Buffer::_PUREBLENDMODE)
		bM = SDL_BLENDMODE_BLEND;
	else if (tp == Buffer::_ADDBLENDMODE)
		bM = SDL_BLENDMODE_ADD;
	else if (tp == Buffer::_MODBLENDMODE)
		bM = SDL_BLENDMODE_MOD;

	return (new SDLBuffer (this, bM, w, h));
}

// ---
void SDLScreen::copyTexture (SDL_Texture* texture, const SDL_Rect& source, const SDL_Rect& destination)
{
#if QGAMES_SDL_VERSION == 2
	const bool copied = SDL_RenderCopy (_render, texture, &source, &destination) == 0;
#else
	const SDL_FRect src = { static_cast <float> (source.x), static_cast <float> (source.y),
		static_cast <float> (source.w), static_cast <float> (source.h) };
	const SDL_FRect dst = { static_cast <float> (destination.x), static_cast <float> (destination.y),
		static_cast <float> (destination.w), static_cast <float> (destination.h) };
	const bool copied = SDL_RenderTexture (_render, texture, &src, &dst);
#endif
	if (!copied)
		SDL_Log ("Could not copy texture: %s", SDL_GetError ());
}

// ---
bool SDLScreen::setRenderTarget (SDL_Texture* target)
{
#if QGAMES_SDL_VERSION == 2
	const bool changed = SDL_SetRenderTarget (_render, target) == 0;
#else
	const bool changed = SDL_SetRenderTarget (_render, target);
#endif
	if (!changed)
		SDL_Log ("Could not change render target: %s", SDL_GetError ());

	return (changed);
}

// ---
void SDLScreen::convertCoordinatesIntToSInt16 (int x, int y, Sint16& X, Sint16& Y)
{
	bool xOut = x <= (int) std::numeric_limits <Sint16> ().min () || x >= (int) std::numeric_limits <Sint16> ().max (); 
	bool yOut = y <= (int) std::numeric_limits <Sint16> ().min () || y >= (int) std::numeric_limits <Sint16> ().max ();
	if (!xOut && !yOut)
	{
		X = (Sint16) x; Y = (Sint16) y;
	}
	else
	{
		bool xGreater = std::abs (x) >= std::abs (y);
		if (xGreater)
		{
			X = (x > 0) ? std::numeric_limits <Sint16> ().max () : std::numeric_limits <Sint16> ().min ();
			Y = (Sint16) ((float) X * ((float) y / (float) x));
		}
		else
		{
			Y = (y > 0) ? std::numeric_limits <Sint16> ().max () : std::numeric_limits <Sint16> ().min ();
			X = (Sint16) ((float) Y * ((float) x / (float) y));
		}
	}
}
