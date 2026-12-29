#pragma once

#include "public.sdk/source/vst/vsteditcontroller.h"

namespace SimpleDetune {

class DetuneController : public Steinberg::Vst::EditController
{
public:
	static Steinberg::FUnknown* createInstance (void* /*context*/)
	{
		return static_cast<Steinberg::Vst::IEditController*> (new DetuneController);
	}

	Steinberg::tresult PLUGIN_API initialize (Steinberg::FUnknown* context) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setComponentState (Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::IPlugView* PLUGIN_API createView (Steinberg::FIDString name) SMTG_OVERRIDE;
};

} // namespace SimpleDetune
