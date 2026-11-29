#pragma once

#include <QObject>
#include <QTranslator>

class QQmlEngine;

// Loads the UI language chosen in Settings (or the system one) and swaps it
// at runtime, re-translating QML and widgets in place.
class Translator : public QObject
{
    Q_OBJECT
public:
    explicit Translator(QObject *parent = nullptr);

    void setEngine(QQmlEngine *engine) { m_engine = engine; }
    void apply();

signals:
    void languageApplied();

private:
    QTranslator m_app;
    QTranslator m_qt;
    QQmlEngine *m_engine = nullptr;
};
