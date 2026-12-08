// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QByteArray>

class IconList;
class InstanceList;

// The instance list for front ends such as Painted Wall (--list-instances), as one JSON document:
// {"instances": [{"id", "name", "icon", "iconKey", "lastPlayed", "running"}]}. "icon" is the icon's file, or null for
// an icon built into Prism; "lastPlayed" is milliseconds since the epoch, or null when never played.
namespace InstanceListing {

QByteArray toJson(const InstanceList& instances, const IconList& icons);

}  // namespace InstanceListing
