#include <SDL/sdlformbuilder.hpp>
#include <SDL/sdlform.hpp>
#include <SDL/sdlimage.hpp>
#include <Common/resourcesreader.hpp>
#include <Common/game.hpp>

// ---
SDL2DSpriteBuilder::SDL2DSpriteBuilder (const std::string& fDef, SDLScreen* s)
	: QGAMES::Sprite2DBuilder (fDef),
	  _render (NULL)
{
	assert (s); // Valid?

	_window = s -> window (); 
	_render = s -> render ();
	assert (_window && _render); // Can't be null, just in case.
}

// ---
SDL2DSpriteBuilder::SDL2DSpriteBuilder (const std::string& fDef, SDL_Window* w, SDL_Renderer* r)
	: QGAMES::Sprite2DBuilder (fDef),
	  _window (w),
	  _render (r)
{
	assert (_window && _render); // Valid?
}

// ---
QGAMES::Form* SDL2DSpriteBuilder::createForm (QGAMES::FormBuilder::FormDefinition* def)
{
	const std::string path = __RL (def -> _fileDefinition);
	SDLImageSurface surface (IMG_Load (path.c_str ()));
	std::unique_ptr <SDL_Texture, decltype (&SDL_DestroyTexture)> texture (
		surface ? SDL_CreateTextureFromSurface (_render, surface.get ()) : nullptr,
		SDL_DestroyTexture);

	if (!surface)
		SDL_Log ("Could not load sprite %s: %s", path.c_str (), SDL_GetError ());
	else if (!texture)
		SDL_Log ("Could not create texture for sprite %s: %s", path.c_str (), SDL_GetError ());
#if QGAMES_SDL_VERSION == 3
	else if (!SDL_SetTextureScaleMode (texture.get (), SDL_SCALEMODE_NEAREST))
		SDL_Log ("Could not set filtering for sprite %s: %s", path.c_str (), SDL_GetError ());
#endif

	QGAMES::Sprite2DBuilder::SpriteDefinition* defS =
		dynamic_cast <QGAMES::Sprite2DBuilder::SpriteDefinition*> (def);
	assert (defS); // Just in case...

	std::unique_ptr <QGAMES::Sprite2DFormData> data (createSprite2DFormDataFromSpriteDefinition (defS));

	SDLForm* form = new SDLForm (def -> _id, def -> _name, def -> _numberFrames, def -> _fileDefinition,
		defS -> _width, defS -> _height, data.get (), texture.get ());
	data.release ();
	texture.release ();
	return (form);
}
