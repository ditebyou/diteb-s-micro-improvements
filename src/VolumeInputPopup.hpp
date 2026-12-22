#pragma once

#include <Geode/Geode.hpp>

#include <functional>
#include <string>

namespace diteb {
	/// A tiny popup with a single text input: type the exact volume in percent
	/// (decimals allowed, e.g. "80", "2.3", "99,9").
	class VolumeInputPopup : public geode::Popup {
	public:
		static VolumeInputPopup* create(
			std::string const& title, float volume, std::function<void(float)> onApply
		);

	protected:
		bool init(std::string const& title, float volume, std::function<void(float)> onApply);

		void onApply(cocos2d::CCObject* sender);

		geode::TextInput* m_input = nullptr;
		std::function<void(float)> m_onApply;
	};
}
