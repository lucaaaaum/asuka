#pragma once

#include <QString>
#include <stdexcept>

namespace asuka::documents
{

class StorageError : public std::runtime_error
{
  public:
    explicit StorageError(const QString &message) : std::runtime_error(message.toStdString()) {}
};

} // namespace asuka::documents
