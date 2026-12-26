#pragma once

#include <QImage>
#include <QString>

namespace asuka::scanning
{

class TextReader
{
  public:
    virtual ~TextReader() = default;

    /// Whether this device has what reading needs.
    virtual bool isAvailable() const = 0;

    /// Only the words read with confidence, so a blurred page gives little or nothing. Only called
    /// from one thread at a time.
    virtual QString read(const QImage &page) = 0;
};

} // namespace asuka::scanning
