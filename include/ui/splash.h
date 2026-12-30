#pragma once

#include <QSplashScreen>


namespace ui
{

class Splash : public QSplashScreen
{
public:
	Splash();
	~Splash() override;

	static void step(const QString& stage, int percent);
	static void dismiss();

protected:
	void drawContents(QPainter* painter) override;

private:
	void drawLogo(QPainter& p) const;
	void drawTitle(QPainter& p) const;
	void drawProgress(QPainter& p) const;

	static Splash* s_instance;
	QString m_stage;
	int m_percent = 0;
};

}