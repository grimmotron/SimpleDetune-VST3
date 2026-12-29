#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include <vector>

namespace SimpleDetune {

//------------------------------------------------------------------------
// Lightweight pitch shifter: two crossfading read taps sweeping through a
// short delay line (the classic "delay-line / Doppler" pitch shifter).
//------------------------------------------------------------------------
class DetuneProcessor : public Steinberg::Vst::AudioEffect
{
public:
	DetuneProcessor ();

	static Steinberg::FUnknown* createInstance (void* /*context*/)
	{
		return static_cast<Steinberg::Vst::IAudioProcessor*> (new DetuneProcessor);
	}

	Steinberg::tresult PLUGIN_API initialize (Steinberg::FUnknown* context) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setBusArrangements (Steinberg::Vst::SpeakerArrangement* inputs,
	                                                  Steinberg::int32 numIns,
	                                                  Steinberg::Vst::SpeakerArrangement* outputs,
	                                                  Steinberg::int32 numOuts) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API canProcessSampleSize (Steinberg::int32 symbolicSampleSize) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setupProcessing (Steinberg::Vst::ProcessSetup& setup) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setActive (Steinberg::TBool state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API process (Steinberg::Vst::ProcessData& data) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API setState (Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState (Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getLatencySamples () SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getTailSamples () SMTG_OVERRIDE;

private:
	void resetDsp ();

	static constexpr float kWindowMs = 50.f; // larger = better for bass, but more latency
	static constexpr int kMaxChannels = 2;

	int semitones = 0;

	std::vector<float> delayBuf[kMaxChannels];
	int mask = 0;
	int writeIdx = 0;
	int windowSamples = 0;
	float phase = 0.f;   // sweep position 0..1 of tap 1 (tap 2 is offset by 0.5)
	float mixCur = 0.f;  // 0 = (delayed) dry, 1 = shifted. Smoothed to avoid clicks.
	float mixCoef = 0.f;
};

} // namespace SimpleDetune
