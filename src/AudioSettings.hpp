#pragma once

#include <Geode/Geode.hpp>

#include <string>

namespace diteb::audio {
	/// Menu Music has always been a checkbox in Geometry Dash. With this mod it becomes a
	/// real volume, stored on its own, completely independent from the Music slider.
	///
	/// All the values here are 0..1, exactly like `GameManager::m_bgVolume`.

	/// Volume of the menu track (0..1). On the very first run it simply inherits the
	/// current Music volume, so nothing changes until the player touches the new slider.
	float menuMusicVolume();

	/// Sets (and persists) the menu music volume, applying it to the audio engine right away.
	void setMenuMusicVolume(float volume);

	/// Re-applies the stored menu music volume, but only while the menu track is the one
	/// that is playing (used right after the game starts or fades in the menu track, and
	/// after the Music slider changed).
	void applyMenuMusicVolume();

	/// Cached "Audio Controls" setting. The engine hook runs every frame, so reading the
	/// setting there would be needless work - the value is pushed in when it changes instead.
	void setEnabled(bool value);
	bool enabled();

	/// Called every frame from the audio engine: keeps the menu track on its own volume
	/// while it plays, and hands the engine back to the Music volume everywhere else.
	void tickMenuMusic();

	/// Puts the engine's music volume back to the Music setting (level songs, previews).
	/// Called when a level starts, so a level can never inherit the menu music volume.
	void resetMusicVolume();

	/// Vanilla keeps "Menu Music" as a game variable that switches the track off entirely
	/// (0x0122 == true means "do not play menu music"). The checkbox is gone, so the switch is
	/// always cleared.
	void ensureMenuMusicEnabled();

	/// True while the actual menu loop is playing (and not a level song or a song preview).
	bool menuTrackPlaying();

	void setMusicVolume(float volume);
	void setSfxVolume(float volume);

	/// "80.00%", "2.35%" — used for the little fields next to the sliders.
	std::string formatPercent(float volume);

	/// Same as above without the percent sign, for the text of the input field.
	/// Two decimals, so tenths of a percent can be typed exactly ("2.35").
	std::string formatPercentNumber(float volume);

	/// Parses "80", "2.3", "99,9", " 55 % " -> 0..1. Returns false when it is not a number.
	bool parsePercent(std::string const& text, float& out);
}
