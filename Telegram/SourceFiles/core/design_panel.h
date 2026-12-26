#pragma once

#include "design_geometry.h"

#include <QtCore/QFile>
#include <QtCore/QVector>
#include <QtCore/QMap>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QTimer>
#include <QtGui/QCloseEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QColorDialog>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QVBoxLayout>
#include <functional>
#include <utility>

namespace Core::Design {

struct Bindings {
	std::function<bool(int)> navigate;
	std::function<const void*()> session;
	std::function<void(int)> slowdown;
	std::function<QByteArray()> palette;
	std::function<void(const QByteArray &)> apply;
	int originalSpeed = 1;
	QMap<QString, int> offsets;
};

inline QColor ReadColor(const QByteArray &bytes, int offset) {
	const auto data = reinterpret_cast<const unsigned char*>(bytes.constData() + offset);
	return QColor(data[0], data[1], data[2], data[3]);
}

inline void WriteColor(QByteArray &bytes, int offset, QColor color) {
	bytes[offset] = char(color.red());
	bytes[offset + 1] = char(color.green());
	bytes[offset + 2] = char(color.blue());
	bytes[offset + 3] = char(color.alpha());
}

inline QByteArray Serialize(const QMap<QString, int> &offsets, const QByteArray &bytes) {
	auto result = QByteArray();
	for (auto i = offsets.cbegin(); i != offsets.cend(); ++i) {
		result += i.key().toUtf8() + ": #" + bytes.mid(i.value(), 4).toHex() + ";\n";
	}
	return result;
}

inline bool Parse(const QMap<QString, int> &offsets, const QByteArray &input, QByteArray &bytes) {
	static const auto pattern = QRegularExpression(
		QStringLiteral("^([a-zA-Z0-9_]+)\\s*:\\s*#([0-9a-fA-F]{6}(?:[0-9a-fA-F]{2})?)\\s*;$"));
	auto next = bytes;
	auto count = 0;
	for (const auto &raw : input.split('\n')) {
		const auto line = QString::fromUtf8(raw).section(QStringLiteral("//"), 0, 0).trimmed();
		if (line.isEmpty()) continue;
		const auto match = pattern.match(line);
		const auto offset = offsets.value(match.captured(1), -1);
		if (!match.hasMatch() || offset < 0 || offset + 4 > next.size()) return false;
		auto rgba = QByteArray::fromHex(match.captured(2).toLatin1());
		if (rgba.size() == 3) rgba.append(char(255));
		next.replace(offset, 4, rgba);
		++count;
	}
	if (!count) return false;
	bytes = next;
	return true;
}

class Panel : public QWidget {
public:
	Panel(QWidget *parent, Bindings api)
	: QWidget(parent, Qt::Tool)
	, _api(std::move(api)) {
		setWindowTitle(QStringLiteral("Voxgram Design · Desktop"));
		resize(344, 650);
		setStyleSheet(QStringLiteral(
			"QWidget{background:#151d28;color:#f0f5fc;font-size:13px;}"
			"QComboBox,QLineEdit,QPushButton,QListWidget{padding:6px;border:1px solid #354354;"
			"border-radius:6px;background:#202c3b} QPushButton:hover{background:#305378}"
			"QListWidget::item{padding:3px} QListWidget::item:selected{background:#1766aa}"));
		const auto layout = new QVBoxLayout(this);
		layout->setSpacing(8);
		const auto title = new QLabel(QStringLiteral("Voxgram Design"));
		title->setStyleSheet(QStringLiteral("font-size:20px;font-weight:600"));
		layout->addWidget(title);
		layout->addWidget(new QLabel(QStringLiteral("Реальный аккаунт · действия выполняются")));
		const auto nav = new QComboBox();
		nav->addItems({
			QStringLiteral("Мой профиль"), QStringLiteral("Избранное"),
			QStringLiteral("Настройки"), QStringLiteral("Изменить профиль"),
			QStringLiteral("Настройки чатов"), QStringLiteral("Уведомления"),
			QStringLiteral("Конфиденциальность"), QStringLiteral("Папки"),
			QStringLiteral("Звонки"), QStringLiteral("Продвинутые настройки")
		});
		const auto open = new QPushButton(QStringLiteral("Открыть"));
		const auto routes = new QHBoxLayout();
		routes->addWidget(nav, 1);
		routes->addWidget(open);
		layout->addLayout(routes);
		connect(open, &QPushButton::clicked, this, [this, nav] {
			if (!_api.navigate(nav->currentIndex())) {
				_status->setText(QStringLiteral("Войдите в аккаунт и разблокируйте клиент."));
			}
		});
		_speed->addItems({ QStringLiteral("Анимации · 1×"), QStringLiteral("0,5×"),
			QStringLiteral("0,25×"), QStringLiteral("0,1×") });
		layout->addWidget(_speed);
		_geometry = new GeometryEditor(parent, _api.session);
		layout->addWidget(_geometry);
		const auto record = new QPushButton(QStringLiteral("Записать окно · 3 с в памяти"));
		const auto discard = new QPushButton(QStringLiteral("Очистить"));
		const auto recording = new QHBoxLayout();
		recording->addWidget(record, 1);
		recording->addWidget(discard);
		layout->addLayout(recording);
		layout->addWidget(_frame);
		layout->addWidget(_position);
		_frame->setAlignment(Qt::AlignCenter);
		clearFrames();
		connect(record, &QPushButton::clicked, this, [this] {
			clearFrames();
			_session = _api.session();
			if (!_session) {
				_status->setText(QStringLiteral("Сначала разблокируйте клиент."));
				return;
			}
			_status->setText(QStringLiteral("Запись окна. Выполните переход в Desktop."));
			_recorder.start(50);
		});
		connect(discard, &QPushButton::clicked, this, [this] { clearFrames(); });
		connect(&_recorder, &QTimer::timeout, this, [this] { capture(); });
		connect(_position, &QSlider::valueChanged, this, [this](int index) {
			if (index >= 0 && index < _frames.size()) displayFrame(index);
		});
		connect(_speed, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index) {
			constexpr int multipliers[] = { 1, 2, 4, 10 };
			if (index >= 0 && index < 4) _api.slowdown(multipliers[index]);
		});
		const auto filter = new QLineEdit();
		filter->setPlaceholderText(QStringLiteral("Найти цвет · windowBg, msgInBg…"));
		layout->addWidget(filter);
		layout->addWidget(_list, 1);
		connect(filter, &QLineEdit::textChanged, this, [this](const QString &text) {
			for (auto i = 0; i != _list->count(); ++i) {
				const auto item = _list->item(i);
				item->setHidden(!item->text().contains(text, Qt::CaseInsensitive));
			}
		});
		connect(_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
			edit(item);
		});
		const auto actions = new QHBoxLayout();
		const auto change = new QPushButton(QStringLiteral("Цвет…"));
		const auto reset = new QPushButton(QStringLiteral("Сброс"));
		const auto save = new QPushButton(QStringLiteral("Экспорт"));
		const auto load = new QPushButton(QStringLiteral("Файл…"));
		for (const auto button : { change, reset, save, load }) actions->addWidget(button);
		layout->addLayout(actions);
		connect(change, &QPushButton::clicked, this, [this] { edit(_list->currentItem()); });
		connect(reset, &QPushButton::clicked, this, [this] { restore(); });
		connect(save, &QPushButton::clicked, this, [this] { exportPalette(); });
		connect(load, &QPushButton::clicked, this, [this] {
			const auto file = QFileDialog::getOpenFileName(this, QStringLiteral("Палитра Voxgram"),
				QString(), QStringLiteral("Palette (*.tdesktop-palette)"));
			if (file.isEmpty()) return;
			_path = file;
			_previous.clear();
			reloadFile();
		});
		_status->setWordWrap(true);
		layout->addWidget(_status);
		layout->addWidget(new QLabel(QStringLiteral("Ctrl + Alt + Shift + D · закрыть и сбросить")));
		connect(&_poll, &QTimer::timeout, this, [this] {
			_geometry->poll();
			if (_session && _api.session() != _session) clearFrames();
			if (_api.palette() != _current) {
				_path.clear();
				syncPalette();
			}
			if (!_path.isEmpty()) reloadFile();
		});
	}

	void pickWidget() {
		if (isVisible()) _geometry->selectUnderCursor();
	}

