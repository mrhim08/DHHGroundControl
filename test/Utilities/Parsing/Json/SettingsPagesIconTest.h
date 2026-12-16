#pragma once

#include "UnitTest.h"

/// Every "qrc:" icon referenced by SettingsPages.json must exist in the compiled resources.
/// A missing icon is silent at build time and only shows as a blank entry in the settings menu.
class SettingsPagesIconTest : public UnitTest
{
    Q_OBJECT

private slots:
    void _everyQrcIconExists_test();
};
