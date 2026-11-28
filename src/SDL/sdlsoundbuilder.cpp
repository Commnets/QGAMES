#include <SDL/sdlsoundbuilder.hpp>
#include <SDL/sdlsound.hpp>
#include <Common/resourcesreader.hpp>
#include <memory>

namespace
{
	/** Keeps a defined sound usable when its audio could not be loaded. */
	class UnavailableSDLSound : public QGAMES::Sound
	{
		public:
		UnavailableSDLSound (int id, sound_type t, const std::string& s, int l)
			: QGAMES::Sound (id, t, s, l)
		{
			_realChannel = -1;
		}

		int play (int) override
							{ return (-1); }
		void pause () override
							{ }
		void resume () override
							{ }
		void stop () override
							{ }
		bool isPlaying () override
							{ return (false); }
	};
}

// ---
QGAMES::Sound* SDLSoundBuilder::createSound
	(const QGAMES::SoundBuilder::SoundDefinition& def)
{
	SDLSoundSystem* system = dynamic_cast <SDLSoundSystem*> (QGAMES::SoundSystem::system ());
	if (system == nullptr || !system -> isInitialized ())
	{
		SDL_Log ("Could not load sound %d (%s): SDL mixer is unavailable",
			def._id, def._fileDefinition.c_str ());
		return (new UnavailableSDLSound (def._id, def._type, def._fileDefinition, def._loop));
	}

	const std::string path = __RL (def._fileDefinition);
	SDLSound* sound = nullptr;

#if QGAMES_SDL_VERSION == 2
	if (def._type == QGAMES::Sound::SOUND_MUSIC)
	{
		std::unique_ptr <Mix_Music, decltype (&Mix_FreeMusic)> audio
			(Mix_LoadMUS (path.c_str ()), Mix_FreeMusic);
		if (audio)
		{
			sound = new SDLSound (def._id, def._type, def._fileDefinition, def._loop, audio.get ());
			audio.release ();
		}
	}
	else if (def._type == QGAMES::Sound::SOUND_SFX)
	{
		std::unique_ptr <Mix_Chunk, decltype (&Mix_FreeChunk)> audio
			(Mix_LoadWAV (path.c_str ()), Mix_FreeChunk);
		if (audio)
		{
			sound = new SDLSound (def._id, def._type, def._fileDefinition, def._loop, audio.get ());
			audio.release ();
		}
	}
#else
	const bool predecode = (def._type == QGAMES::Sound::SOUND_SFX);
	std::unique_ptr <MIX_Audio, decltype (&MIX_DestroyAudio)> audio
		(MIX_LoadAudio (system -> mixer (), path.c_str (), predecode), MIX_DestroyAudio);
	if (audio)
	{
		sound = new SDLSound (def._id, def._type, def._fileDefinition, def._loop, audio.get ());
		audio.release ();
	}
#endif

	if (sound != nullptr)
		return (sound);

	SDL_Log ("Could not load sound %d (%s): %s", def._id, path.c_str (), SDL_GetError ());
	return (new UnavailableSDLSound (def._id, def._type, def._fileDefinition, def._loop));
}

// ---
void SDLSoundBuilder::createSoundSystem ()
{
	new SDLSoundSystem ();
}

