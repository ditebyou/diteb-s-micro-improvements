#include "AudioSettings.hpp"
#include "UIHelpers.hpp"

#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include <cmath>

using namespace geode::prelude;
using namespace diteb;

namespace {
	constexpr float FIELD_SCALE = 0.32f;
	constexpr float FIELD_OFFSET_Y = 18.f;
	constexpr float THUMB_EPSILON = 0.0005f;
}

/**
 * The pause menu already has the Music and SFX sliders - this puts the same inline percentage
 * field above them, so both can be set exactly (decimals allowed) instead of being dragged.
 *
 * The field follows the slider every frame (the game's slider callbacks are not called for
 * every step of a drag), and the slider follows the field.
 *
 * Menu Music is intentionally not here: it belongs to the main menu settings only.
 */
class $modify(DitebPauseLayer, PauseLayer) {
public:
	struct Fields {
		TextInput* musicField = nullptr;
		TextInput* sfxField = nullptr;

		float lastMusicThumb = -1.f;
		float lastSfxThumb = -1.f;
	};

	void customSetup() {
		PauseLayer::customSetup();

		if (!Mod::get()->getSettingValue<bool>("enable_audio_controls")) return;

		this->setupVanillaSliders();
		this->buildPercentFields();
		this->syncVolumeFields();
		this->scheduleUpdate();
	}

	void update(float dt) override {
		PauseLayer::update(dt);
		this->syncVolumeFields();
	}

	void musicSliderChanged(CCObject* sender) {
		PauseLayer::musicSliderChanged(sender);
		this->syncVolumeFields();
	}

	void sfxSliderChanged(CCObject* sender) {
		PauseLayer::sfxSliderChanged(sender);
		this->syncVolumeFields();
	}

	void volumeChanged() {
		PauseLayer::volumeChanged();
		this->syncVolumeFields();
	}

private:
	/// The game only reports the final value of a drag by default - with live dragging it
	/// reports every step, which is what keeps the percentage fields in sync.
	void setupVanillaSliders() {
		if (this->m_musicSlider) {
			this->m_musicSlider->setLiveDragging(true);
			m_fields->lastMusicThumb = this->m_musicSlider->getValue();
		}
		if (this->m_sfxSlider) {
			this->m_sfxSlider->setLiveDragging(true);
			m_fields->lastSfxThumb = this->m_sfxSlider->getValue();
		}
	}

	template <class Setter>
	void followSlider(Slider* slider, float& lastThumb, Setter setter) {
		if (!slider) return;
		auto value = slider->getValue();
		if (std::fabs(value - lastThumb) <= THUMB_EPSILON) return;

		lastThumb = value;
		setter(value);
	}

	void syncVolumeFields() {
		auto gameManager = GameManager::sharedState();
		if (!gameManager) return;

		this->followSlider(this->m_musicSlider, m_fields->lastMusicThumb, [](float value) {
			audio::setMusicVolume(value);
		});
		this->followSlider(this->m_sfxSlider, m_fields->lastSfxThumb, [](float value) {
			audio::setSfxVolume(value);
		});

		ui::syncPercentField(m_fields->musicField, gameManager->m_bgVolume);
		ui::syncPercentField(m_fields->sfxField, gameManager->m_sfxVolume);
	}

	void buildPercentFields() {
		auto content = this->m_musicSlider ? this->m_musicSlider->getParent() : nullptr;
		if (!content && this->m_sfxSlider) content = this->m_sfxSlider->getParent();
		if (!content) return;

		auto add = [&](Slider* slider, TextInput*& outField) {
			if (!slider || outField) return;

			auto world = content->convertToWorldSpace(
				slider->getPosition() + CCPoint{ 0.f, FIELD_OFFSET_Y }
			);

			auto node = ui::makePercentField(
				outField,
				[this, slider](float value) { this->onTyped(slider, value); },
				FIELD_SCALE
			);
			node->setPosition(content->convertToNodeSpace(world));
			content->addChild(node, 100);
		};

		add(this->m_musicSlider, m_fields->musicField);
		add(this->m_sfxSlider, m_fields->sfxField);
	}

	void onTyped(Slider* slider, float value) {
		if (slider && slider == this->m_sfxSlider) {
			audio::setSfxVolume(value);
			slider->setValue(value);
			m_fields->lastSfxThumb = slider->getValue();
		}
		else if (slider) {
			audio::setMusicVolume(value);
			slider->setValue(value);
			m_fields->lastMusicThumb = slider->getValue();
		}

		this->syncVolumeFields();
	}
};
