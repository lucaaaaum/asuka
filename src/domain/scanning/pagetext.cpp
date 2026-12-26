#include "domain/scanning/pagetext.h"

#include <QRegularExpression>

namespace asuka::scanning
{

namespace
{
// Shorter words are in every page of a book, whatever its language.
constexpr qsizetype shortestWord = 4;
constexpr qsizetype fewestWords = 12;
constexpr double samePageSimilarity = 0.5;
constexpr double anotherPageSimilarity = 0.25;
} // namespace

PageText PageText::of(const QString &text)
{
    static const QRegularExpression notALetter("[^\\p{L}]+",
                                               QRegularExpression::UseUnicodePropertiesOption);
    PageText page;
    for (const QString &word : text.toCaseFolded().split(notALetter, Qt::SkipEmptyParts))
        if (word.size() >= shortestWord)
            page.m_words.insert(word);
    return page;
}

bool PageText::isReadable() const { return m_words.size() >= fewestWords; }

bool PageText::isSurelySamePageAs(const PageText &other) const
{
    return similarityTo(other) >= samePageSimilarity;
}

double PageText::similarityTo(const PageText &other) const
{
    const qsizetype total = m_words.size() + other.m_words.size();
    if (total == 0)
        return 0;
    const QSet<QString> shared = QSet<QString>(m_words).intersect(other.m_words);
    return 2.0 * static_cast<double>(shared.size()) / static_cast<double>(total);
}

bool PageText::isSurelyAnotherPageThan(const PageText &other) const
{
    return similarityTo(other) < anotherPageSimilarity;
}

} // namespace asuka::scanning
