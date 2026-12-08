// SPDX-License-Identifier: GPL-3.0-only
#include "listing/InstanceListing.h"

#include "BaseInstance.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "icons/MMCIcon.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

namespace InstanceListing {

QByteArray toJson(const InstanceList& instances, const IconList& icons)
{
    QJsonArray entries;
    for (int i = 0; i < instances.count(); ++i) {
        const BaseInstance* instance = instances.at(i);
        const MMCIcon* icon = icons.icon(instance->iconKey());
        const bool iconOnDisk = icon != nullptr && !icon->isBuiltIn() && !icon->getFilePath().isEmpty();
        QJsonObject entry;
        entry.insert("id", instance->id());
        entry.insert("name", instance->name());
        entry.insert("icon", iconOnDisk ? QJsonValue(icon->getFilePath()) : QJsonValue(QJsonValue::Null));
        entry.insert("iconKey", instance->iconKey());
        entry.insert("lastPlayed", instance->lastLaunch() > 0 ? QJsonValue(instance->lastLaunch()) : QJsonValue(QJsonValue::Null));
        entry.insert("running", instance->isRunning());
        entries.append(entry);
    }
    QJsonObject root;
    root.insert("instances", entries);
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

}  // namespace InstanceListing
