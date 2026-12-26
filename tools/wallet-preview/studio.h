struct Scene {
	QString name;
	void (*paint)(QPainter &, QRect, double, bool);
};

#include "scenes.inc"

class Canvas final : public QWidget {
public:
	int index = 0;
	double progress = 1.;
	bool light = false;

private:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		scenes[index].paint(p, rect(), progress, light);
	}
};

class Studio final : public QWidget {
public:
	Studio(const QString &liveFile, bool test = false) {
		setWindowTitle(u"Voxgram Design • Qt"_q);
		setStyleSheet(u"QWidget{background:#121923;color:#edf3fa;font:14px 'Segoe UI'}"
			"QPushButton,QComboBox,QLineEdit{background:#243244;border:1px solid #35445a;"
			"border-radius:7px;padding:7px} QPushButton:hover{background:#304764}"
			"QLabel#muted{color:#8da5bb;font-size:12px} QPushButton#play{background:#176fd0}"
			"QSlider::groove:horizontal{background:#324359;height:5px}"
			"QSlider::sub-page:horizontal{background:#369dfa}"
			"QSlider::handle:horizontal{background:white;width:12px;margin:-4px 0;border-radius:6px}"_q);
		const auto root = new QHBoxLayout(this);
		root->setContentsMargins(16, 16, 16, 16);
		root->setSpacing(18);
		const auto scroll = new QScrollArea();
		scroll->setFrameShape(QFrame::NoFrame);
		scroll->setWidgetResizable(true);
		scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		scroll->setWidget(_profile);
		_pages->addWidget(scroll);
		_pages->addWidget(_canvas);
		_pages->setMinimumWidth(infoMinimalWidth);
		root->addWidget(_pages, 1);
		const auto panel = new QWidget();
		panel->setFixedWidth(258);
		root->addWidget(panel);
		const auto layout = new QVBoxLayout(panel);
		layout->setContentsMargins(0, 0, 0, 0);
		layout->setSpacing(10);
		const auto caption = [&](QString label) {
			const auto text = new QLabel(label);
			text->setObjectName(u"muted"_q);
			layout->addWidget(text);
		};
		const auto heading = new QLabel(u"Voxgram Design"_q);
		heading->setStyleSheet(u"font:600 20px 'Segoe UI'"_q);
		layout->addWidget(heading);
		caption(liveFile.isEmpty() ? u"Автономный просмотр"_q : u"●  Обновление при сохранении"_q);
		_scene->addItem(u"Мой профиль"_q);
		for (const auto &scene : scenes) _scene->addItem(scene.name + u" · демо"_q);
		layout->addWidget(_scene);
		layout->addWidget(_theme);
		layout->addWidget(_wallet);
		_state->addItems({ u"Загрузка"_q, u"Без привязки"_q, u"Баланс"_q, u"Нет связи"_q });
		layout->addWidget(_state);
		caption(u"Демонстрационная сумма · наноVXC"_q);
		_amount->setValidator(new QRegularExpressionValidator(
			QRegularExpression(u"0|[1-9][0-9]{0,36}"_q), _amount));
		layout->addWidget(_amount);
		layout->addSpacing(10);
		caption(u"Анимация"_q);
		_motion->addItems({ u"Обновление баланса"_q, u"Появление карточки"_q });
		layout->addWidget(_motion);
		const auto row = new QHBoxLayout();
		const auto again = new QPushButton(u"Сначала"_q);
		_play->setObjectName(u"play"_q);
		row->addWidget(_play);
		row->addWidget(again);
		layout->addLayout(row);
		_scrub->setRange(0, 1000);
		layout->addWidget(_scrub);
		layout->addWidget(_clock);
		_rate->addItems({ u"0,25×"_q, u"0,5×"_q, u"1×"_q, u"2×"_q });
		layout->addWidget(_rate);
		layout->addWidget(_loop);
		layout->addStretch();
		const auto save = new QPushButton(u"Сохранить кадр PNG"_q);
		layout->addWidget(save);
		caption(u"Пробел — пауза   ·   ← → — шаг"_q);
		if (!test) {
			_prefs.reset(new QSettings(QSettings::IniFormat, QSettings::UserScope,
				u"Voxgram"_q, u"DesignPreview"_q));
		}
		restore();
		connect(_scene, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
		connect(_state, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
		connect(_motion, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
		connect(_wallet, &QCheckBox::toggled, this, [this] { refresh(); });
		connect(_theme, &QCheckBox::toggled, this, [this] { refresh(); });
		connect(_amount, &QLineEdit::textChanged, this, [this] { refresh(); });
		connect(_rate, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { speed(); });
		connect(_play, &QPushButton::clicked, this, [this] { playPause(); });
		connect(again, &QPushButton::clicked, this, [this] { refresh(); });
		connect(_scrub, &QSlider::valueChanged, this, [this](int value) {
			_time.seek(value / 1000.);
			frame();
		});
		connect(&_time, &QVariantAnimation::valueChanged, this, [this] { frame(); });
		connect(&_time, &QVariantAnimation::stateChanged, this, [this] { frame(); });
		connect(&_time, &QVariantAnimation::finished, this, [this] {
			if (_loop->isChecked()) _time.start();
		});
		connect(save, &QPushButton::clicked, this, [this] {
			if (_time.state() == QAbstractAnimation::Running) _time.pause();
			const auto file = QFileDialog::getSaveFileName(this, u"Кадр"_q, u"voxgram.png"_q, u"PNG (*.png)"_q);
			if (!file.isEmpty() && !snapshot().save(file)) _clock->setText(u"Ошибка сохранения"_q);
		});
		for (const auto key : { Qt::Key_Space, Qt::Key_Left, Qt::Key_Right }) {
			const auto shortcut = new QShortcut(QKeySequence(key), this);
			connect(shortcut, &QShortcut::activated, this, [=] {
				if (key == Qt::Key_Space) {
					playPause();
				} else {
					_scrub->setValue(_scrub->value() + (key == Qt::Key_Left ? -1 : 1)
						* std::max(1, qRound(1000000. / 60 / _time.length())));
				}
			});
		}
		if (!liveFile.isEmpty()) {
			Live::read(liveFile);
			const auto poll = new QTimer(this);
			connect(poll, &QTimer::timeout, this, [=] {
				if (Live::read(liveFile)) refresh();
			});
			poll->start(300);
		}
		speed();
		refresh();
	}

	~Studio() override {
		if (!_prefs) return;
		_prefs->setValue("geometry", saveGeometry());
		_prefs->setValue("scene", _scene->currentIndex());
		_prefs->setValue("rate", _rate->currentIndex());
		_prefs->setValue("state", _state->currentIndex());
		_prefs->setValue("motion", _motion->currentIndex());
		_prefs->setValue("amount", _amount->text());
		_prefs->setValue("light", _theme->isChecked());
		_prefs->setValue("loop", _loop->isChecked());
	}

	int check(const QString &file) {
		_time.seek(.5);
		if (_time.state() != QAbstractAnimation::Paused || std::abs(_time.value(1.) - .5) > .01) return 2;
		const auto first = snapshot();
		_time.seek(.9);
		if (first.toImage() == snapshot().toImage()) return 3;
		_profile->card()->toggle();
		_time.seek(.5);
		if (first.toImage() == snapshot().toImage()) return 4;
		_profile->card()->toggle();
		_motion->setCurrentIndex(1);
		_time.seek(.25);
		const auto small = _profile->height();
		_time.seek(.75);
		if (_profile->height() <= small) return 5;
		_scene->setCurrentIndex(1);
		_time.seek(.2);
		const auto early = snapshot();
		_time.seek(.8);
		if (early.toImage() == snapshot().toImage()) return 6;
		_scene->setCurrentIndex(0);
		_motion->setCurrentIndex(0);
		_time.seek(.85);
		return grab().save(file) ? 0 : 7;
	}

private:
	void restore() {
		resize(infoDesiredWidth + 308, 790);
		if (!_prefs) {
			_state->setCurrentIndex(2);
			_rate->setCurrentIndex(2);
			_amount->setText(u"1284500000000"_q);
			_wallet->setChecked(true);
			return;
		}
		restoreGeometry(_prefs->value("geometry").toByteArray());
		_scene->setCurrentIndex(std::clamp(_prefs->value("scene", 0).toInt(), 0, _scene->count() - 1));
		_state->setCurrentIndex(_prefs->value("state", 2).toInt());
		_motion->setCurrentIndex(_prefs->value("motion", 0).toInt());
		_rate->setCurrentIndex(_prefs->value("rate", 2).toInt());
		_amount->setText(_prefs->value("amount", "1284500000000").toString());
		_theme->setChecked(_prefs->value("light", false).toBool());
		_loop->setChecked(_prefs->value("loop", false).toBool());
		_wallet->setChecked(true);
	}

	void speed() {
		constexpr double rates[] = { .25, .5, 1., 2. };
		_time.speed(rates[std::clamp(_rate->currentIndex(), 0, 3)]);
	}

	void refresh() {
		const auto profile = _scene->currentIndex() == 0;
		const auto enabled = profile && _wallet->isChecked();
		_wallet->setEnabled(profile);
		_motion->setEnabled(enabled);
		_state->setEnabled(enabled);
		_amount->setEnabled(enabled && _state->currentIndex() == 2);
		_pages->setCurrentIndex(profile ? 0 : 1);
		_canvas->index = std::max(0, _scene->currentIndex() - 1);
		_canvas->light = _theme->isChecked();
		_profile->setLight(_canvas->light);
		_profile->setStyleSheet(_canvas->light
			? u"background:white;color:#182433"_q
			: u"background:#17212b;color:white"_q);
		_profile->card()->reload();
		_profile->setWallet(enabled);
		_profile->card()->setData(BalanceState(_state->currentIndex()),
			_amount->hasAcceptableInput() ? _amount->text() : u"0"_q);
		if (!profile) _time.play(640);
		frame();
	}

	void playPause() {
		if (_time.state() == QAbstractAnimation::Running) _time.pause();
		else if (_time.state() == QAbstractAnimation::Paused) _time.resume();
		else _time.start();
	}

	void frame() {
		const auto progress = _time.value(1.);
		const auto blocked = QSignalBlocker(_scrub);
		_scrub->setValue(qRound(progress * 1000));
		_clock->setText(u"%1 / %2 мс"_q.arg(qRound(progress * _time.length())).arg(_time.length()));
		_play->setText(_time.state() == QAbstractAnimation::Running ? u"Пауза"_q : u"Играть"_q);
		if (_pages->currentIndex() == 0) {
			_profile->reveal(_motion->currentIndex() ? progress : 1.);
		} else {
			_canvas->progress = progress;
			_canvas->update();
		}
	}

	QPixmap snapshot() {
		return _pages->currentIndex() ? _canvas->grab() : _profile->grab();
	}

	Profile * const _profile = new Profile();
	Timeline &_time = _profile->card()->timeline();
	Canvas * const _canvas = new Canvas();
	QStackedWidget * const _pages = new QStackedWidget();
	QComboBox * const _scene = new QComboBox();
	QComboBox * const _state = new QComboBox();
	QComboBox * const _motion = new QComboBox();
	QComboBox * const _rate = new QComboBox();
	QCheckBox * const _wallet = new QCheckBox(u"Карточка VXC"_q);
	QCheckBox * const _theme = new QCheckBox(u"Светлая тема"_q);
	QCheckBox * const _loop = new QCheckBox(u"По кругу"_q);
	QLineEdit * const _amount = new QLineEdit();
	QPushButton * const _play = new QPushButton();
	QSlider * const _scrub = new QSlider(Qt::Horizontal);
	QLabel * const _clock = new QLabel();
	std::unique_ptr<QSettings> _prefs;
};
