#pragma once

#include <QString>

namespace SampSkins
{
	constexpr int kLastStandard = 311;

	QString model(int id);
	bool exists(int id);
}