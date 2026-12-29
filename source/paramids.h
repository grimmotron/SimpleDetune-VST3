#pragma once

#include "pluginterfaces/vst/vsttypes.h"
#include <algorithm>

namespace SimpleDetune {

// Parameter ID (also used as control-tag in resource/detune.uidesc)
enum : Steinberg::Vst::ParamID
{
	kParamSemitones = 100
};

constexpr int kMinSemitones = -24;
constexpr int kMaxSemitones = 24;
constexpr int kNumSteps     = kMaxSemitones - kMinSemitones; // 48 steps = 49 positions

// Same mapping the SDK's RangeParameter uses for stepped parameters
inline int normalizedToSemitones (double normalized)
{
	int k = static_cast<int> (normalized * (kNumSteps + 1));
	k = std::min (kNumSteps, std::max (0, k));
	return k + kMinSemitones;
}

inline double semitonesToNormalized (int semitones)
{
	return static_cast<double> (semitones - kMinSemitones) / kNumSteps;
}

} // namespace SimpleDetune
