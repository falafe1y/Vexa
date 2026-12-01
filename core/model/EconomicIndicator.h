#pragma once

#include <QDate>

namespace core::model {

struct EconomicIndicator
{
    QDate date;
    // Сотые доли процента: 14,00% хранится как 1400.
    int hundredths = 0;

    [[nodiscard]] bool isValid() const noexcept { return date.isValid(); }
};

} // namespace core::model
