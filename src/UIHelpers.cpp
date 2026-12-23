#include "UIHelpers.hpp"

#include "AudioSettings.hpp"

#include <Geode/binding/CCMenuItemToggler.hpp>

#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace {
	constexpr float FIELD_WIDTH = 58.f;

	void collectChildren(CCNode* root, std::function<void(CCNode*)> const& visitor) {
		if (!root) return;
		for (auto child : CCArrayExt<CCNode>(root->getChildren())) {
			if (!child) continue;
			visitor(child);
			collectChildren(child, visitor);
		}
	}

	std::string normalise(std::string text) {
		for (auto& c : text) {
			if (c == '\n' || c == '\t') c = ' ';
		}
		// trim
		auto begin = text.find_first_not_of(' ');
		if (begin == std::string::npos) return "";
		auto end = text.find_last_not_of(' ');
		return text.substr(begin, end - begin + 1);
	}
}

namespace diteb::ui {
	CCLabelBMFont* findLabel(CCNode* root, std::string const& text) {
		CCLabelBMFont* found = nullptr;
		collectChildren(root, [&](CCNode* node) {
			if (found) return;
			if (auto label = typeinfo_cast<CCLabelBMFont*>(node)) {
				if (label->getString() && text == label->getString()) {
					found = label;
				}
			}
		});
		return found;
	}

	CCLabelBMFont* findMenuMusicLabel(CCNode* root) {
		CCLabelBMFont* found = nullptr;
		collectChildren(root, [&](CCNode* node) {
			if (found) return;
			auto label = typeinfo_cast<CCLabelBMFont*>(node);
			if (!label || !label->getString()) return;

			auto text = normalise(label->getString());
			// "Menu Music" and "Menu\nMusic" both end up as "Menu Music"
			if (text == "Menu Music" || text == "MENU MUSIC" || text == "Menu music") {
				found = label;
			}
		});
		return found;
	}

	std::vector<CCMenuItemToggler*> findTogglers(CCNode* root) {
		std::vector<CCMenuItemToggler*> togglers;
		collectChildren(root, [&](CCNode* node) {
			if (auto toggler = typeinfo_cast<CCMenuItemToggler*>(node)) {
				togglers.push_back(toggler);
			}
		});
		return togglers;
	}

	CCMenuItemToggler* findClosestToggler(
		CCNode* root, CCPoint const& worldPosition, float maxDistance
	) {
		CCMenuItemToggler* best = nullptr;
		float bestDistance = maxDistance;

		for (auto toggler : findTogglers(root)) {
			if (!toggler->isVisible()) continue;
			auto position = toggler->getParent()
				? toggler->getParent()->convertToWorldSpace(toggler->getPosition())
				: toggler->getPosition();
			auto distance = std::sqrt(
				std::pow(position.x - worldPosition.x, 2.f) + std::pow(position.y - worldPosition.y, 2.f)
			);
			if (distance <= bestDistance) {
				bestDistance = distance;
				best = toggler;
			}
		}
		return best;
	}

	CCNode* makePercentField(
		TextInput*& outInput, std::function<void(float)> onValue, float scale
	) {
		auto input = TextInput::create(FIELD_WIDTH, "100", "bigFont.fnt");
		input->setScale(scale);
		input->setCommonFilter(CommonFilter::UFloat);
		input->setMaxCharCount(6);
		input->setNumericMode(true);
		input->setAlignment(Label::Alignment::Center);
		input->setTextColor({ 120, 240, 255, 255 });
		input->setCallback([onValue = std::move(onValue)](std::string const& text) {
			float value = 0.f;
			if (onValue && audio::parsePercent(text, value)) {
				onValue(value);
			}
		});
		outInput = input;

		auto node = CCNode::create();
		node->setID("percent-field"_spr);

		input->setPosition({ 0.f, 0.f });
		node->addChild(input);

		auto sign = CCLabelBMFont::create("%", "bigFont.fnt");
		sign->setScale(scale * 1.1f);
		sign->setColor({ 120, 240, 255 });
		sign->setPosition({
			FIELD_WIDTH * scale * 0.5f + 3.f + sign->getContentSize().width * sign->getScale() * 0.5f,
			0.f
		});
		node->addChild(sign);

		return node;
	}

	void syncPercentField(TextInput* input, float value) {
		if (!input) return;
		// never fight the player while they are typing
		if (input->isFocused()) return;

		auto text = audio::formatPercentNumber(value);
		if (input->getString() != text) {
			input->setString(text);
		}
	}
}
