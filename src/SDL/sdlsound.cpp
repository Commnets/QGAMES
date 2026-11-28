#include <SDL/sdlsound.hpp>

//---
SDLSound::~SDLSound ()
{
	SDLSoundSystem* system = playbackSystem ();
	if (system != nullptr)
		system -> releaseSound (*this);

#if QGAMES_SDL_VERSION == 2
	if (_sound != nullptr)
		Mix_FreeChunk (_sound);

	if (_music != nullptr)
		Mix_FreeMusic (_music);
#else
	MIX_DestroyAudio (_audio);
#endif
}

// ---
SDLSoundSystem* SDLSound::playbackSystem () const
{
	if (!QGAMES::SoundSystem::existSystem ())
		return (nullptr);

	SDLSoundSystem* system =
		dynamic_cast <SDLSoundSystem*> (QGAMES::SoundSystem::system ());
	return (system != nullptr && system -> isInitialized () ? system : nullptr);
}

// ---
int SDLSound::play (int ch)
{
	SDLSoundSystem* system = playbackSystem ();
	_realChannel = (system != nullptr) ? system -> playSound (*this, ch) : -1;
	return (_realChannel);
}

// ---
void SDLSound::pause ()
{
	SDLSoundSystem* system = playbackSystem ();
	const int ch = (system != nullptr) ? system -> playingChannel (*this) : -1;
	if (ch >= 0)
		system -> setChannelPaused (ch, true);
}

// ---
void SDLSound::resume ()
{
	SDLSoundSystem* system = playbackSystem ();
	const int ch = (system != nullptr) ? system -> playingChannel (*this) : -1;
	if (ch >= 0)
		system -> setChannelPaused (ch, false);
}

// ---
void SDLSound::stop ()
{
	SDLSoundSystem* system = playbackSystem ();
	const int ch = (system != nullptr) ? system -> playingChannel (*this) : -1;
	if (ch >= 0)
		system -> stopChannel (ch);
}

// ---
bool SDLSound::isPlaying ()
{
	SDLSoundSystem* system = playbackSystem ();
	return (system != nullptr && system -> playingChannel (*this) >= 0);
}

// ---
SDLSoundSystem::SDLSoundSystem ()
	: QGAMES::SoundSystem (),
	  _audioOpen (false),
	  _channels ()
#if QGAMES_SDL_VERSION == 3
	, _mixer (nullptr)
