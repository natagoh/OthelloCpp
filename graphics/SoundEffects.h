#pragma once

#include <array>
#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

// Sound effects for placing and flipping pieces. The sounds are synthesized
// at startup, so there are no audio files to ship.
class SoundEffects {
public:
	SoundEffects();

	// wooden "clack" of a piece being placed
	void playPlace();

	// light "tick" of a piece flipping; pitch > 1 is higher
	void playFlip(float pitch = 1.f);

	void setMuted(bool muted);
	bool isMuted() const;

private:
	// buffers are declared before the voices so they outlive them
	sf::SoundBuffer _placeBuffer;
	sf::SoundBuffer _flipBuffer;

	// a few voices so overlapping sounds don't cut each other off
	std::array<sf::Sound, 12> _voices;
	size_t _nextVoice = 0;
	bool _muted = false;

	void play(const sf::SoundBuffer& buffer, float volume, float pitch);
};
