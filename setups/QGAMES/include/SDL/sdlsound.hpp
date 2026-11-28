/** \ingroup SDL */
/** \ingroup Structure */
/*@{*/

/**	
 *	@file	
 *	File: sdlsoundbuilder.hpp \n
 *	Framework: Commty Game Library (CGL) \n
 *	Author: Ignacio Cea Fornies (Community Networks) \n
 *	Creation Date: 01/12/2014 \n
 *	Description: Defines a sdl implememtation to build up sounds. \n
 *	Versions: 1.0 Initial
 */

#ifndef __QGAMES_SDLSOUND__
#define __QGAMES_SDLSOUND__

#include <Common/sound.hpp>
#include <SDL/sdlmixer.hpp>
#include <array>

class SDLSoundSystem;

/** To play a sound using SDL libraries. */
class SDLSound : public QGAMES::Sound
{
	public:
#if QGAMES_SDL_VERSION == 2
	SDLSound (int id, sound_type t, const std::string& s, int l, Mix_Music* m)
		: QGAMES::Sound (id, t, s, l),
		  _music (m),
		  _sound (NULL)
							{ _realChannel = -1; }
	SDLSound (int id, sound_type t, const std::string& s, int l, Mix_Chunk* m)
		: QGAMES::Sound (id, t, s, l),
		  _music (NULL),
		  _sound (m)
							{ _realChannel = -1; }
#else
	SDLSound (int id, sound_type t, const std::string& s, int l, MIX_Audio* a)
		: QGAMES::Sound (id, t, s, l),
		  _audio (a)
							{ _realChannel = -1; }
#endif
	virtual ~SDLSound ();

	/** @see parent. */
	virtual int play (int ch);
	virtual void pause ();
	virtual void resume ();
	virtual void stop ();
	virtual bool isPlaying ();

	protected:
#if QGAMES_SDL_VERSION == 2
	Mix_Music* _music;
	Mix_Chunk* _sound;
#else
	MIX_Audio* _audio;
#endif

	private:
	friend class SDLSoundSystem;

	/** Returns the active SDL sound system, if its mixer is available. */
	SDLSoundSystem* playbackSystem () const;
};

/** Represents the sound system using SDL libraries. */
class SDLSoundSystem : public QGAMES::SoundSystem
{
	public:
	SDLSoundSystem ();
	~SDLSoundSystem () override;

	/** Whether the mixer opened its playback device successfully. */
	bool isInitialized () const
							{ return (_audioOpen); }

#if QGAMES_SDL_VERSION == 3
	/** Mixer used to load and play audio through this sound system. */
	MIX_Mixer* mixer () const
							{ return (_mixer); }
#endif

	/** @see parent. */
	virtual void pause ();
	virtual void pauseChannel (int ch);
	virtual void resume ();
	virtual void resumeChannel (int ch);
	virtual int channelsPlaying ();
	virtual bool isChannelPlaying (int c);

	private:
	friend class SDLSound;

	enum
	{
		_EFFECTCHANNELCOUNT = 8,
		_MUSICCHANNEL = _EFFECTCHANNELCOUNT
	};

	struct PlaybackChannel
	{
		const SDLSound* _sound = nullptr;

#if QGAMES_SDL_VERSION == 3
		MIX_Track* _track = nullptr;
#endif
	};

	int playSound (const SDLSound& sound, int ch);
	int playingChannel (const SDLSound& sound) const;
	void releaseSound (const SDLSound& sound);

	bool isOccupied (int ch) const;
	bool startChannel (int ch, const SDLSound& sound);
	void setChannelPaused (int ch, bool paused);
	bool stopChannel (int ch);

	bool _audioOpen;
	std::array <PlaybackChannel, _EFFECTCHANNELCOUNT + 1> _channels;

#if QGAMES_SDL_VERSION == 3
	MIX_Mixer* _mixer;
#endif
};

#endif
  
// End of the file
/*@}*/
