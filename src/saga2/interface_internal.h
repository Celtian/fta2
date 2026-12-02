// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "saga2/intrface.h"

namespace Saga2 {
extern void *namePlateImages[kNumViews];
GfxCompImage *createLocalizedNamePlate(gPanelList &list, const Rect16 &box, void *image);
} // namespace Saga2
