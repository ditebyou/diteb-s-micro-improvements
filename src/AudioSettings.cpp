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

	float clamp01(float value) {
		if (value < 0.f) return 0.f;
		if (value > 1.f) return 1.f;
		return value;
	}

	std::string fileNameOf(std::string const& path) {
		auto slash = path.find_last_of("/\\");
		return slash == std::string::npos ? path : path.substr(slash + 1);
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

		auto engine = FMODAudioEngine::sharedEngine();
		if (!engine) return;

		// The same thing `FMODAudioEngine::setBackgroundMusicVolume` does, except that this
		// value belongs to the menu track only.
		engine->m_musicVolume = volume;
		engine->m_musicFadeStart = 0.f;
		if (engine->m_backgroundMusicChannel) {
			engine->m_backgroundMusicChannel->setVolume(volume);
		}
	}

	void applyMenuMusicVolume() {
		if (!menuTrackPlaying()) return;

		auto engine = FMODAudioEngine::sharedEngine();
		if (!engine) return;

		auto volume = menuMusicVolume();
		engine->m_musicVolume = volume;
		if (engine->m_musicFadeStart == 0.f && engine->m_backgroundMusicChannel) {
			engine->m_backgroundMusicChannel->setVolume(volume);
		}
	}

	void tickMenuMusic() {
		auto engine = FMODAudioEngine::sharedEngine();
		if (!engine) return;

		// while the menu track is playing, the engine's music volume belongs to the
		// Menu Music slider. Everywhere else it belongs to the game again.
		static bool hijacked = false;

		if (menuTrackPlaying()) {
			hijacked = true;

			auto wanted = menuMusicVolume();
			engine->m_musicVolume = wanted;

			// a running fade-in calculates its own curve from `m_musicVolume`, so the
			// channel is left alone until the fade is over
			if (engine->m_musicFadeStart == 0.f && engine->m_backgroundMusicChannel) {
				engine->m_backgroundMusicChannel->setVolume(wanted);
			}
			return;
		}

		if (hijacked) {
			hijacked = false;
			if (auto gameManager = GameManager::sharedState()) {
				// hand the audio engine back to the Music volume (level songs, previews...)
				engine->m_musicVolume = gameManager->m_bgVolume;
			}
		}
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
		auto tenths = static_cast<int>(std::lround(clamp01(volume) * 1000.f));
		if (tenths % 10 == 0) {
			return fmt::format("{}", tenths / 10);
		}
		return fmt::format("{}.{}", tenths / 10, tenths % 10);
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
