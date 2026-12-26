#include "info/profile/info_profile_wallet.h"

#include "core/application.h"
#include "lang/lang_instance.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "mtproto/sender.h"
#include "ui/abstract_button.h"
#include "ui/effects/animations.h"
#include "ui/style/style_core_scale.h"
#include "ui/wrap/slide_wrap.h"
#include "ui/wrap/vertical_layout.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtGui/QGuiApplication>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

namespace Info::Profile {
namespace {

enum class BalanceState { Loading, Unlinked, Ready, Unavailable };

[[nodiscard]] bool Russian() {
	return Core::App().langpack().id().startsWith(u"ru"_q);
}

[[nodiscard]] int Px(int value) {
	return style::ConvertScale(value);
}

[[nodiscard]] QString FormatBalance(const QString &nano) {
	const auto padded = nano.rightJustified(10, u'0');
	auto whole = padded.chopped(9);
	for (auto i = whole.size() - 3; i > 0; i -= 3) {
		whole.insert(i, QChar(0x202F));
	}
	auto fraction = padded.right(9);
	while (fraction.endsWith(u'0')) {
		fraction.chop(1);
	}
	if (!fraction.isEmpty()) {
		whole += (Russian() ? u","_q : u"."_q) + fraction;
	}
	return whole + u" VXC"_q;
}

class WalletCard final : public Ui::AbstractButton {
public:
	WalletCard(QWidget *parent, not_null<Main::Session*> session);

private:
	void refresh();
	void showState(BalanceState state, QString amount = {}, QString address = {});
	void updateVisibilityButton();
	void paintEvent(QPaintEvent *event) override;
	int resizeGetHeight(int newWidth) override;
	void showEvent(QShowEvent *event) override;
	void hideEvent(QHideEvent *event) override;
	[[nodiscard]] QString title() const;
	[[nodiscard]] QString action() const;

