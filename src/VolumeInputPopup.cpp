#include "VolumeInputPopup.hpp"

#include "AudioSettings.hpp"

using namespace geode::prelude;

namespace diteb {
	VolumeInputPopup* VolumeInputPopup::create(
		std::string const& title, float volume, std::function<void(float)> onApply
	) {
		auto ret = new VolumeInputPopup();
		if (ret->init(title, volume, std::move(onApply))) {
			ret->autorelease();
			return ret;
		}
		delete ret;
		return nullptr;
	}

	bool VolumeInputPopup::init(
		std::string const& title, float volume, std::function<void(float)> onApply
	) {
		if (!Popup::init(260.f, 145.f)) return false;

		m_onApply = std::move(onApply);

		this->setTitle(title);

		auto hint = CCLabelBMFont::create(
			"Type a value from 0 to 100.\nDecimals are allowed, for example 99.9",
			"bigFont.fnt"
		);
		hint->setScale(0.3f);
		hint->setAlignment(kCCTextAlignmentCenter);
		hint->setPosition({ 130.f, 52.f });
		m_mainLayer->addChild(hint);

		m_input = TextInput::create(150.f, "100", "bigFont.fnt");
		m_input->setCommonFilter(CommonFilter::UFloat);
		m_input->setMaxCharCount(6);
		m_input->setNumericMode(true);
		m_input->setString(audio::formatPercentNumber(volume));
		m_input->setPosition({ 130.f, 84.f });
		m_mainLayer->addChild(m_input);

		auto okSprite = ButtonSprite::create("OK", "goldFont.fnt", "GJ_button_01.png", 0.8f);
		auto okButton = CCMenuItemSpriteExtra::create(
			okSprite, this, menu_selector(VolumeInputPopup::onApply)
		);
		okButton->setPosition({ 130.f, 22.f });
		m_buttonMenu->addChild(okButton);

		return true;
	}

	void VolumeInputPopup::onApply(CCObject* sender) {
		float value = 0.f;
		if (!m_input || !audio::parsePercent(m_input->getString(), value)) {
			FLAlertLayer::create(
				"Invalid value",
				"Please type a number between <cy>0</c> and <cy>100</c>.\n"
				"Decimals are allowed, for example <cg>99.9</c> or <cg>2,3</c>.",
				"OK"
			)->show();
			return;
		}

		if (m_onApply) m_onApply(value);
		this->onClose(nullptr);
	}
}
