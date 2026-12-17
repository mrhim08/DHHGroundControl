#pragma once

#include <QtCore/QString>
#include <QtCore/QTemporaryDir>

#include <memory>

#include "UnitTest.h"

class QSettings;

class PlainSettingsBackendTest : public UnitTest
{
    Q_OBJECT

private slots:
    void init() override;
    void cleanup() override;

    void _writeReadRemoveRoundTrip();
    void _missingKeyIsNotFound();
    void _usesAiGroupOfTheSettingsFile();
    void _reportsSettingsFileStore();

private:
    QTemporaryDir _dir;
    QString _iniPath;
    std::unique_ptr<QSettings> _settings;
};
