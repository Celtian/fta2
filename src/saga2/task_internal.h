// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "saga2/task.h"

namespace Saga2 {
// Shared task persistence and navigation helpers; no serialized layout changes.
void readTask(TaskID id, Native::InSaveFile *in);
int32 taskArchiveSize(Task *task);
void writeTask(Task *task, Native::MemoryWriteStreamDynamic *out);
TilePoint computeRepulsionVector(TilePoint *vectors, int16 *strengths, int count);
} // namespace Saga2
