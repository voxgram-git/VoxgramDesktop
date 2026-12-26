namespace Live {

QVector<int> values = {
#include "defaults.inc"
};

int number(int index) {
	return values.at(index);
}

bool read(const QString &path) {
	auto file = QFile(path);
	if (!file.open(QIODevice::ReadOnly)) return false;
	const auto array = QJsonDocument::fromJson(file.readAll()).array();
	if (array.size() != values.size()) return false;
	auto next = QVector<int>();
	for (const auto value : array) {
		const auto n = value.toInt(-1);
		if (n < 0 || n > 100000) return false;
		next.push_back(n);
	}
	if (values == next) return false;
	values = next;
	return true;
}

}

class Timeline : public QVariantAnimation {
public:
	Timeline() {
		setStartValue(0.);
		setEndValue(1.);
	}

	double value(double fallback) const {
		return state() == Stopped ? fallback : currentValue().toDouble();
	}

	void play(int milliseconds) {
		stop();
		_length = std::max(1, milliseconds);
		setDuration(std::max(1, int(_length / _speed)));
		start();
	}

	void seek(double progress) {
		if (state() == Stopped) start();
		if (state() == Running) pause();
		setCurrentTime(qRound(duration() * progress));
	}

	void speed(double rate) {
		const auto progress = value(1.);
		_speed = rate;
		setDuration(std::max(1, int(_length / rate)));
		if (state() != Stopped) setCurrentTime(qRound(duration() * progress));
	}

	int length() const {
		return _length;
	}

private:
	double _speed = 1.;
	int _length = 320;
};
