#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QSlider>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QStackedWidget>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QSettings>
#include <QtCore/QTimer>
#include <QtCore/QSignalBlocker>
#include <QtWidgets/QShortcut>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QRegularExpressionValidator>
#include <QtCore/QVariantAnimation>
#include <algorithm>
#include <cmath>
#include <memory>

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

#include "timeline.h"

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
	Timeline &timeline() {
		return _transition;
	}
	void reload() {
		setFixedHeight(resizeGetHeight(width()));
	}
	void replay() {
		_transition.play(Live::number(0));
	}
	void setData(BalanceState state, const QString &nano);
	void toggle() {
		_session->hidden = !_session->hidden;
		replay();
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
	Timeline _transition;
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
	connect(&_transition, &QVariantAnimation::valueChanged, this, [this] {
		update();
	});
	setData(BalanceState::Ready, u"1284500000000"_q);
}

void WalletCard::setData(BalanceState state, const QString &nano) {
	_state = state;
	_amount = FormatBalance(nano);
	_eye->setVisible(state == BalanceState::Ready);
	replay();
	update();
}

#include "profile.h"
#include "studio.h"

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
	if (app.arguments().size() == 3 && app.arguments()[1] == QStringLiteral("--test")) {
		auto studio = Preview::Studio(QString(), true);
		studio.setAttribute(Qt::WA_DontShowOnScreen);
		studio.show();
		app.processEvents();
		return studio.check(app.arguments()[2]);
	}
	auto window = Preview::Studio(app.arguments().value(1) == QStringLiteral("--live")
		? app.arguments().value(2)
		: QString());
	window.show();
	return app.exec();
}