protected:
	void showEvent(QShowEvent *event) override {
		QWidget::showEvent(event);
		syncPalette();
		_poll.start(600);
	}

	void closeEvent(QCloseEvent *event) override {
		_poll.stop();
		_geometry->restore();
		clearFrames();
		restore();
		_speed->setCurrentIndex(0);
		_api.slowdown(_api.originalSpeed);
		QWidget::closeEvent(event);
	}

private:
	GeometryEditor *_geometry = nullptr;

	void clearFrames() {
		_recorder.stop();
		_frames.clear();
		_frame->clear();
		_frame->hide();
		_position->hide();
		_session = nullptr;
		_status->clear();
	}

	void displayFrame(int index) {
		_frame->setPixmap(QPixmap::fromImage(_frames.at(index)).scaled(
			280, 180, Qt::KeepAspectRatio, Qt::SmoothTransformation));
		_status->setText(QStringLiteral("Кадр %1 / %2").arg(index + 1).arg(_frames.size()));
	}

	void capture() {
		const auto target = parentWidget();
		if (!target || !_session || _session != _api.session()
			|| !target->isVisible() || target->isMinimized() || target->size().isEmpty()) {
			clearFrames();
			return;
		}
		const auto size = target->size().scaled(640, 400, Qt::KeepAspectRatio);
		auto image = QImage(size, QImage::Format_RGB32);
		image.fill(Qt::black);
		auto painter = QPainter(&image);
		painter.scale(double(size.width()) / target->width(), double(size.height()) / target->height());
		target->render(&painter);
		painter.end();
		_frames.push_back(std::move(image));
		if (_frames.size() < 60) return;
		_recorder.stop();
		_position->setRange(0, int(_frames.size()) - 1);
		_position->setValue(0);
		displayFrame(0);
		_frame->show();
		_position->show();
	}

	void syncPalette() {
		_base = _current = _api.palette();
		if (!_list->count()) {
			for (auto i = _api.offsets.cbegin(); i != _api.offsets.cend(); ++i) {
				if (i.value() < 0 || i.value() + 4 > _base.size()) continue;
				const auto item = new QListWidgetItem(_list);
				item->setData(Qt::UserRole, i.key());
			}
		}
		refresh();
		_status->setText(QStringLiteral("Двойной клик по цвету меняет интерфейс."));
	}

	void refresh() {
		for (auto i = 0; i != _list->count(); ++i) {
			const auto item = _list->item(i);
			const auto key = item->data(Qt::UserRole).toString();
			const auto offset = _api.offsets.value(key);
			auto icon = QPixmap(18, 18);
			icon.fill(ReadColor(_current, offset));
			item->setIcon(QIcon(icon));
			item->setText(key + QStringLiteral("  #") + QString::fromLatin1(_current.mid(offset, 4).toHex()));
		}
	}

	void updateColors(QByteArray next) {
		if (_current == next) return;
		_current = std::move(next);
		_api.apply(_current);
		refresh();
	}

	void restore() {
		_path.clear();
		if (_api.palette() == _current) updateColors(_base);
		else syncPalette();
		_status->setText(QStringLiteral("Временные изменения сброшены."));
	}

	void edit(QListWidgetItem *item) {
		if (!item) return;
		_path.clear();
		const auto offset = _api.offsets.value(item->data(Qt::UserRole).toString());
		const auto previous = _current;
		auto dialog = QColorDialog(ReadColor(_current, offset), this);
		dialog.setOptions(QColorDialog::ShowAlphaChannel | QColorDialog::DontUseNativeDialog);
		connect(&dialog, &QColorDialog::currentColorChanged, this, [this, offset](QColor color) {
			auto next = _current;
			WriteColor(next, offset, color);
			updateColors(std::move(next));
		});
		if (dialog.exec() != QDialog::Accepted && isVisible()) updateColors(previous);
		_status->setText(QStringLiteral("Экспортируйте палитру, чтобы сохранить правки."));
	}

	void exportPalette() {
		const auto path = QFileDialog::getSaveFileName(this, QStringLiteral("Сохранить палитру"),
			QStringLiteral("voxgram.tdesktop-palette"), QStringLiteral("Palette (*.tdesktop-palette)"));
		if (path.isEmpty()) return;
		auto file = QSaveFile(path);
		const auto bytes = Serialize(_api.offsets, _current);
		if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
			_status->setText(QStringLiteral("Не удалось записать файл."));
			return;
		}
		_path = path;
		_previous = bytes;
		_status->setText(QStringLiteral("Палитра сохранена. Слежу за изменениями файла."));
	}

	void reloadFile() {
		auto file = QFile(_path);
		if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024) {
			_status->setText(QStringLiteral("Файл недоступен или больше 1 МБ."));
			return;
		}
		const auto bytes = file.readAll();
		if (bytes == _previous && !bytes.isEmpty()) return;
		auto next = _base;
		if (!Parse(_api.offsets, bytes, next)) {
			_status->setText(QStringLiteral("Проверьте имена и формат цветов #RRGGBB или #RRGGBBAA."));
			return;
		}
		_previous = bytes;
		updateColors(std::move(next));
		_status->setText(QStringLiteral("Палитра обновлена из файла."));
	}

	const Bindings _api;
	QByteArray _base;
	QByteArray _current;
	QByteArray _previous;
	QString _path;
	QTimer _poll;
	QTimer _recorder;
	const void *_session = nullptr;
	QVector<QImage> _frames;
	QLabel * const _frame = new QLabel();
	QSlider * const _position = new QSlider(Qt::Horizontal);
	QListWidget * const _list = new QListWidget();
	QLabel * const _status = new QLabel();
	QComboBox * const _speed = new QComboBox();
};

}
