#pragma once

#include "pluginterfaces/base/funknown.h"

namespace SimpleDetune {

// Unique IDs. If you copy this project to make another plug-in, generate new ones!
static const Steinberg::FUID ProcessorUID  (0x9D34033D, 0x49544DE3, 0x999294DA, 0x800145A9);
static const Steinberg::FUID ControllerUID (0x23E8FD60, 0x3ECD418D, 0xAAEA7F99, 0xF5A2BF4F);

#define SimpleDetuneVST3Category "Fx|Pitch Shift"

} // namespace SimpleDetune
