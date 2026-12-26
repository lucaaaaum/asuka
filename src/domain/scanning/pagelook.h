#pragma once

#include <QImage>
#include <vector>

namespace asuka::scanning
{

/// The light and dark areas of a page, blind to its text: what a hand or a turning sheet changes.
class PageLook
{
  public:
    static PageLook of(const QImage &page);

    bool hasChangedFrom(const PageLook &other) const;

  private:
    std::vector<double> m_areas;
};

} // namespace asuka::scanning
