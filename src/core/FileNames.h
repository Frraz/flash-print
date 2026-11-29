#pragma once

#include <QDateTime>
#include <QString>

namespace fp {

inline constexpr auto kDefaultFileNamePattern = "FlashPrint {date} {time}";

// Expands a file name pattern. Tokens: {date} yyyy-MM-dd, {time} HH-mm-ss,
// {n} running number. Characters that are invalid in file names are replaced.
inline QString fileNameFromPattern(QString pattern, const QDateTime &when = QDateTime::currentDateTime(),
                                   int number = 1)
{
    if (pattern.trimmed().isEmpty())
        pattern = QString::fromLatin1(kDefaultFileNamePattern);
    pattern.replace(QLatin1String("{date}"), when.toString(QStringLiteral("yyyy-MM-dd")));
    pattern.replace(QLatin1String("{time}"), when.toString(QStringLiteral("HH-mm-ss")));
    pattern.replace(QLatin1String("{n}"), QString::number(number));
    for (QChar &c : pattern) {
        if (c == QLatin1Char('/') || c == QLatin1Char('\\') || c == QLatin1Char(':') || c == QLatin1Char('*')
            || c == QLatin1Char('?') || c == QLatin1Char('"') || c == QLatin1Char('<') || c == QLatin1Char('>')
            || c == QLatin1Char('|'))
            c = QLatin1Char('-');
    }
    return pattern.trimmed();
}

inline QString defaultFileName(const QDateTime &when = QDateTime::currentDateTime(),
                               const QString &extension = QStringLiteral("png"),
                               const QString &pattern = QString::fromLatin1(kDefaultFileNamePattern))
{
    return fileNameFromPattern(pattern, when) + QLatin1Char('.') + extension;
}

} // namespace fp
