#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>

#include <functional>
#include <string>
#include <vector>

namespace diteb::ui {
	/// Finds the first CCLabelBMFont whose text is exactly `text`.
	cocos2d::CCLabelBMFont* findLabel(cocos2d::CCNode* root, std::string const& text);

	/// Finds the "Menu Music" label of the vanilla options layer (it is a two line label, so
	/// the text can be either "Menu\nMusic" or "Menu Music").
	cocos2d::CCLabelBMFont* findMenuMusicLabel(cocos2d::CCNode* root);

	/// Finds every checkbox (CCMenuItemToggler) inside `root`.
	std::vector<CCMenuItemToggler*> findTogglers(cocos2d::CCNode* root);

	/// The closest checkbox to a world position, or nullptr when there is none nearby.
	CCMenuItemToggler* findClosestToggler(
		cocos2d::CCNode* root, cocos2d::CCPoint const& worldPosition, float maxDistance
	);

	/// Small percentage field to put next to a volume control: a text input with a "%" sign
	/// after it. It is always there, so changing the value is one click and typing - no popup.
	/// `onValue` gets the typed value (0..1) whenever the text is a valid percentage.
	/// `outInput` receives the input so the caller can keep it in sync with the volume.
	cocos2d::CCNode* makePercentField(
		geode::TextInput*& outInput, std::function<void(float)> onValue, float scale = 0.42f
	);

	/// Writes `value` into the field as "80" / "2.3" / "99.9", unless the player is typing in
	/// it right now (then the text is left to them).
	void syncPercentField(geode::TextInput* input, float value);
}
