#include "Core/AngelscriptTestModule.h"

#if WITH_ANGELSCRIPT_TESTS
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Bindings/Support/RuntimeAutomaticStartupProbe.h"
#include "CoreGlobals.h"
#include "Misc/CoreDelegates.h"
#endif

#include "Logging/LogMacros.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

IMPLEMENT_MODULE(FAngelscriptTestModule, AngelscriptTest);

DEFINE_LOG_CATEGORY_STATIC(LogAngelscriptTest, Log, All);

void FAngelscriptTestModule::StartupModule()
{
#if WITH_ANGELSCRIPT_TESTS
	AngelscriptTest::InstallRuntimeStartupProbe();
	TestCodeActivationBarrier = MakeUnique<AngelscriptTest::FAngelscriptTestCodeActivationBarrier>(
		[this]() { ActivateTestCode(); });
	TestCodeActivationBarrier->Install(
		IsEngineStartupModuleLoadingComplete(),
		FCoreDelegates::OnAllModuleLoadingPhasesComplete);
#endif
	UE_LOG(LogAngelscriptTest, Log, TEXT("AngelscriptTest replacement module shell started."));
}

void FAngelscriptTestModule::ShutdownModule()
{
#if WITH_ANGELSCRIPT_TESTS
	AngelscriptTest::ShutdownRuntimeStartupProbe();
	if (TestCodeActivationBarrier.IsValid())
	{
		TestCodeActivationBarrier->Shutdown();
		TestCodeActivationBarrier.Reset();
	}
#endif
	UE_LOG(LogAngelscriptTest, Log, TEXT("AngelscriptTest replacement module shell shut down."));
}

#if WITH_ANGELSCRIPT_TESTS
void FAngelscriptTestModule::ActivateTestCode()
{
	const AngelscriptTest::FAngelscriptTestStatus Status =
		AngelscriptTest::FAngelscriptTestCode::GetInstance().ActivateRegistrations();
	for (const AngelscriptTest::FAngelscriptTestError& Error : Status.GetErrors())
	{
		UE_LOG(
			LogAngelscriptTest,
			Error,
			TEXT("Test code registration failed [%s] %s (%s:%d)"),
			*Error.Code,
			*Error.Message,
			*Error.SourcePath,
			Error.SourceLine);
	}
}
#endif
