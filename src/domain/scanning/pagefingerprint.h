#pragma once

#include <QImage>
#include <vector>

namespace asuka::scanning
{

class PageFingerprint
{
  public:
    static PageFingerprint of(const QImage &page);

    /// 1 for the same image, near 0 for unrelated ones.
    double similarityTo(const PageFingerprint &other) const;
    bool isSamePageAs(const PageFingerprint &other) const;

  private:
    std::vector<float> m_details;
};

} // namespace asuka::scanning
