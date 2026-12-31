#include "AudioSettings.hpp"

#include <Geode/binding/FMODAudioEngine.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/PlayLayer.hpp>

#include <algorithm>
#include <cmath>
#include <fmt/format.h>

using namespace geode::prelude;

namespace {
	constexpr char const* MENU_VOLUME_KEY = "menu_music_volume";
	//! no saved value yet
	constexpr float MENU_VOLUME_DEFAULT = -1.f;

	//! true while the menu track owns the engine's music volume
	bool s_hijacked = false;
	//! cached "Audio Controls" setting, see `diteb::audio::setEnabled`
	bool s_enabled = true;

	float clamp01(float value) {
		if (value < 0.f) return 0.f;
		if (value > 1.f) return 1.f;
		return value;
	}

	std::string fileNameOf(std::string const& path) {
		auto slash = path.find_last_of("/\\");
		return slash == std::string::npos ? path : path.substr(slash + 1);
	}

	/// Puts the menu track on its own volume.
	///
	/// While a fade-in is running, `FMODAudioEngine::updateBackgroundFade` recalculates the
	/// music volume from `m_musicVolume` every frame - so during a fade the value is stored
	/// there, and the channel group is left alone. Outside of a fade the engine's own music
	/// volume is kept exactly as the game wants it (the Music slider) and only the background
	/// music channel group is set to the menu music value.
	void applyMenuVolume(float musicVolume) {
		auto engine = FMODAudioEngine::sharedEngine();
		if (!engine) return;

		auto wanted = diteb::audio::menuMusicVolume();

		if (engine->m_musicFadeStart != 0.f) {
			engine->m_musicVolume = wanted;
			return;
		}

		engine->m_musicVolume = musicVolume;
		if (engine->m_backgroundMusicChannel) {
			engine->m_backgroundMusicChannel->setVolume(wanted);
		}
	}
}

namespace diteb::audio {
	bool menuTrackPlaying() {
		if (PlayLayer::get()) return false;

		auto gameManager = GameManager::sharedState();
		auto engine = FMODAudioEngine::sharedEngine();
		if (!gameManager || !engine) return false;

		auto menuFile = fileNameOf(gameManager->getMenuMusicFile());
		if (menuFile.empty()) return false;

		for (auto const& [musicID, music] : engine->m_fmodMusic) {
			if (music.m_channelID > 0 && fileNameOf(music.m_filePath) == menuFile) {
				return true;
			}
		}
		return false;
	}

	float menuMusicVolume() {
		auto mod = Mod::get();
		auto saved = mod->getSavedValue<float>(MENU_VOLUME_KEY, MENU_VOLUME_DEFAULT);
		if (saved < 0.f) {
			// first run: keep the current sound exactly as the player is used to it
			float inherited = 0.5f;
			if (auto gameManager = GameManager::sharedState()) {
				inherited = clamp01(gameManager->m_bgVolume);
			}
			mod->setSavedValue<float>(MENU_VOLUME_KEY, inherited);
			return inherited;
		}
		return clamp01(saved);
	}

	void setMenuMusicVolume(float volume) {
		volume = clamp01(volume);
		Mod::get()->setSavedValue<float>(MENU_VOLUME_KEY, volume);
		applyMenuMusicVolume();
	}

	void applyMenuMusicVolume() {
		auto gameManager = GameManager::sharedState();
		auto engine = FMODAudioEngine::sharedEngine();
		if (!gameManager || !engine) return;
		if (!menuTrackPlaying()) return;

		s_hijacked = true;
		applyMenuVolume(clamp01(gameManager->m_bgVolume));
	}

	void setEnabled(bool value) {
		s_enabled = value;
	}

	bool enabled() {
		return s_enabled;
	}

	void tickMenuMusic() {
		// the cheapest possible bail-out: this runs on every single frame
		if (!s_enabled) return;

		auto gameManager = GameManager::sharedState();
		auto engine = FMODAudioEngine::sharedEngine();
		if (!gameManager || !engine) return;

		auto musicVolume = clamp01(gameManager->m_bgVolume);

		if (!menuTrackPlaying()) {
			// level songs, song previews, the map: the engine belongs to the game again
			if (s_hijacked) {
				s_hijacked = false;
				engine->setBackgroundMusicVolume(musicVolume);
			}
			return;
		}

		s_hijacked = true;
		applyMenuVolume(musicVolume);
	}

	void resetMusicVolume() {
		auto gameManager = GameManager::sharedState();
		auto engine = FMODAudioEngine::sharedEngine();
		if (!gameManager || !engine) return;

		s_hijacked = false;
		auto musicVolume = clamp01(gameManager->m_bgVolume);

		// never cut a running fade short - it recalculates the volume from this value anyway
		if (engine->m_musicFadeStart != 0.f) {
			engine->m_musicVolume = musicVolume;
			return;
		}

		// the very same thing the game does - this is what makes sure a level song always
		// starts with the Music volume, no matter what the menu was doing before
		engine->setBackgroundMusicVolume(musicVolume);
	}

	void ensureMenuMusicEnabled() {
		auto gameManager = GameManager::sharedState();
		if (!gameManager) return;

		// 0x0122 is geometry dash's own "turn the menu music off" switch
		if (gameManager->getGameVariable("0122")) {
			gameManager->setGameVariable("0122", false);
		}
	}

	void setMusicVolume(float volume) {
		volume = clamp01(volume);

		auto gameManager = GameManager::sharedState();
		if (gameManager) gameManager->m_bgVolume = volume;

		if (auto engine = FMODAudioEngine::sharedEngine()) {
			engine->setBackgroundMusicVolume(volume);
		}

		// the music volume just changed - do not let it leak into the menu track
		applyMenuMusicVolume();
	}

	void setSfxVolume(float volume) {
		volume = clamp01(volume);

		auto gameManager = GameManager::sharedState();
		if (gameManager) gameManager->m_sfxVolume = volume;

		if (auto engine = FMODAudioEngine::sharedEngine()) {
			engine->setEffectsVolume(volume);
		}
	}

	std::string formatPercent(float volume) {
		return formatPercentNumber(volume) + "%";
	}

	std::string formatPercentNumber(float volume) {
		// two decimals, always: the field shows "80.00" and "2.35", so the precision is
		// obvious and a slider drag never looks like it stopped updating
		auto hundredths = static_cast<int>(std::lround(clamp01(volume) * 10000.f));
		return fmt::format("{}.{:02d}", hundredths / 100, hundredths % 100);
	}

	bool parsePercent(std::string const& text, float& out) {
		float whole = 0.f;
		float fraction = 0.f;
		float divisor = 1.f;
		bool anyDigit = false;
		bool afterDot = false;
		bool negative = false;

		for (auto c : text) {
			if (c == ' ' || c == '\t') continue;
			if (c == '%') break;
			if (c == ',' || c == '.') {
				if (afterDot) return false;
				afterDot = true;
				continue;
			}
			if (c == '-' && !anyDigit && !afterDot) {
				negative = true;
				continue;
			}
			if (c < '0' || c > '9') return false;

			anyDigit = true;
			if (afterDot) {
				divisor *= 10.f;
				fraction += static_cast<float>(c - '0') / divisor;
			}
			else {
				whole = whole * 10.f + static_cast<float>(c - '0');
				// nobody needs more than 3 digits of percent
				if (whole > 999.f) return false;
			}
		}

		if (!anyDigit) return false;

		auto value = whole + fraction;
		if (negative || value < 0.f) value = 0.f;

		out = clamp01(value / 100.f);
		return true;
	}
}