	const not_null<Main::Session*> _session;
	Ui::AbstractButton * const _eye;
	QTimer _timer;
	BalanceState _state = BalanceState::Loading;
	bool _pending = false;
	QString _amount;
	QString _address;
	Ui::Animations::Simple _transition;
	MTP::Sender _sender;
};

WalletCard::WalletCard(QWidget *parent, not_null<Main::Session*> session)
: Ui::AbstractButton(parent)
, _session(session)
, _eye(new Ui::AbstractButton(this))
, _sender(&session->mtp()) {
	setPointerCursor(true);
	setClickedCallback([=] {
		const auto profile = (_state == BalanceState::Unlinked);
		QDesktopServices::openUrl(QUrl(profile
			? u"https://wallet.voxgram.fun/walletapp#profile"_q
			: u"https://wallet.voxgram.fun/walletapp"_q));
	});
	_eye->hide();
	_eye->setPointerCursor(true);
	_eye->setClickedCallback([=] {
		_session->setWalletBalanceHidden(!_session->walletBalanceHidden());
		updateVisibilityButton();
	});
	_timer.setInterval(30000);
	QObject::connect(&_timer, &QTimer::timeout, this, [=] { refresh(); });
	QObject::connect(qGuiApp, &QGuiApplication::applicationStateChanged,
		this, [=](Qt::ApplicationState state) {
			if (state == Qt::ApplicationActive) {
				refresh();
			}
		});
}

void WalletCard::showEvent(QShowEvent *event) {
	Ui::AbstractButton::showEvent(event);
	_timer.start();
	refresh();
}

void WalletCard::hideEvent(QHideEvent *event) {
	_timer.stop();
	Ui::AbstractButton::hideEvent(event);
}

void WalletCard::refresh() {
	if (_pending || !isVisible()
		|| QGuiApplication::applicationState() != Qt::ApplicationActive
		|| _session->voxgramLayer() < 2
		|| !_session->supportsVoxgramFeature(u"wallet.balance"_q)) {
		return;
	}
	_pending = true;
	_sender.request(MTPvl_GetWalletBalance(
	)).done([=](const MTPvl_WalletBalance &result) {
		_pending = false;
		const auto &data = result.data();
		const auto state = qs(data.vstate());
		const auto address = qs(data.vaddress());
		const auto nano = qs(data.vnano());
		static const auto kAmount = QRegularExpression(
			u"\\A(?:0|[1-9][0-9]{0,36})\\z"_q);
		static const auto kAddress = QRegularExpression(
			u"\\A0:[a-f0-9]{64}\\z"_q);
		if (state == u"unlinked"_q) {
			showState(BalanceState::Unlinked);
		} else if (state == u"ready"_q
			&& kAmount.match(nano).hasMatch()
			&& kAddress.match(address).hasMatch()) {
			showState(BalanceState::Ready, FormatBalance(nano), address);
		} else {
			showState(BalanceState::Unavailable);
		}
	}).fail([=] {
		_pending = false;
		showState(BalanceState::Unavailable);
	}).handleAllErrors().send();
}

void WalletCard::showState(BalanceState state, QString amount, QString address) {
	if (_state == state && _amount == amount && _address == address) {
		return;
	}
	_state = state;
	_amount = std::move(amount);
	_address = std::move(address);
	setAccessibleName(action());
	_eye->setVisible(state == BalanceState::Ready);
	updateVisibilityButton();
}

void WalletCard::updateVisibilityButton() {
	const auto show = _session->walletBalanceHidden();
	_eye->setAccessibleName(show
		? (Russian() ? tr::lng_vxc_show_ru : tr::lng_vxc_show)(tr::now)
		: (Russian() ? tr::lng_vxc_hide_ru : tr::lng_vxc_hide)(tr::now));
	_transition.start([=] { update(); }, 0., 1., 320);
	update();
}

QString WalletCard::title() const {
	switch (_state) {
	case BalanceState::Ready:
		return _session->walletBalanceHidden() ? u"•••••• VXC"_q : _amount;
	case BalanceState::Loading:
		return (Russian() ? tr::lng_vxc_loading_ru : tr::lng_vxc_loading)(tr::now);
	case BalanceState::Unlinked:
		return (Russian() ? tr::lng_vxc_unlinked_ru : tr::lng_vxc_unlinked)(tr::now);
	case BalanceState::Unavailable:
		return (Russian() ? tr::lng_vxc_unavailable_ru : tr::lng_vxc_unavailable)(tr::now);
	}
	Unexpected("Unknown wallet state.");
}

QString WalletCard::action() const {
	return (_state == BalanceState::Unlinked)
		? (Russian() ? tr::lng_vxc_connect_ru : tr::lng_vxc_connect)(tr::now)
		: (Russian() ? tr::lng_vxc_open_ru : tr::lng_vxc_open)(tr::now);
}

int WalletCard::resizeGetHeight(int newWidth) {
	_eye->setGeometry(newWidth - Px(65), Px(10), Px(44), Px(40));
	return Px(162);
}

void WalletCard::paintEvent(QPaintEvent *) {
	auto p = QPainter(this);
	p.setRenderHint(QPainter::Antialiasing);
	const auto card = rect().adjusted(Px(16), Px(6), -Px(16), -Px(10));
	const auto progress = _transition.value(1.);
	auto clip = QPainterPath();
	clip.addRoundedRect(card, Px(17), Px(17));
	p.setClipPath(clip);
	auto gradient = QLinearGradient(card.topLeft(), card.bottomRight());
	gradient.setColorAt(0., QColor(19, 151, 225));
	gradient.setColorAt(1., QColor(33, 71, 193));
	p.fillRect(card, gradient);
	const auto right = card.right() + Px(12) * (1. - progress);
	for (auto i = 0; i != 3; ++i) {
		const auto x = right - Px(78) + i * Px(35);
		auto path = QPainterPath();
		path.moveTo(x - Px(55), 0);
		path.lineTo(x, Px(108));
		path.quadTo(x + Px(10), Px(130), x + Px(22), Px(108));
		path.lineTo(x + Px(77), 0);
		p.setPen(QPen(QColor(119, 222, 255, 75), Px(i ? 3 : 18)));
		p.drawPath(path);
	}
	if (isOver()) {
		p.fillRect(card, QColor(255, 255, 255, 12));
	}
	const auto left = card.left() + Px(18);
	const auto available = card.width() - Px(36);
	const auto text = [&](QString value, int y, int size, int width) {
		auto f = font();
		f.setPixelSize(Px(size));
		f.setWeight(QFont::DemiBold);
		p.setFont(f);
		p.setPen(Qt::white);
		p.drawText(left, Px(y), p.fontMetrics().elidedText(
			value, Qt::ElideMiddle, width));
	};
	text(u"VXC Wallet"_q, 35, 14, available - Px(40));
	p.setOpacity(0.25 + 0.75 * progress);
	const auto label = title();
	auto size = (_state == BalanceState::Ready) ? 24 : 17;
	auto amountFont = font();
	amountFont.setWeight(QFont::DemiBold);
	amountFont.setPixelSize(Px(size));
	while (size > 12
		&& QFontMetrics(amountFont).horizontalAdvance(label) > available) {
		amountFont.setPixelSize(Px(--size));
	}
	if (QFontMetrics(amountFont).horizontalAdvance(label) > available
		&& _state == BalanceState::Ready) {
		const auto split = label.size() / 2;
		text(label.left(split), 54, size, available);
		text(label.mid(split), 72, size, available);
	} else {
		text(label, 72 + int(5 * (1. - progress)), size, available);
	}
	p.setOpacity(1.);
	if (_state == BalanceState::Ready) {
		p.setOpacity(0.84);
		text(_address.left(10) + u"…"_q + _address.right(8), 94, 12, available);
		p.setOpacity(1.);
		const auto c = _eye->geometry().center();
		const auto x = c.x();
		const auto y = c.y();
		auto eye = QPainterPath();
		eye.moveTo(x - Px(10), y);
		eye.quadTo(x, y - Px(13), x + Px(10), y);
		eye.quadTo(x, y + Px(13), x - Px(10), y);
		p.setPen(QPen(Qt::white, Px(2)));
		p.drawPath(eye);
		p.drawEllipse(c, Px(2), Px(2));
		if (_session->walletBalanceHidden()) {
			p.drawLine(c - QPoint(Px(9), Px(9)), c + QPoint(Px(9), Px(9)));
		}
	}
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(255, 255, 255, 40));
	const auto pill = QRect(left - Px(5), Px(107),
		std::min(available + Px(5), Px(186)), Px(33));
	p.drawRoundedRect(pill, Px(16), Px(16));
	p.translate(Px(9), 0);
	text(action() + u"  ↗"_q, 128, 13, pill.width() - Px(28));
}

}

void AddWalletCard(
		not_null<Ui::VerticalLayout*> layout,
		not_null<Main::Session*> session) {
	const auto wrap = layout->add(object_ptr<Ui::SlideWrap<WalletCard>>(
		layout,
		object_ptr<WalletCard>(layout, session)));
	wrap->toggleOn(session->voxgramLayerValue() | rpl::map([=](int layer) {
		return layer >= 2 && session->supportsVoxgramFeature(u"wallet.balance"_q);
	}));
}

}
