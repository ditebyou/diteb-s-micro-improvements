#include "AudioSettings.hpp"

#include <Geode/binding/FMODAudioEngine.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/MenuLayer.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;
using namespace diteb;

/**
 * The audio engine recalculates the menu music volume (from the Music slider) in a couple of
 * places - every frame is checked so the menu track always keeps the volume that was set with
 * its own slider, without ever touching the volume of the level songs.
 */
class $modify(DitebAudioEngine, FMODAudioEngine) {
	void update(float dt) {
		FMODAudioEngine::update(dt);
		if (Mod::get()->getSettingValue<bool>("enable_audio_controls")) {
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
 * The "menu music off" game variable is cleared before the menu is built, so the menu track
 * is always there for the new slider to control.
 */
class $modify(DitebMenuLayer, MenuLayer) {
	bool init() {
		if (Mod::get()->getSettingValue<bool>("enable_audio_controls")) {
			audio::ensureMenuMusicEnabled();
		}
		return MenuLayer::init();
	}
};