#endif
{
#if QGAMES_SDL_VERSION == 2
	if (Mix_OpenAudio (MIX_DEFAULT_FREQUENCY, AUDIO_S16, 2, 4096) != 0)
	{
		SDL_Log ("Mix_OpenAudio: %s", Mix_GetError ());

		return;
	}

	if (Mix_AllocateChannels (_EFFECTCHANNELCOUNT) != _EFFECTCHANNELCOUNT)
	{
		SDL_Log ("Could not allocate %d SDL mixer channels", _EFFECTCHANNELCOUNT);
		Mix_CloseAudio ();

		return;
	}
#else
	if (!MIX_Init ())
	{
		SDL_Log ("MIX_Init: %s", SDL_GetError ());

		return;
	}

	_mixer = MIX_CreateMixerDevice (SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
	if (_mixer == nullptr)
	{
		SDL_Log ("MIX_CreateMixerDevice: %s", SDL_GetError ());
		MIX_Quit ();

		return;
	}

	for (PlaybackChannel& channel : _channels)
	{
		channel._track = MIX_CreateTrack (_mixer);
		if (channel._track == nullptr)
		{
			SDL_Log ("MIX_CreateTrack: %s", SDL_GetError ());
			MIX_DestroyMixer (_mixer);
			_mixer = nullptr;
			_channels.fill (PlaybackChannel ());
			MIX_Quit ();

			return;
		}
	}
#endif

	_audioOpen = true;
}

// ---
SDLSoundSystem::~SDLSoundSystem ()
{
	if (!_audioOpen)
		return;

#if QGAMES_SDL_VERSION == 2
	Mix_CloseAudio ();
#else
	MIX_DestroyMixer (_mixer);
	MIX_Quit ();
#endif
}

// ---
void SDLSoundSystem::pause ()
{
	for (int ch = 0; ch < _EFFECTCHANNELCOUNT; ch++)
		pauseChannel (ch);
}

// ---
void SDLSoundSystem::pauseChannel (int ch)
{
	if (ch == -1)
		pause ();
	else if (isChannelPlaying (ch))
		setChannelPaused (ch, true);
}

// ---
void SDLSoundSystem::resume ()
{
	for (int ch = 0; ch < _EFFECTCHANNELCOUNT; ch++)
		resumeChannel (ch);
}

// ---
void SDLSoundSystem::resumeChannel (int ch)
{
	if (ch == -1)
		resume ();
	else if (isChannelPlaying (ch))
		setChannelPaused (ch, false);
}

// ---
int SDLSoundSystem::channelsPlaying ()
{
	int result = 0;
	for (int ch = 0; ch < _EFFECTCHANNELCOUNT; ch++)
		if (isChannelPlaying (ch))
			result++;

	return (result);
}

// ---
bool SDLSoundSystem::isChannelPlaying (int ch)
{
	return (ch >= 0 && ch < _EFFECTCHANNELCOUNT && isOccupied (ch));
}

// ---
int SDLSoundSystem::playSound (const SDLSound& sound, int ch)
{
	if (!_audioOpen)
		return (-1);

	if (sound.type () == QGAMES::Sound::SOUND_MUSIC)
		ch = _MUSICCHANNEL;
	else if (sound.type () == QGAMES::Sound::SOUND_SFX)
	{
		if (ch == -1)
		{
			ch = 0;
			while (ch < _EFFECTCHANNELCOUNT && isOccupied (ch))
				ch++;
		}

		if (ch < 0 || ch >= _EFFECTCHANNELCOUNT)
			return (-1);
	}
	else
		return (-1);

	if (isOccupied (ch) && !stopChannel (ch))
		return (-1);

	_channels [ch]._sound = nullptr;
	if (!startChannel (ch, sound))
		return (-1);

	_channels [ch]._sound = &sound;
	return (ch == _MUSICCHANNEL ? 0 : ch);
}

// ---
int SDLSoundSystem::playingChannel (const SDLSound& sound) const
{
	const int lastChannel = sound.channel ();
	if (lastChannel < 0)
		return (-1);

	const int ch = (sound.type () == QGAMES::Sound::SOUND_MUSIC)
		? _MUSICCHANNEL : lastChannel;

	return (isOccupied (ch) && _channels [ch]._sound == &sound ? ch : -1);
}

// ---
void SDLSoundSystem::releaseSound (const SDLSound& sound)
{
	for (int ch = 0; ch <= _MUSICCHANNEL; ch++)
	{
		if (_channels [ch]._sound == &sound)
		{
			stopChannel (ch);
			_channels [ch]._sound = nullptr;
		}
	}
}

// ---
bool SDLSoundSystem::isOccupied (int ch) const
{
	if (!_audioOpen || ch < 0 || ch > _MUSICCHANNEL)
		return (false);

#if QGAMES_SDL_VERSION == 2
	return ((ch == _MUSICCHANNEL ? Mix_PlayingMusic () : Mix_Playing (ch)) != 0);
#else
	MIX_Track* track = _channels [ch]._track;
	return (MIX_TrackPlaying (track) || MIX_TrackPaused (track));
#endif
}

// ---
bool SDLSoundSystem::startChannel (int ch, const SDLSound& sound)
{
#if QGAMES_SDL_VERSION == 2
	const bool started = (ch == _MUSICCHANNEL)
		? Mix_PlayMusic (sound._music, sound.loop ()) == 0
		: Mix_PlayChannel (ch, sound._sound, sound.loop ()) == ch;

	if (!started)
		SDL_Log ("Could not play sound %d: %s", sound.id (), Mix_GetError ());

	return (started);
#else
	MIX_Track* track = _channels [ch]._track;
	const int loops = sound.loop ();
	// The SDL2_mixer SDK used by QGAMES counts positive music loops as total plays.
	const int repeats = (ch == _MUSICCHANNEL && loops > 0) ? loops - 1 : loops;

	const SDL_PropertiesID options = SDL_CreateProperties ();
	if (options == 0)
	{
		SDL_Log ("SDL_CreateProperties: %s", SDL_GetError ());
		return (false);
	}

	const bool assigned =
		SDL_SetNumberProperty (options, MIX_PROP_PLAY_LOOPS_NUMBER, repeats) &&
		MIX_SetTrackAudio (track, sound._audio);
	const bool started = assigned && MIX_PlayTrack (track, options);

	if (!started)
	{
		SDL_Log ("Could not play sound %d: %s", sound.id (), SDL_GetError ());
		if (assigned)
			MIX_SetTrackAudio (track, nullptr);
	}

	SDL_DestroyProperties (options);

	return (started);
#endif
}

// ---
void SDLSoundSystem::setChannelPaused (int ch, bool paused)
{
#if QGAMES_SDL_VERSION == 2
	if (ch == _MUSICCHANNEL)
	{
		if (paused) Mix_PauseMusic ();
		else Mix_ResumeMusic ();
	}
	else
	{
		if (paused) Mix_Pause (ch);
		else Mix_Resume (ch);
	}
#else
	MIX_Track* track = _channels [ch]._track;
	const bool changed = paused ? MIX_PauseTrack (track) : MIX_ResumeTrack (track);
	if (!changed)
		SDL_Log ("Could not change SDL mixer pause state: %s", SDL_GetError ());
#endif
}

// ---
bool SDLSoundSystem::stopChannel (int ch)
{
#if QGAMES_SDL_VERSION == 2
	const bool stopped = (ch == _MUSICCHANNEL ? Mix_HaltMusic () : Mix_HaltChannel (ch)) == 0;
#else
	MIX_Track* track = _channels [ch]._track;
	const bool stopped = MIX_StopTrack (track, 0);
	if (stopped && !MIX_SetTrackAudio (track, nullptr))
		SDL_Log ("Could not detach SDL mixer audio: %s", SDL_GetError ());
#endif

	if (stopped)
		_channels [ch]._sound = nullptr;
	else
		SDL_Log ("Could not stop SDL mixer playback: %s", SDL_GetError ());

	return (stopped);
}
