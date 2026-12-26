#include "metrics.inc"

class Profile final : public QWidget {
public:
	Profile() {
		setWallet(true);
	}

	WalletCard *card() const {
		return _card;
	}

	void setWallet(bool enabled) {
		_enabled = enabled;
		reveal(1.);
	}

	void reveal(double progress) {
		_visibleHeight = _enabled ? qRound(_card->height() * progress) : 0;
		_card->setVisible(_visibleHeight > 0);
		_card->setMask(QRegion(0, 0, width(), _visibleHeight));
		setFixedHeight(detailsTop() + 354);
		update();
	}

	void setLight(bool light) {
		_light = light;
		update();
	}

private:
	int detailsTop() const {
		return headerHeight + _visibleHeight;
	}

	void resizeEvent(QResizeEvent *) override {
		_card->setGeometry(0, headerHeight, width(), _card->height());
		_card->setMask(QRegion(0, 0, width(), _visibleHeight));
	}

	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		p.setRenderHint(QPainter::Antialiasing);
		const auto fg = QColor(_light ? "#171717" : "#f5f5f5");
		const auto hint = QColor(_light ? "#828b93" : "#8295a8");
		const auto link = QColor(_light ? "#168acd" : "#64b5ef");
		const auto divider = QColor(_light ? "#edf0f2" : "#101921");
		const auto bg = QColor(_light ? "#ffffff" : "#17212b");
		p.fillRect(rect(), bg);
		const auto text = [&](QString value, int x, int y, int size,
				QColor color, bool bold = false, bool center = false) {
			auto f = font();
			f.setPixelSize(size);
			f.setWeight(bold ? QFont::DemiBold : QFont::Normal);
			p.setFont(f);
			p.setPen(color);
			p.drawText(QRect(x, y, width() - 2 * x, size + 5),
				Qt::AlignVCenter | (center ? Qt::AlignHCenter : Qt::AlignLeft),
				value);
		};
		const auto icon = [&](QString name, int cx, int cy, QColor ink) {
			auto image = QImage(u":/"_q + name + u".png"_q)
				.convertToFormat(QImage::Format_ARGB32);
			for (auto y = 0; y < image.height(); ++y) {
				auto row = reinterpret_cast<QRgb*>(image.scanLine(y));
				for (auto x = 0; x < image.width(); ++x) {
					ink.setAlpha(qRed(row[x]));
					row[x] = ink.rgba();
				}
			}
			p.drawImage(cx - image.width() / 2, cy - image.height() / 2, image);
		};
		icon(u"edit"_q, width() - 68, 28, hint);
		icon(u"info_close"_q, width() - 25, 28, hint);
		const auto photo = QRect((width() - infoProfileTopBarPhotoSize) / 2,
			infoProfileTopBarPhotoTop, infoProfileTopBarPhotoSize, infoProfileTopBarPhotoSize);
		auto gradient = QLinearGradient(photo.topLeft(), photo.bottomLeft());
		gradient.setColorAt(0., QColor(255, 176, 112));
		gradient.setColorAt(1., QColor(223, 87, 100));
		p.setPen(Qt::NoPen);
		p.setBrush(gradient);
		p.drawEllipse(photo);
		text(u"АК"_q, 0, photo.center().y() - 16, 28, Qt::white, true, true);
		text(u"Алексей Крылов"_q, 0, infoProfileTopBarTitleTop, 17, fg, true, true);
		text(u"в сети"_q, 0, infoProfileTopBarStatusTop, 13, link, false, true);

		auto top = detailsTop() + infoProfileSkip;
		const auto detail = [&](QString value, QString label, QColor color) {
			text(value, 23, top + 8, 14, color);
			text(label, 23, top + 28, 13, hint);
			top += 53;
		};
		detail(u"+7 000 000 00 00"_q, u"Мобильный телефон"_q, fg);
		detail(u"Создаю Voxgram"_q, u"О себе"_q, fg);
		icon(u"qr_code"_q, width() - 34, top + 25, link);
		detail(u"@alexey"_q, u"Имя пользователя"_q, link);
		const auto separator = [&] {
			top += infoProfileSkip;
			p.fillRect(0, top, width(), 10, divider);
			top += 10 + infoProfileSkip;
		};
		separator();
		const auto row = [&](QString name, QString label, QString count) {
			icon(name, 36, top + 19, hint);
			text(label, 79, top + 9, 14, fg);
			p.setPen(link);
			p.drawText(QRect(width() - 65, top, 42, 38), Qt::AlignRight | Qt::AlignVCenter, count);
			top += 38;
		};
		row(u"gift_premium"_q, u"Подарки"_q, u"3"_q);
		row(u"info_stories_archive"_q, u"Архив историй"_q, u"12"_q);
		separator();
		text(u"Здесь будут ваши истории"_q, 0, top + 16, 14, hint, false, true);
	}

	WalletCard * const _card = new WalletCard(this);
	bool _enabled = true;
	int _visibleHeight = 0;
	bool _light = false;
};

int CaptureProfile(const QString &file) {
	auto profile = Profile();
	profile.resize(infoDesiredWidth, profile.height());
	auto image = QImage(2 * infoDesiredWidth + 48, profile.height() + 66,
		QImage::Format_ARGB32_Premultiplied);
	image.fill(QColor(35, 46, 58));
	auto painter = QPainter(&image);
	painter.setPen(Qt::white);
	for (auto i = 0; i != 2; ++i) {
		const auto x = 16 + i * (infoDesiredWidth + 16);
		painter.drawText(QRect(x, 0, infoDesiredWidth, 48), Qt::AlignCenter,
			i ? u"С карточкой VXC"_q : u"Без карточки"_q);
		profile.setWallet(i != 0);
		profile.card()->finishAnimation();
		auto clip = QPainterPath();
		clip.addRoundedRect(QRectF(x, 48, profile.width(), profile.height()), 13, 13);
		painter.setClipPath(clip);
		profile.render(&painter, QPoint(x, 48));
		painter.setClipping(false);
	}
	painter.end();
	return image.save(file) ? 0 : 1;
}
