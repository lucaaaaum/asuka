#include "ui/settings.h"

namespace asuka::ui
{

Settings::Settings(scanning::ScanSettingsRepository &repository,
                   const scanning::TextReader &textReader, QObject *parent)
    : QObject(parent), m_repository(repository), m_textReader(textReader),
      m_settings(repository.load())
{
}

void Settings::setComparesText(bool compares)
{
    if (m_settings.comparesText == compares)
        return;
    m_settings.comparesText = compares;
    m_repository.save(m_settings);
    emit comparesTextChanged();
}

} // namespace asuka::ui
