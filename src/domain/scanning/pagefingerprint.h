#pragma once

#include <QImage>
#include <optional>
#include <vector>

namespace asuka::scanning
{

class PageFingerprint
{
  public:
    static PageFingerprint of(const QImage &page);

    /// 1 for the same image, near 0 for unrelated ones, nothing for two blank pages.
    std::optional<double> similarityTo(const PageFingerprint &other) const;
    /// Beyond doubt: between the two there is a range where neither holds.
    bool isSurelySamePageAs(const PageFingerprint &other) const;
    bool isSurelyAnotherPageThan(const PageFingerprint &other) const;

  private:
    std::vector<float> m_details;
};

} // namespace asuka::scanning
