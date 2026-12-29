#include "controller.h"
#include "paramids.h"

#include "base/source/fstreamer.h"
#include "base/source/fstring.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/ustring.h"
#include "vstgui/plugin-bindings/vst3editor.h"

#include <cmath>
#include <cstdio>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace SimpleDetune {

//------------------------------------------------------------------------
// Stepped parameter -24 ... +24 that is displayed as "+7 st"
//------------------------------------------------------------------------
class SemitoneParameter : public RangeParameter
{
public:
	SemitoneParameter ()
	: RangeParameter (STR16 ("Detune"), kParamSemitones, nullptr, kMinSemitones, kMaxSemitones,
	                  0. /* default = 0 semitones */, kNumSteps, ParameterInfo::kCanAutomate)
	{
	}

	void toString (ParamValue normalized, String128 string) const SMTG_OVERRIDE
	{
		const int semis = normalizedToSemitones (normalized);
		char text[32];
		std::snprintf (text, sizeof (text), semis > 0 ? "+%d st" : "%d st", semis);
		UString (string, 128).fromAscii (text);
	}

	bool fromString (const TChar* string, ParamValue& normalized) const SMTG_OVERRIDE
	{
		String wrapper (const_cast<TChar*> (string));
		double value = 0.;
		if (wrapper.scanFloat (value))
		{
			const int semis = std::min (kMaxSemitones,
			                            std::max (kMinSemitones, static_cast<int> (std::lround (value))));
			normalized = semitonesToNormalized (semis);
			return true;
		}
		return false;
	}
};

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneController::initialize (FUnknown* context)
{
	tresult result = EditController::initialize (context);
	if (result != kResultOk)
		return result;

	parameters.addParameter (new SemitoneParameter);
	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneController::setComponentState (IBStream* state)
{
	// Receives the processor's saved state (see DetuneProcessor::getState)
	if (!state)
		return kResultFalse;
	IBStreamer streamer (state, kLittleEndian);
	int32 semis = 0;
	if (!streamer.readInt32 (semis))
		return kResultFalse;
	setParamNormalized (kParamSemitones, semitonesToNormalized (static_cast<int> (semis)));
	return kResultOk;
}

//------------------------------------------------------------------------
IPlugView* PLUGIN_API DetuneController::createView (FIDString name)
{
	if (FIDStringsEqual (name, ViewType::kEditor))
		return new VSTGUI::VST3Editor (this, "view", "detune.uidesc");
	return nullptr;
}

} // namespace SimpleDetune
