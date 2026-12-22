#include "AudioSettings.hpp"
#include "UIHelpers.hpp"
#include "VolumeInputPopup.hpp"

#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/binding/SliderThumb.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;
using namespace diteb;

namespace {
	constexpr float PERCENT_LABEL_SCALE = 0.4f;
	constexpr float PERCENT_LABEL_OFFSET_Y = 17.f;
}

/**
 * The pause menu already has the Music and SFX sliders - this adds the same clickable
 * percentage to them, so both can be set exactly (decimals allowed).
 *
 * Menu Music is intentionally not here: it belongs to the main menu settings only.
 */
class $modify(DitebPauseLayer, PauseLayer) {
public:
	struct Fields {
		CCLabelBMFont* musicPercent = nullptr;
		CCLabelBMFont* sfxPercent = nullptr;
		CCMenu* volumeMenu = nullptr;
	};

	void customSetup() {
		PauseLayer::customSetup();

		if (!Mod::get()->getSettingValue<bool>("enable_audio_controls")) return;

		this->buildPercentButtons();
		this->refreshVolumeLabels();
	}

	void musicSliderChanged(CCObject* sender) {
		PauseLayer::musicSliderChanged(sender);
		this->refreshVolumeLabels();
	}

	void sfxSliderChanged(CCObject* sender) {
		PauseLayer::sfxSliderChanged(sender);
		this->refreshVolumeLabels();
	}

	void volumeChanged() {
		PauseLayer::volumeChanged();
		this->refreshVolumeLabels();
	}

private:
	void buildPercentButtons() {
		auto content = m_musicSlider ? m_musicSlider->getParent() : nullptr;
		if (!content) {
			content = m_sfxSlider ? m_sfxSlider->getParent() : nullptr;
		}
		if (!content) return;

		auto menu = CCMenu::create();
		menu->setPosition({ 0.f, 0.f });
		content->addChild(menu, 100);
		m_fields->volumeMenu = menu;

		auto add = [&](Slider* slider, CCLabelBMFont*& outLabel, SEL_MenuHandler handler) {
			if (!slider || outLabel) return;

			auto world = content->convertToWorldSpace(
				slider->getPosition() + CCPoint{ 0.f, PERCENT_LABEL_OFFSET_Y }
			);

			auto percent = ui::makePercentButton(outLabel, this, handler, PERCENT_LABEL_SCALE);
			percent->setPosition(content->convertToNodeSpace(world));
			menu->addChild(percent);
		};

		add(m_musicSlider, m_fields->musicPercent, menu_selector(DitebPauseLayer::onMusicPercent));
		add(m_sfxSlider, m_fields->sfxPercent, menu_selector(DitebPauseLayer::onSfxPercent));
	}

	void refreshVolumeLabels() {
		auto gameManager = GameManager::sharedState();
		if (!gameManager) return;

		if (m_fields->musicPercent) {
			m_fields->musicPercent->setString(audio::formatPercent(gameManager->m_bgVolume).c_str());
		}
		if (m_fields->sfxPercent) {
			m_fields->sfxPercent->setString(audio::formatPercent(gameManager->m_sfxVolume).c_str());
		}
	}

	void onMusicPercent(CCObject* sender) {
		auto gameManager = GameManager::sharedState();
		auto current = gameManager ? gameManager->m_bgVolume : 0.5f;

		Ref<DitebPauseLayer> self = this;
		diteb::VolumeInputPopup::create(
			"Music Volume", current,
			[this, self](float value) {
				audio::setMusicVolume(value);
				if (m_musicSlider) m_musicSlider->setValue(value);
				this->refreshVolumeLabels();
			}
		)->show();
	}

	void onSfxPercent(CCObject* sender) {
		auto gameManager = GameManager::sharedState();
		auto current = gameManager ? gameManager->m_sfxVolume : 0.5f;

		Ref<DitebPauseLayer> self = this;
		diteb::VolumeInputPopup::create(
			"SFX Volume", current,
			[this, self](float value) {
				audio::setSfxVolume(value);
				if (m_sfxSlider) m_sfxSlider->setValue(value);
				this->refreshVolumeLabels();
			}
		)->show();
	}
};
