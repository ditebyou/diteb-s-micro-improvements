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

	/// Listens to *every* slider drag in the game.
	///
	/// Geometry Dash only reports the value of a slider when the thumb is released, which is
	/// why the percentages used to lag behind the thumb. The drag itself is handled by
	/// `SliderTouchLogic`, so instead of guessing when a slider moved, the fields are told
	/// about it the moment the thumb is dragged - exactly like the Menu Music slider in the
	/// main menu settings behaves.
	///
	/// `owner` is only used to drop the listener automatically once the layer is gone.
	int addVolumeDragListener(cocos2d::CCObject* owner, std::function<void()> listener);
	void removeVolumeDragListener(int id);

	/// Called by the `SliderTouchLogic` hook. Runs every listener whose owner is still alive.
	void notifyVolumeDrag();

	/// A modern looking card for the converter window: a dark rounded box with a dashed
	/// border, like the drop zone of the web version. Anchored bottom left.
	cocos2d::CCNode* makeDashedCard(
		cocos2d::CCSize size, cocos2d::ccColor3B fill = { 26, 34, 54 },
		cocos2d::ccColor4B border = { 92, 116, 156, 255 }, unsigned char fillOpacity = 255
	);

	/// Plain line of text with a shadow, used all over the converter window.
	cocos2d::CCLabelBMFont* makeLabel(
		cocos2d::CCNode* parent, std::string const& text, float scale, cocos2d::ccColor3B color,
		cocos2d::CCPoint position
	);
}
