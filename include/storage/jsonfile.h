#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>


namespace jsonfile
{

QJsonObject read(const QString& path, bool* ok = nullptr);
bool write(const QString& path, const QJsonObject& object);

}