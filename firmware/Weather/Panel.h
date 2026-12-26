#pragma once

#include "Segments.h"

void beginPanel();
bool writePanel(const Frame& frame, float roomC, void (*idle)() = nullptr);
