#include "SoundEffects.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace {
	constexpr unsigned kSampleRate = 44100;
	constexpr float kTwoPi = 6.28318531f;

	// scales samples to a peak of `peak` (0..1) and converts to 16-bit,
	// with a 5 ms fade-out so the sound ends exactly at silence (no click)
	std::vector<sf::Int16> toPcm(std::vector<float> samples, float peak) {
		const size_t fade = std::min(samples.size(), static_cast<size_t>(0.005f * kSampleRate));
		for (size_t i = 0; i < fade; i++) {
			samples[samples.size() - 1 - i] *= static_cast<float>(i) / fade;
		}

		float maxAbs = 0.f;
		for (float s : samples) maxAbs = std::max(maxAbs, std::abs(s));
		const float scale = maxAbs > 0.f ? peak * 32767.f / maxAbs : 0.f;

		std::vector<sf::Int16> pcm(samples.size());
		for (size_t i = 0; i < samples.size(); i++) {
			pcm[i] = static_cast<sf::Int16>(std::lround(samples[i] * scale));
		}
		return pcm;
	}

	// heavy object set down on a wooden table: a deep thud with a soft attack,
	// a muffled impact (heavily low-passed noise, no bright click) and a
	// quieter resonance from the table top
	std::vector<float> synthesizePlace() {
		const float seconds = 0.3f;
		const size_t count = static_cast<size_t>(seconds * kSampleRate);
		std::vector<float> samples(count);

		std::mt19937 rng(7); // fixed seed: same sound every run
		std::uniform_real_distribution<float> noise(-1.f, 1.f);
		float lowpass1 = 0.f, lowpass2 = 0.f;
		float thudPhase = 0.f;

		for (size_t n = 0; n < count; n++) {
			const float t = static_cast<float>(n) / kSampleRate;

			// ~2 ms fade-in takes the hard edge off the impact
			const float attack = 1.f - std::exp(-t / 0.002f);

			// thud: 95 Hz sagging to 55 Hz, rings for ~70 ms
			const float thudFreq = 55.f + 40.f * std::exp(-t / 0.02f);
			thudPhase += kTwoPi * thudFreq / kSampleRate;
			const float thud = std::sin(thudPhase) * std::exp(-t / 0.07f);

			// table body: low wooden resonances, quieter and shorter than the thud
			const float body =
				0.30f * std::sin(kTwoPi * 205.f * t) * std::exp(-t / 0.04f)
				+ 0.12f * std::sin(kTwoPi * 330.f * t) * std::exp(-t / 0.025f);

			// impact: noise through two low-pass stages (only the dull "tock" survives)
			lowpass1 = 0.93f * lowpass1 + 0.07f * noise(rng);
			lowpass2 = 0.93f * lowpass2 + 0.07f * lowpass1;
			const float impact = 9.f * lowpass2 * std::exp(-t / 0.015f);

			samples[n] = attack * (0.9f * thud + body + impact);
		}
		return samples;
	}

	// short bright tick: two quickly decaying tones plus a tiny click
	std::vector<float> synthesizeFlip() {
		const float seconds = 0.07f;
		const size_t count = static_cast<size_t>(seconds * kSampleRate);
		std::vector<float> samples(count);

		std::mt19937 rng(11);
		std::uniform_real_distribution<float> noise(-1.f, 1.f);

		for (size_t n = 0; n < count; n++) {
			const float t = static_cast<float>(n) / kSampleRate;
			const float tone =
				0.6f * std::sin(kTwoPi * 1250.f * t) * std::exp(-t / 0.012f)
				+ 0.3f * std::sin(kTwoPi * 2100.f * t) * std::exp(-t / 0.006f);
			const float click = 0.35f * noise(rng) * std::exp(-t / 0.0015f);
			samples[n] = tone + click;
		}
		return samples;
	}

	void loadBuffer(sf::SoundBuffer& buffer, const std::vector<float>& samples, float peak) {
		const auto pcm = toPcm(samples, peak);
		buffer.loadFromSamples(pcm.data(), pcm.size(), 1, kSampleRate);
	}
}

SoundEffects::SoundEffects() {
	loadBuffer(_placeBuffer, synthesizePlace(), 0.9f);
	loadBuffer(_flipBuffer, synthesizeFlip(), 0.8f);
}

void SoundEffects::play(const sf::SoundBuffer& buffer, float volume, float pitch) {
	if (_muted) {
		return;
	}
	sf::Sound& voice = _voices[_nextVoice];
	_nextVoice = (_nextVoice + 1) % _voices.size();

	voice.setBuffer(buffer);
	voice.setVolume(volume);
	voice.setPitch(pitch);
	voice.play();
}

void SoundEffects::playPlace() {
	play(_placeBuffer, 90.f, 1.f); // low sounds seem quieter, so a bit more volume
}

void SoundEffects::playFlip(float pitch) {
	play(_flipBuffer, 45.f, pitch);
}

void SoundEffects::setMuted(bool muted) {
	_muted = muted;
	if (muted) {
		for (auto& voice : _voices) voice.stop();
	}
}

bool SoundEffects::isMuted() const {
	return _muted;
}
