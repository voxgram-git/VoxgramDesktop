#include "design_panel.h"

#include <QtWidgets/QApplication>
#include <QtCore/QEventLoop>

int main(int argc, char **argv) {
	auto app = QApplication(argc, argv);
	auto api = Core::Design::Bindings();
	api.offsets.insert(QStringLiteral("windowBg"), 0);
	api.offsets.insert(QStringLiteral("msgInBg"), 4);
	auto colors = QByteArray::fromHex("17212bff20305070");
	auto session = true;
	auto speed = 1;
	auto target = QWidget();
	target.resize(500, 300);
	target.setAttribute(Qt::WA_DontShowOnScreen);
	target.show();
	api.session = [&]() -> const void* { return session ? &target : nullptr; };
	api.navigate = [&](int) { return session; };
	api.palette = [&] { return colors; };
	api.apply = [&](const QByteArray &next) { colors = next; };
	api.slowdown = [&](int value) { speed = value; };
	const auto saved = Core::Design::Serialize(api.offsets, colors);
	auto parsed = QByteArray(8, 0);
	if (!Core::Design::Parse(api.offsets, saved, parsed) || parsed != colors) return 1;
	if (Core::Design::Parse(api.offsets, "windowBg: #000000;\nunknown: #ffffff;", parsed)
		|| parsed != colors) return 2;
	if (!Core::Design::Parse(api.offsets, "msgInBg: #123456;", parsed)
		|| parsed.toHex() != "17212bff123456ff") return 3;
	auto panel = Core::Design::Panel(&target, api);
	panel.setAttribute(Qt::WA_DontShowOnScreen);
	panel.show();
	const auto initial = QRect(5, 6, 70, 80);
	using Core::Design::ParseGeometry;
	if (ParseGeometry(QStringLiteral("_card->move(-2, 4);"), initial) != QRect(-2, 4, 70, 80)
		|| ParseGeometry(QStringLiteral("resize(10,20);"), initial) != QRect(5, 6, 10, 20)
		|| ParseGeometry(QStringLiteral("resize(1,2,3,4);"), initial).isValid()
		|| ParseGeometry(QStringLiteral("move(x,2);"), initial).isValid()
		|| ParseGeometry(QStringLiteral("resize(9000,20);"), initial).isValid()) return 10;
	auto child = QWidget(&target);
	child.setGeometry(initial);
	auto editor = Core::Design::GeometryEditor(&target, api.session);
	editor.selectWidget(&child);
	const auto input = editor.findChild<QLineEdit*>();
	input->textEdited(QStringLiteral("setGeometry(10, 20, 90, 100);"));
	if (child.geometry() != QRect(10, 20, 90, 100)) return 11;
	session = false;
	editor.poll();
	session = true;
	if (child.geometry() != initial || input->isEnabled()) return 12;
	app.processEvents();
	if (panel.findChild<QListWidget*>()->count() != 2) return 4;
	for (const auto box : panel.findChildren<QComboBox*>()) {
		if (box->count() == 4) box->setCurrentIndex(2);
	}
	if (speed != 4) return 5;
	if (argc == 2 && !panel.grab().save(QString::fromLocal8Bit(argv[1]))) return 6;
	for (const auto button : panel.findChildren<QPushButton*>()) {
		if (button->text().startsWith(QStringLiteral("Записать"))) button->click();
	}
	auto loop = QEventLoop();
	QTimer::singleShot(3800, &loop, &QEventLoop::quit);
	loop.exec();
	const auto position = panel.findChild<QSlider*>();
	if (!position->isVisible() || position->maximum() != 59) return 7;
	session = false;
	QTimer::singleShot(850, &loop, &QEventLoop::quit);
	loop.exec();
	if (position->isVisible()) return 8;
	panel.close();
	return speed == 1 ? 0 : 9;
}
