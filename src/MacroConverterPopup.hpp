#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/binding/CCMenuItemToggler.hpp>
#include <Geode/ui/TextInput.hpp>
#include <asp/fs.hpp>

#include <vector>

namespace diteb {
	/// The AML to CML converter window: it lists the `.aml` files of the macro folder and turns
	/// them into xdBot `.cml` macros, one by one or all at once.
	///
	/// The window is opened *inside* the pause menu (`showIn`) instead of on its own scene
	/// layer, so it really is part of the pause menu: it is drawn over it and goes away with it.
	class MacroConverterPopup : public geode::Popup {
	public:
		static MacroConverterPopup* create();

		/// Shows the window as a child of `parent` (the pause layer).
		void showIn(cocos2d::CCNode* parent);

	protected:
		bool init();

		void onClose(cocos2d::CCObject* sender) override;

		void rebuildList();
		void convertOne(asp::fs::Path const& amlPath);
		void convertAll();
		void onBrowse();
		void toggleSettings();
		void refreshSettingWidgets();
		void onCleanReleases(cocos2d::CCObject* sender);

		void setStatus(std::string const& text, bool error = false);

		geode::ScrollLayer* m_scroll = nullptr;
		cocos2d::CCLabelBMFont* m_status = nullptr;
		cocos2d::CCLabelBMFont* m_folder = nullptr;
		cocos2d::CCNode* m_settingsPanel = nullptr;
		cocos2d::CCNode* m_listArea = nullptr;
		geode::TextInput* m_offsetInput = nullptr;
		geode::TextInput* m_authorInput = nullptr;
		CCMenuItemToggler* m_cleanToggle = nullptr;
		bool m_settingsOpen = false;

		geode::WeakRef<cocos2d::CCNode> m_parentLayer;

		std::vector<asp::fs::Path> m_files;
	};
}
