#include "processor.h"
#include "cids.h"
#include "paramids.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <cmath>

#if defined(__SSE2__) || defined(_M_X64) || defined(_M_IX86)
#include <xmmintrin.h>
#define SD_HAS_SSE 1
#endif

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace SimpleDetune {

namespace {
// Flush denormals to zero while processing (prevents CPU spikes on silence)
struct ScopedFlushToZero
{
#ifdef SD_HAS_SSE
	ScopedFlushToZero () : old (_mm_getcsr ()) { _mm_setcsr (old | 0x8040); }
	~ScopedFlushToZero () { _mm_setcsr (old); }
	unsigned int old;
#endif
};
} // namespace

//------------------------------------------------------------------------
DetuneProcessor::DetuneProcessor ()
{
	setControllerClass (ControllerUID);
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneProcessor::initialize (FUnknown* context)
{
	tresult result = AudioEffect::initialize (context);
	if (result != kResultOk)
		return result;

	addAudioInput (STR16 ("Stereo In"), SpeakerArr::kStereo);
	addAudioOutput (STR16 ("Stereo Out"), SpeakerArr::kStereo);
	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneProcessor::setBusArrangements (SpeakerArrangement* inputs, int32 numIns,
                                                        SpeakerArrangement* outputs, int32 numOuts)
{
	// Accept mono->mono or stereo->stereo only
	if (numIns == 1 && numOuts == 1 && inputs[0] == outputs[0] &&
	    (inputs[0] == SpeakerArr::kMono || inputs[0] == SpeakerArr::kStereo))
	{
		return AudioEffect::setBusArrangements (inputs, numIns, outputs, numOuts);
	}
	return kResultFalse;
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneProcessor::canProcessSampleSize (int32 symbolicSampleSize)
{
	return symbolicSampleSize == kSample32 ? kResultTrue : kResultFalse;
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneProcessor::setupProcessing (ProcessSetup& setup)
{
	// Called outside the audio thread: allocate here.
	windowSamples = static_cast<int> (std::lround (setup.sampleRate * kWindowMs * 0.001)) & ~1;
	if (windowSamples < 16)
		windowSamples = 16;

	int size = 1;
	while (size < windowSamples + 8)
		size <<= 1;
	mask = size - 1;

	for (auto& b : delayBuf)
		b.assign (static_cast<size_t> (size), 0.f);

	mixCoef = 1.f - std::exp (-1.f / (0.010f * static_cast<float> (setup.sampleRate))); // ~10 ms

	resetDsp ();
	return AudioEffect::setupProcessing (setup);
}

//------------------------------------------------------------------------
void DetuneProcessor::resetDsp ()
{
	for (auto& b : delayBuf)
		std::fill (b.begin (), b.end (), 0.f);
	writeIdx = 0;
	phase = 0.f;
	mixCur = (semitones != 0) ? 1.f : 0.f;
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneProcessor::setActive (TBool state)
{
	if (state)
		resetDsp ();
	return AudioEffect::setActive (state);
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneProcessor::process (ProcessData& data)
{
	//--- 1) parameter changes (we only use the last value in the block) -------
	if (IParameterChanges* changes = data.inputParameterChanges)
	{
		const int32 count = changes->getParameterCount ();
		for (int32 i = 0; i < count; ++i)
		{
			IParamValueQueue* queue = changes->getParameterData (i);
			if (queue && queue->getParameterId () == kParamSemitones)
			{
				ParamValue value;
				int32 sampleOffset;
				const int32 numPoints = queue->getPointCount ();
				if (numPoints > 0 &&
				    queue->getPoint (numPoints - 1, sampleOffset, value) == kResultTrue)
					semitones = normalizedToSemitones (value);
			}
		}
	}

	if (data.numInputs == 0 || data.numOutputs == 0 || data.numSamples == 0 || windowSamples == 0)
		return kResultOk;

	//--- 2) audio ----------------------------------------------------------------
	ScopedFlushToZero ftz;

	const int numCh = std::min ({data.inputs[0].numChannels, data.outputs[0].numChannels,
	                             static_cast<int32> (kMaxChannels)});

	data.outputs[0].silenceFlags = 0;

	const float W = static_cast<float> (windowSamples);
	const float ratio = std::exp2 (static_cast<float> (semitones) / 12.f);
	const float inc = (1.f - ratio) / W; // how fast the delay changes per sample
	const float target = (semitones != 0) ? 1.f : 0.f;
	const int dryDelay = windowSamples / 2; // keeps latency constant when set to 0
	constexpr float twoPi = 6.28318530718f;

	for (int32 n = 0; n < data.numSamples; ++n)
	{
		mixCur += (target - mixCur) * mixCoef;

		// Two taps half a cycle apart with Hann weights (the gains always sum to 1)
		const float p1 = phase;
		const float p2 = (p1 >= 0.5f) ? p1 - 0.5f : p1 + 0.5f;
		const float g1 = 0.5f - 0.5f * std::cos (twoPi * p1);
		const float g2 = 1.f - g1;

		const float d1 = p1 * W;
		const float d2 = p2 * W;
		const int i1 = static_cast<int> (d1);
		const int i2 = static_cast<int> (d2);
		const float f1 = d1 - static_cast<float> (i1);
		const float f2 = d2 - static_cast<float> (i2);

		for (int ch = 0; ch < numCh; ++ch)
		{
			float* buf = delayBuf[ch].data ();
			const float* in = data.inputs[0].channelBuffers32[ch];
			float* out = data.outputs[0].channelBuffers32[ch];

			buf[writeIdx] = in[n];

			const float t1 = buf[(writeIdx - i1) & mask] * (1.f - f1) +
			                 buf[(writeIdx - i1 - 1) & mask] * f1;
			const float t2 = buf[(writeIdx - i2) & mask] * (1.f - f2) +
			                 buf[(writeIdx - i2 - 1) & mask] * f2;

			const float wet = t1 * g1 + t2 * g2;
			const float dry = buf[(writeIdx - dryDelay) & mask];

			out[n] = dry + (wet - dry) * mixCur;
		}

		writeIdx = (writeIdx + 1) & mask;

		phase += inc;
		if (phase >= 1.f)
			phase -= 1.f;
		else if (phase < 0.f)
			phase += 1.f;
	}

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneProcessor::setState (IBStream* state)
{
	if (!state)
		return kResultFalse;
	IBStreamer streamer (state, kLittleEndian);
	int32 saved = 0;
	if (!streamer.readInt32 (saved))
		return kResultFalse;
	semitones = std::min (kMaxSemitones, std::max (kMinSemitones, static_cast<int> (saved)));
	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API DetuneProcessor::getState (IBStream* state)
{
	if (!state)
		return kResultFalse;
	IBStreamer streamer (state, kLittleEndian);
	streamer.writeInt32 (semitones);
	return kResultOk;
}

//------------------------------------------------------------------------
uint32 PLUGIN_API DetuneProcessor::getLatencySamples ()
{
	return static_cast<uint32> (windowSamples / 2);
}

//------------------------------------------------------------------------
uint32 PLUGIN_API DetuneProcessor::getTailSamples ()
{
	return static_cast<uint32> (windowSamples);
}

} // namespace SimpleDetune
