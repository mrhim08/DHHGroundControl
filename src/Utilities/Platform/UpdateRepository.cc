#include "UpdateRepository.h"

namespace UpdateRepository {

bool suppressesVersionCheck(const QString& repository)
{
    return !repository.isEmpty();
}

bool hasDevelopmentChannel(const QString& repository)
{
    return (repository == QLatin1String("Titan-Dynamics/TitanGroundControl")) ||
           (repository == QLatin1String("mrhim08/DHHGroundControl"));
}

}  // namespace UpdateRepository
