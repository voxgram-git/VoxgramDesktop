const auto title = QStringLiteral("Список чатов");

void paint(QPainter &p, QRect bounds, double progress, bool light) {
	const auto fg = light ? QColor("#172433") : QColor("#f0f5fc");
	const auto hint = light ? QColor("#71859b") : QColor("#90a5ba");
	p.fillRect(bounds, light ? Qt::white : QColor("#17212b"));
	const auto names = QStringList{ u"Избранное"_q, u"Voxgram Design"_q, u"VXC Wallet"_q };
	const auto messages = QStringList{ u"Черновик сообщения"_q, u"Новая версия профиля"_q, u"Зачислено 2,5 VXC"_q };
	const auto colors = QList<QColor>{ QColor("#2998e5"), QColor("#8364d6"), QColor("#2577cb") };
	p.setRenderHint(QPainter::Antialiasing);
	auto font = p.font();
	const auto text = [&](int x, int y, const QString &label, QColor color, int size, bool bold) {
		font.setPixelSize(size);
		font.setBold(bold);
		p.setPen(color);
		p.setFont(font);
		p.drawText(x, y, label);
	};
	text(18, 35, u"Чаты"_q, fg, 19, true);
	for (auto i = 0; i != names.size(); ++i) {
		const auto t = std::clamp(progress * 1.5 - i * .25, 0., 1.);
		p.save();
		p.setOpacity(t);
		p.translate(0, 52 + i * 72 + 18 * (1. - t) * (1. - t));
		p.setPen(Qt::NoPen);
		p.setBrush(colors[i]);
		p.drawEllipse(14, 10, 52, 52);
		text(33, 43, names[i].left(1), Qt::white, 18, true);
		text(80, 29, names[i], fg, 15, true);
		text(80, 51, messages[i], hint, 13, false);
		text(bounds.width() - 55, 29, u"12:30"_q, hint, 12, false);
		p.restore();
	}
}
