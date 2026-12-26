#pragma once

#include <QtCore/QFile>
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtGui/QCursor>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <functional>
#include <utility>

namespace Core::Design {

inline QRect ParseGeometry(const QString &line, QRect base) {
	static const auto pattern = QRegularExpression(QStringLiteral(
		R"(^\s*(?:\w+\s*(?:->|\.)\s*)?(move|resize|setGeometry)\s*\(\s*(-?\d{1,5})\s*,\s*(-?\d{1,5})\s*(?:,\s*(\d{1,5})\s*,\s*(\d{1,5})\s*)?\)\s*;?\s*(?://.*)?$)"));
	const auto match = pattern.match(line);
	const auto action = match.captured(1);
	if (!match.hasMatch()
		|| (action == QStringLiteral("setGeometry")) != (match.capturedStart(4) >= 0)) {
		return {};
	}
	const auto x = match.captured(2).toInt();
	const auto y = match.captured(3).toInt();
	if (action == QStringLiteral("move")) {
		base.moveTo(x, y);
	} else if (action == QStringLiteral("resize")) {
		base.setSize(QSize(x, y));
	} else {
		base = QRect(x, y, match.captured(4).toInt(), match.captured(5).toInt());
	}
	return (base.isValid() && base.width() <= 8192 && base.height() <= 8192)
		? base : QRect();
}

class GeometryEditor final : public QWidget {
public:
	GeometryEditor(QWidget *root, std::function<const void*()> session)
	: _root(root)
	, _session(std::move(session)) {
		const auto layout = new QVBoxLayout(this);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->addWidget(_hint);
		layout->addWidget(_code);
		const auto buttons = new QHBoxLayout();
		const auto up = new QPushButton(QStringLiteral("Родитель"));
		const auto file = new QPushButton(QStringLiteral("Строка C++…"));
		const auto reset = new QPushButton(QStringLiteral("Вернуть"));
		for (const auto button : { up, file, reset }) buttons->addWidget(button);
		layout->addLayout(buttons);
		connect(up, &QPushButton::clicked, this, [this] {
			if (_target) selectWidget(_target->parentWidget());
		});
		connect(reset, &QPushButton::clicked, this, [this] { restore(); });
		connect(file, &QPushButton::clicked, this, [this] { watch(); });
		connect(_code, &QLineEdit::textEdited, this, [this](const QString &line) {
			_path.clear();
			apply(line);
		});
		restore();
	}

	void selectUnderCursor() {
		if (_root) selectWidget(_root->childAt(_root->mapFromGlobal(QCursor::pos())));
	}

	void selectWidget(QWidget *widget) {
		const auto session = _session();
		if (!session || !widget || widget == _root || widget->window() != _root) return;
		restore();
		_owner = session;
		_target = widget;
		_original = widget->geometry();
		_last = _original;
		_code->setEnabled(true);
		_code->setText(QStringLiteral("setGeometry(%1, %2, %3, %4);")
			.arg(_original.x()).arg(_original.y()).arg(_original.width()).arg(_original.height()));
		describe();
	}

	void restore() {
		const auto widget = _target;
		_target.clear();
		_owner = nullptr;
		_path.clear();
		_code->clear();
		_code->setEnabled(false);
		_hint->setText(QStringLiteral("Наведите на элемент · Ctrl + Alt + Shift + G"));
		if (widget && widget->window() == _root && widget->geometry() == _last
			&& _last != _original) {
			widget->setGeometry(_original);
		}
	}

	void poll() {
		if (!_owner) return;
		if (!_target || _session() != _owner || _target->window() != _root) {
			restore();
			return;
		}
		if (_path.isEmpty()) return;
		auto file = QFile(_path);
		if (!file.open(QIODevice::ReadOnly) || file.size() > 4194304) {
			_hint->setText(QStringLiteral("Файл недоступен или больше 4 МБ"));
			_previous.clear();
			return;
		}
		const auto line = QString::fromUtf8(file.readAll().split('\n').value(_row)).trimmed();
		if (line.isEmpty() || line == _previous) {
			if (line.isEmpty()) {
				_previous.clear();
				_hint->setText(QStringLiteral("Строка пуста или отсутствует"));
			}
			return;
		}
		_previous = line;
		_code->setText(line.left(512));
		apply(line);
	}

private:
	void watch() {
		if (!_target) return;
		const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Исходник"),
			QString(), QStringLiteral("C++ (*.cpp *.h *.hpp *.cc)"));
		if (path.isEmpty()) return;
		auto ok = false;
		const auto row = QInputDialog::getInt(this, QStringLiteral("C++"),
			QStringLiteral("Номер строки с вызовом"), 1, 1, 1000000, 1, &ok);
		if (!ok || !_target) return;
		_path = path;
		_row = row - 1;
		_previous.clear();
		poll();
	}

	void apply(const QString &line) {
		if (!_target || _session() != _owner || _target->window() != _root) return;
		const auto rect = ParseGeometry(line, _original);
		if (!rect.isValid()) {
			_hint->setText(QStringLiteral("Нужен move, resize или setGeometry с числами"));
			return;
		}
		_target->setGeometry(rect);
		if (!_target) return;
		_last = _target->geometry();
		describe();
	}

	void describe() {
		_hint->setText(QStringLiteral("%1 · %2,%3 · %4×%5%6")
			.arg(QString::fromLatin1(_target->metaObject()->className()))
			.arg(_last.x()).arg(_last.y()).arg(_last.width()).arg(_last.height())
			.arg(_path.isEmpty() ? QString() : QStringLiteral(" · L%1").arg(_row + 1)));
	}

	QPointer<QWidget> _root;
	std::function<const void*()> _session;
	QPointer<QWidget> _target;
	const void *_owner = nullptr;
	QRect _original;
	QRect _last;
	QLabel *_hint = new QLabel();
	QLineEdit *_code = new QLineEdit();
	QString _path;
	QString _previous;
	int _row = 0;
};

}
