#include "app/Translator.h"

#include <QCoreApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QQmlEngine>

#include "app/Settings.h"

Translator::Translator(QObject *parent)
    : QObject(parent)
{
    connect(Settings::instance(), &Settings::languageChanged, this, &Translator::apply);
}

void Translator::apply()
{
    QCoreApplication::removeTranslator(&m_app);
    QCoreApplication::removeTranslator(&m_qt);

    const QString lang = Settings::instance()->effectiveLanguage();
    QLocale::setDefault(QLocale(lang));

    if (m_app.load(QStringLiteral(":/i18n/flashprint_%1.qm").arg(lang)))
        QCoreApplication::installTranslator(&m_app);
    // Qt's own strings (file dialog buttons and so on).
    if (m_qt.load(QStringLiteral("qtbase_%1").arg(lang), QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QCoreApplication::installTranslator(&m_qt);

    if (m_engine)
        m_engine->retranslate();
    emit languageApplied();
}
