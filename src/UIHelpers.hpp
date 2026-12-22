#pragma once

#include <Geode/Geode.hpp>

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

	/// Builds the small, clickable percentage label used next to the volume sliders.
	/// `outLabel` receives the label so it can be updated later on.
	CCMenuItemSpriteExtra* makePercentButton(
		cocos2d::CCLabelBMFont*& outLabel, cocos2d::CCObject* target,
		cocos2d::SEL_MenuHandler handler, float scale
	);
}
