#pragma once

#include <QSet>
#include <QString>

namespace asuka::scanning
{

/// The words read from a page, compared as a set, since reading makes different mistakes each time.
class PageText
{
  public:
    static PageText of(const QString &text);

    /// Whether there is enough text to tell pages apart by it.
    bool isReadable() const;
    double similarityTo(const PageText &other) const;
    /// Beyond doubt: a poor reading leaves a range where neither holds.
    bool isSurelySamePageAs(const PageText &other) const;
    bool isSurelyAnotherPageThan(const PageText &other) const;

  private:
    QSet<QString> m_words;
};

} // namespace asuka::scanning
