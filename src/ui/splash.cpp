#include "ui/splash.h"
#include "updater.h"

#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>


namespace
{

constexpr int WIDTH = 520;
constexpr int HEIGHT = 300;
constexpr qreal RADIUS = 14.0;
constexpr qreal TITLE_BASELINE = 186.0;
constexpr int MARGIN = 24;
const QColor ACCENT(0x38, 0xA5, 0x84);

QPixmap background()
{
	const qreal dpr = qApp->primaryScreen() ? qApp->primaryScreen()->devicePixelRatio() : 1.0;

	QPixmap pm(qRound(WIDTH * dpr), qRound(HEIGHT * dpr));
	pm.setDevicePixelRatio(dpr);
	pm.fill(Qt::transparent);

	QPainter p(&pm);
	p.setRenderHint(QPainter::Antialiasing);

	QPainterPath shape;
	shape.addRoundedRect(QRectF(0.5, 0.5, WIDTH - 1, HEIGHT - 1), RADIUS, RADIUS);

	QLinearGradient fill(0, 0, 0, HEIGHT);
	fill.setColorAt(0.0, QColor(0x26, 0x26, 0x26));
	fill.setColorAt(1.0, QColor(0x1A, 0x1A, 0x1A));

	p.fillPath(shape, fill);
	p.setPen(QPen(QColor(0x3A, 0x3A, 0x3A), 1));
	p.drawPath(shape);
	return pm;
}

}

ui::Splash* ui::Splash::s_instance = nullptr;

ui::Splash::Splash() : QSplashScreen(background())
{
	setAttribute(Qt::WA_TranslucentBackground);
	s_instance = this;
}

ui::Splash::~Splash()
{
	if (s_instance == this)
	{
		s_instance = nullptr;
	}
}

void ui::Splash::step(const QString& stage, int percent)
{
	if (!s_instance)
	{
		return;
	}
	s_instance->m_stage = stage;
	s_instance->m_percent = qBound(0, percent, 100);
	s_instance->repaint();
	QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
}

void ui::Splash::dismiss()
{
	if (s_instance)
	{
		s_instance->hide();
	}
}

void ui::Splash::drawContents(QPainter* p)
{
	p->setRenderHint(QPainter::Antialiasing);
	p->setRenderHint(QPainter::SmoothPixmapTransform);

	drawLogo(*p);
	drawTitle(*p);
	drawProgress(*p);
}

void ui::Splash::drawLogo(QPainter& p) const
{
	const QPixmap logo(QStringLiteral(":/resources/app.png"));

	if (!logo.isNull())
	{
		p.drawPixmap(QRectF(WIDTH / 2.0 - 40, 54, 80, 80).toRect(), logo);
	}
}

void ui::Splash::drawTitle(QPainter& p) const
{
	QFont title = font();
	title.setPointSizeF(26);
	title.setBold(true);

	p.setFont(title);

	const QFontMetricsF metrics(title);
	const QString pae = QStringLiteral("PAE"), ditor = QStringLiteral("ditor");
	const qreal x = (WIDTH - metrics.horizontalAdvance(pae + ditor)) / 2.0;

	p.setPen(ACCENT);
	p.drawText(QPointF(x, TITLE_BASELINE), pae);
	p.setPen(QColor(0xEE, 0xEE, 0xEE));
	p.drawText(QPointF(x + metrics.horizontalAdvance(pae), TITLE_BASELINE), ditor);

	QFont small = font();
	small.setPointSizeF(9);
	p.setFont(small);
	p.setPen(QColor(0x80, 0x80, 0x80));

	p.drawText(QRectF(
		0,
		TITLE_BASELINE + 8, WIDTH, 20),
		Qt::AlignHCenter | Qt::AlignTop,
		QStringLiteral("v%1").arg(Updater::currentVersion())
	);
}

void ui::Splash::drawProgress(QPainter& p) const
{
	const QRectF status(MARGIN, HEIGHT - 46, WIDTH - 2 * MARGIN, 18);
	p.setPen(QColor(0xA8, 0xA8, 0xA8));
	p.drawText(status, Qt::AlignLeft | Qt::AlignVCenter, m_stage);
	p.drawText(status, Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("%1%").arg(m_percent));

	const QRectF track(MARGIN, HEIGHT - 22, WIDTH - 2 * MARGIN, 4);
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(0x33, 0x33, 0x33));
	p.drawRoundedRect(track, 2, 2);

	if (m_percent > 0)
	{
		p.setBrush(ACCENT);
		p.drawRoundedRect(QRectF(track.left(), track.top(), track.width() * m_percent / 100.0, track.height()), 2, 2);
	}
}