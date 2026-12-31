#include "AudioSettings.hpp"

#include <Geode/binding/FMODAudioEngine.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/MenuLayer.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace diteb;

namespace {
	bool audioControlsEnabled() {
		return diteb::audio::enabled();
	}
}

/// The engine hook runs every frame, so the setting is cached instead of being read there.
$on_mod(Loaded) {
	diteb::audio::setEnabled(Mod::get()->getSettingValue<bool>("enable_audio_controls"));
	listenForSettingChanges<bool>(
		"enable_audio_controls",
		[](bool value) { diteb::audio::setEnabled(value); },
		Mod::get()
	);
}

/**
 * The audio engine recalculates the music volume in a couple of places - every frame is
 * checked so the menu track always keeps the volume that was set with its own slider, while
 * everything that is not the menu track (level songs, song previews) stays on the Music
 * volume, exactly like vanilla.
 */
class $modify(DitebAudioEngine, FMODAudioEngine) {
	void update(float dt) {
		FMODAudioEngine::update(dt);
		if (audioControlsEnabled()) {
			audio::tickMenuMusic();
		}
	}
};

class $modify(DitebGameManager, GameManager) {
	void playMenuMusic() {
		audio::ensureMenuMusicEnabled();
		GameManager::playMenuMusic();
		audio::applyMenuMusicVolume();
	}

	void fadeInMenuMusic() {
		audio::ensureMenuMusicEnabled();
		GameManager::fadeInMenuMusic();
		audio::applyMenuMusicVolume();
	}
};

/**
 * Entering a level hands the engine's music volume back to the Music setting - a level song
 * must never inherit the menu music volume.
 */
class $modify(DitebPlayLayer, PlayLayer) {
	void onEnter() {
		auto enabled = audioControlsEnabled();
		if (enabled) {
			audio::resetMusicVolume();
		}

		PlayLayer::onEnter();

		// the level song may be started by the base call - make sure the engine is on the
		// Music volume afterwards as well
		if (enabled) {
			audio::resetMusicVolume();
		}
	}
};

/**
 * The "menu music off" game variable is cleared before the menu is built, so the menu track
 * is always there for the new slider to control.
 */
class $modify(DitebMenuLayer, MenuLayer) {
	bool init() {
		if (audioControlsEnabled()) {
			audio::ensureMenuMusicEnabled();
		}
		return MenuLayer::init();
	}
};
