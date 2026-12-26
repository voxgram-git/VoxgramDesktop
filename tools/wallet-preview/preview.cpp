#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QRegularExpressionValidator>
#include <QtCore/QVariantAnimation>
#include <algorithm>

namespace Preview {

namespace tr {
constexpr auto now = 0;
#include "strings.inc"
}

QString operator""_q(const char16_t *text, size_t length) {
	return QString::fromUtf16(reinterpret_cast<const ushort*>(text), int(length));
}

[[noreturn]] void Unexpected(const char *error) {
	qFatal("%s", error);
}

bool Russian() {
	return true;
}

int Px(int value) {
	return value;
}

enum class BalanceState { Loading, Unlinked, Ready, Unavailable };

struct Transition : QVariantAnimation {
	double value(double fallback) const {
		return state() == Running ? currentValue().toDouble() : fallback;
	}
};

struct Session {
	bool hidden = false;
	bool walletBalanceHidden() const {
		return hidden;
	}
};

class WalletCard final : public QWidget {
public:
	explicit WalletCard(QWidget *parent = nullptr);
	void finishAnimation() {
		_transition.stop();
	}
	void setData(BalanceState state, const QString &nano);
	void toggle() {
		_session->hidden = !_session->hidden;
		_transition.stop();
		_transition.start();
	}

private:
	void paintEvent(QPaintEvent *) override;
	int resizeGetHeight(int newWidth);
	void resizeEvent(QResizeEvent *) override {
		resizeGetHeight(width());
	}
	bool isOver() const {
		return underMouse() && !_eye->underMouse();
	}
	QString title() const;
	QString action() const;

	Session _demo;
	Session * const _session = &_demo;
	QToolButton * const _eye = new QToolButton(this);
	Transition _transition;
	BalanceState _state = BalanceState::Ready;
	QString _amount;
	const QString _address = QStringLiteral("0:98c41df2") + QString(48, u'0') + u"d84e90af"_q;
};

#include "card.inc"

WalletCard::WalletCard(QWidget *parent) : QWidget(parent) {
	setFixedHeight(resizeGetHeight(width()));
	_eye->setStyleSheet("border:none;background:transparent");
	_eye->setCursor(Qt::PointingHandCursor);
	connect(_eye, &QToolButton::clicked, this, &WalletCard::toggle);
	_transition.setDuration(320);
	_transition.setStartValue(0.);
	_transition.setEndValue(1.);
	connect(&_transition, &QVariantAnimation::valueChanged, this, [this] {
		update();
	});
	setData(BalanceState::Ready, u"1284500000000"_q);
}

void WalletCard::setData(BalanceState state, const QString &nano) {
	_state = state;
	_amount = FormatBalance(nano);
	_eye->setVisible(state == BalanceState::Ready);
	_transition.stop();
	_transition.start();
	update();
}

#include "profile.h"

int Capture(const QString &file) {
	auto card = WalletCard();
	card.resize(408, 162);
	auto image = QImage(816, 324, QImage::Format_ARGB32_Premultiplied);
	image.fill(QColor(23, 33, 43));
	auto painter = QPainter(&image);
	painter.fillRect(408, 0, 408, 324, Qt::white);
	for (auto i = 0; i < 4; ++i) {
		if (i == 1) card.toggle();
		if (i == 2) card.setData(BalanceState::Unlinked, {});
		if (i == 3) card.setData(BalanceState::Unavailable, {});
		card.finishAnimation();
		card.render(&painter, QPoint((i % 2) * 408, (i / 2) * 162), QRegion(), QWidget::DrawChildren);
	}
	painter.end();
	return image.save(file) ? 0 : 1;
}

}

int main(int argc, char **argv) {
	QApplication app(argc, argv);
	if (app.arguments().size() == 3 && app.arguments()[1] == QStringLiteral("--profile")) {
		return Preview::CaptureProfile(app.arguments()[2]);
	}
	if (app.arguments().size() == 3 && app.arguments()[1] == QStringLiteral("--png")) {
		return Preview::Capture(app.arguments()[2]);
	}
	auto window = QWidget();
	window.setWindowTitle(QStringLiteral("Voxgram • Мой профиль • Qt %1").arg(qVersion()));
	window.setMinimumWidth(Preview::infoMinimalWidth);
	const auto layout = new QVBoxLayout(&window);
	layout->setContentsMargins(0, 0, 0, 10);
	const auto scroll = new QScrollArea();
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setWidgetResizable(true);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	const auto profile = new Preview::Profile();
	scroll->setWidget(profile);
	layout->addWidget(scroll);
	const auto card = profile->card();
	const auto options = new QHBoxLayout();
	options->setContentsMargins(16, 0, 16, 0);
	const auto visible = new QCheckBox(QStringLiteral("Карточка VXC"));
	visible->setChecked(true);
	options->addWidget(visible);
	options->addStretch();
	QObject::connect(visible, &QCheckBox::toggled, profile, [=](bool enabled) {
		profile->setWallet(enabled);
		scroll->verticalScrollBar()->setValue(0);
	});
	layout->addLayout(options);
	const auto controls = new QHBoxLayout();
	controls->setContentsMargins(16, 0, 16, 0);
	const auto state = new QComboBox();
	state->addItems({ QStringLiteral("Загрузка"), QStringLiteral("Без привязки"),
		QStringLiteral("Баланс"), QStringLiteral("Нет связи") });
	state->setCurrentIndex(2);
	const auto amount = new QLineEdit(QStringLiteral("1284500000000"));
	amount->setValidator(new QRegularExpressionValidator(
		QRegularExpression(QStringLiteral("0|[1-9][0-9]{0,36}")), amount));
	const auto theme = new QToolButton();
	theme->setText(QStringLiteral("Тема"));
	theme->setCheckable(true);
	controls->addWidget(state);
	controls->addWidget(amount);
	options->addWidget(theme);
	layout->addLayout(controls);
	const auto note = new QLabel(QStringLiteral("Демо · Сумма в наноVXC"));
	note->setAlignment(Qt::AlignCenter);
	layout->addWidget(note);
	const auto refresh = [=] {
		amount->setEnabled(state->currentIndex() == 2);
		if (amount->hasAcceptableInput() || !amount->isEnabled()) {
			card->setData(Preview::BalanceState(state->currentIndex()), amount->text());
		}
	};
	QObject::connect(state, qOverload<int>(&QComboBox::currentIndexChanged), card, refresh);
	QObject::connect(amount, &QLineEdit::textChanged, card, refresh);
	const auto palette = [&window, profile](bool light) {
		profile->setLight(light);
		window.setStyleSheet(light
			? "QWidget{background:white;color:#182433}"
			: "QWidget{background:#17212b;color:#e3edf8}");
	};
	QObject::connect(theme, &QToolButton::toggled, &window, palette);
	palette(false);
	window.resize(Preview::infoDesiredWidth, 848);
	window.show();
	return app.exec();
}
