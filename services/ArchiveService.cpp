#include "ArchiveService.h"

#include "Database.h"
#include "Ledger.h"
#include "SavingsService.h"
#include <stdexcept>

namespace services {

ArchiveService::Result ArchiveService::removeAccount(
    const QUuid& id)
{
    for (const auto& t : ledger_.depositTerms())
        if (t.recipient() == id && (!t.maturity().isValid() || t.maturity() > SavingsService::today()))
            throw std::invalid_argument("Счёт используется для выплат по действующему вкладу");
    const bool used = ledger_.isAccountUsed(id);

    auto candidate = ledger_;
    if (candidate.account(id).type() == core::model::AccountType::Savings) {
        candidate.closeSavings(id, SavingsService::today());
        database_.saveSavingsTerms(id, candidate.savingsTerms().constFind(id).value());
    }

    if (used) {
        candidate.archiveAccount(id);

        database_.saveAccount(
            candidate.account(id)
        );
    } else {
        candidate.removeAccount(id);

        database_.removeAccount(id);
    }

    ledger_.swap(candidate);

    return used ? Result::Archived : Result::Deleted;
}

ArchiveService::Result ArchiveService::removeCategory(
    const QUuid& id)
{
    const bool used = ledger_.isCategoryUsed(id);

    auto candidate = ledger_;

    if (used) {
        candidate.archiveCategory(id);

        database_.saveCategory(
            candidate.category(id)
        );
    } else {
        candidate.removeCategory(id);

        database_.removeCategory(id);
    }

    ledger_.swap(candidate);

    return used ? Result::Archived : Result::Deleted;
}

} // namespace services
