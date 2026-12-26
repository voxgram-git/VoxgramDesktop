#include "core/design_studio.h"

#include "core/application.h"
#include "core/design_panel.h"
#include "data/data_user.h"
#include "info/info_memento.h"
#include "info/stories/info_stories_widget.h"
#include "main/main_session.h"
#include "settings/sections/settings_advanced.h"
#include "settings/sections/settings_calls.h"
#include "settings/sections/settings_chat.h"
#include "settings/sections/settings_folders.h"
#include "settings/sections/settings_information.h"
#include "settings/sections/settings_notifications.h"
#include "settings/sections/settings_privacy_security.h"
#include "ui/effects/animation_value.h"
#include "window/themes/window_theme.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"

#include <QtGui/QShortcut>

namespace Core {
namespace {

class SessionPanel final : public Design::Panel {
public:
	using Design::Panel::Panel;
	rpl::lifetime lifetime;
};

Window::SessionController *CurrentSession() {
	const auto window = App().activePrimaryWindow();
	return (window && !window->locked() && !App().passcodeLocked())
		? window->sessionController()
		: nullptr;
}

bool Navigate(int index) {
	const auto session = CurrentSession();
	if (!session) {
		return false;
	}
	switch (index) {
	case 0: session->showSection(Info::Stories::Make(session->session().user())); break;
	case 1: session->showPeerHistory(session->session().user()); break;
	case 2: session->showSettings(); break;
	case 3: session->showSettings(Settings::InformationId()); break;
	case 4: session->showSettings(Settings::ChatId()); break;
	case 5: session->showSettings(Settings::NotificationsId()); break;
	case 6: session->showSettings(Settings::PrivacySecurityId()); break;
	case 7: session->showSettings(Settings::FoldersId()); break;
	case 8: session->showSettings(Settings::CallsId()); break;
	case 9: session->showSettings(Settings::AdvancedId()); break;
	default: return false;
	}
	return true;
}

}

void StartDesignStudio(QWidget *parent) {
	auto api = Design::Bindings();
	api.navigate = &Navigate;
	api.session = [=]() -> const void* {
		const auto window = App().activePrimaryWindow();
		return (window && window->widget().get() == parent) ? CurrentSession() : nullptr;
	};
	api.slowdown = [](int multiplier) { anim::SetSlowMultiplier(multiplier); };
	api.originalSpeed = anim::SlowMultiplier();
	api.palette = [] { return style::main_palette::save(); };
	api.apply = [](const QByteArray &palette) {
		if (style::main_palette::load(palette)) {
			Window::Theme::Background()->appliedEditedPalette();
		}
	};
	for (const auto &row : style::main_palette::data()) {
		const auto index = style::internal::GetPaletteIndex(row.name);
		if (index >= 0) {
			api.offsets.insert(QString(row.name), index * 4);
		}
	}
	const auto panel = new SessionPanel(parent, std::move(api));
	const auto pick = new QShortcut(QKeySequence(u"Ctrl+Alt+Shift+G"_q), parent);
	pick->setContext(Qt::ApplicationShortcut);
	QObject::connect(pick, &QShortcut::activated, panel, [=] { panel->pickWidget(); });
	const auto shortcut = new QShortcut(QKeySequence(u"Ctrl+Alt+Shift+D"_q), parent);
	shortcut->setContext(Qt::ApplicationShortcut);
	QObject::connect(shortcut, &QShortcut::activated, panel, [=] {
		if (panel->isVisible()) {
			panel->close();
		} else {
			panel->show();
			panel->raise();
		}
	});
	App().passcodeLockChanges() | rpl::on_next([=](bool locked) {
		if (locked) panel->close();
	}, panel->lifetime);
	panel->show();
}

}
