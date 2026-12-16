#include "SettingsPagesIconTest.h"

#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonValue>

namespace {

void collectIcons(const QJsonValue& value, QStringList& icons)
{
    if (value.isObject()) {
        const QJsonObject object = value.toObject();
        for (auto it = object.begin(); it != object.end(); ++it) {
            if (it.key() == QLatin1String("icon") && it.value().isString()) {
                icons.append(it.value().toString());
            } else {
                collectIcons(it.value(), icons);
            }
        }
    } else if (value.isArray()) {
        const QJsonArray array = value.toArray();
        for (const QJsonValue& element : array) {
            collectIcons(element, icons);
        }
    }
}

}  // namespace

void SettingsPagesIconTest::_everyQrcIconExists_test()
{
    // SettingsPages.json is not a compiled resource (the Python QML generator reads it at configure time),
    // so read it from the source tree; only the icons it points at must exist in resources.
    // QT_TESTCASE_SOURCEDIR is the repository root, defined for the whole test target by Qt's CMake test support.
    const QStringList settingsPagesFiles{
        QStringLiteral(QT_TESTCASE_SOURCEDIR) + QStringLiteral("/src/AppSettings/pages/SettingsPages.json")};
    QVERIFY2(QFile::exists(settingsPagesFiles.first()), qPrintable(settingsPagesFiles.first()));

    QStringList missing;
    int iconsChecked = 0;
    for (const QString& jsonPath : std::as_const(settingsPagesFiles)) {
        QFile file(jsonPath);
        QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(jsonPath));
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        QVERIFY2(!doc.isNull(), qPrintable(jsonPath));

        QStringList icons;
        collectIcons(doc.object(), icons);
        for (const QString& icon : std::as_const(icons)) {
            if (!icon.startsWith(QLatin1String("qrc:/"))) {
                continue;
            }
            ++iconsChecked;
            // "qrc:/a/b.svg" -> ":/a/b.svg"
            const QString resourcePath = icon.mid(3);
            if (!QFile::exists(resourcePath)) {
                missing.append(QStringLiteral("%1 -> %2").arg(jsonPath, icon));
            }
        }
    }

    QVERIFY2(iconsChecked > 0, "No qrc: icons found in SettingsPages.json - JSON walk is broken");
    QVERIFY2(missing.isEmpty(),
             qPrintable(QStringLiteral("Icons missing from resources:\n  %1").arg(missing.join(QStringLiteral("\n  ")))));
}

UT_REGISTER_TEST(SettingsPagesIconTest, TestLabel::Unit, TestLabel::Utilities)
