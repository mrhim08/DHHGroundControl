#pragma once

#include <QtCore/QString>

/// What the build's update repository ("owner/name", the DHH_UPDATE_REPOSITORY value) decides. Pure.
namespace UpdateRepository {

/// True when QGCVersionCheck must not run for this build: any build that has an update repository is updated
/// through TitanUpdater instead
bool suppressesVersionCheck(const QString& repository);

/// True when \a repository publishes the rolling "dev" release, so the Development channel is offered
bool hasDevelopmentChannel(const QString& repository);

}  // namespace UpdateRepository
