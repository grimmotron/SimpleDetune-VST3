#include "cids.h"
#include "controller.h"
#include "processor.h"
#include "version.h"

#include "public.sdk/source/main/pluginfactory.h"

#define stringPluginName "Simple Detune"

BEGIN_FACTORY_DEF (stringCompanyName, stringCompanyWeb, stringCompanyEmail)

	DEF_CLASS2 (INLINE_UID_FROM_FUID (SimpleDetune::ProcessorUID),
				PClassInfo::kManyInstances,
				kVstAudioEffectClass,
				stringPluginName,
				Vst::kDistributable,
				SimpleDetuneVST3Category,
				FULL_VERSION_STR,
				kVstVersionString,
				SimpleDetune::DetuneProcessor::createInstance)

	DEF_CLASS2 (INLINE_UID_FROM_FUID (SimpleDetune::ControllerUID),
				PClassInfo::kManyInstances,
				kVstComponentControllerClass,
				stringPluginName "Controller",
				0,
				"",
				FULL_VERSION_STR,
				kVstVersionString,
				SimpleDetune::DetuneController::createInstance)

END_FACTORY
