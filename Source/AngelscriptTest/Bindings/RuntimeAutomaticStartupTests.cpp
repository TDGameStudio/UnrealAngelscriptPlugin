#include "Bindings/RuntimeAutomaticStartupProbe.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptRuntimeModule.h"
#include "Core/AngelscriptEngine.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptSubsystem.h"
#include "ClassGenerator/ASClass.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

namespace AngelscriptTest
{
	namespace
	{
		constexpr const TCHAR* ProbeSection = TEXT("AngelscriptTest.RuntimeStartup");
		constexpr const TCHAR* MountRoot = TEXT("/AngelscriptRuntimeTest/");
		FString ReadProbeString(const TCHAR* Key)
		{
			FString Value;
			GConfig->GetString(ProbeSection, Key, Value, GEngineIni);
			return Value;
		}
		struct FStartupProbe
		{
			const FAngelscriptRuntime* PublishedRuntime = nullptr;
			asIScriptEngine* PublishedScriptEngine = nullptr;
			bool bAutomaticPIECompleted = false;
			FDelegateHandle CleanupHandle;
			FDelegateHandle PhaseHandle;
			FDelegateHandle ReadyHandle;
			bool bSawReadyNotification = false;
			bool bPublicationAtPostDefault = false;
			bool bAmbientContextAtPublication = false;
			EAngelscriptRuntimeState StateInTestModuleStartup = EAngelscriptRuntimeState::Stopped;
			EAngelscriptRuntimeState StateAtPublication = EAngelscriptRuntimeState::Stopped;
			bool bSawHostCompletion = false;
			bool bHostSucceeded = false;
			bool bEngineWasNull = false;
			bool bEngineInitializedAtHostCompletion = false;
			bool bExpectedClassWasAvailable = false;
			bool bAssetWasAlreadyLoaded = false;
			bool bTriedAssetLoad = false;
			bool bBlueprintParentMatches = false;
			int32 BlueprintCallResult = MIN_int32;
			FString Error;
			FString MountDirectory;
			TStrongObjectPtr<UBlueprint> Blueprint;
		};
		TUniquePtr<FStartupProbe> StartupProbe;

		void ObservePublication(FStartupProbe& Probe)
		{
			Probe.bSawReadyNotification = true;
			Probe.bPublicationAtPostDefault = IPluginManager::Get().GetLastCompletedLoadingPhase() == ELoadingPhase::PostDefault;
			Probe.bAmbientContextAtPublication = FAngelscriptEngine::TryGetCurrentEngine() != nullptr;
			Probe.bEngineWasNull = GEngine == nullptr;
			FAngelscriptRuntime* Runtime = FAngelscriptRuntimeModule::GetRuntime();
			if (!Runtime) { Probe.Error = TEXT("Module Runtime was unavailable at PostDefault."); return; }
			Probe.PublishedRuntime = Runtime;
			Probe.PublishedScriptEngine = Runtime->GetScriptEngine();
			Probe.StateAtPublication = Runtime->GetState();
			Probe.bEngineInitializedAtHostCompletion = Runtime->HasEngineInitialization();
			const FString ExpectedClass = ReadProbeString(TEXT("ExpectedClass"));
			UClass* ParentClass = ExpectedClass.IsEmpty() ? nullptr : Runtime->FindScriptClass(ExpectedClass);
			Probe.bExpectedClassWasAvailable = ParentClass != nullptr;
			const FString AssetPackage = ReadProbeString(TEXT("BlueprintToLoad"));
			if (AssetPackage.IsEmpty()) return;
			if (!Runtime->IsReady() || !ParentClass)
			{ Probe.Error = TEXT("Runtime was not published before the first Blueprint import."); return; }
			Probe.bAssetWasAlreadyLoaded = FindPackage(nullptr, *AssetPackage) != nullptr;
			Probe.bTriedAssetLoad = true;
			UPackage* Package = LoadPackage(nullptr, *AssetPackage, LOAD_None);
			if (!Package) { Probe.Error = TEXT("Cold Blueprint package load failed: ") + AssetPackage; return; }
			UBlueprint* Blueprint = FindObject<UBlueprint>(Package, *FPackageName::GetShortName(AssetPackage));
			if (!Blueprint || !Blueprint->GeneratedClass)
			{ Probe.Error = TEXT("Cold Blueprint or its generated class was unavailable."); return; }
			Probe.Blueprint.Reset(Blueprint);
			Probe.bBlueprintParentMatches = Blueprint->ParentClass == ParentClass
				&& Blueprint->GeneratedClass->IsChildOf(ParentClass);
			TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass));
			UFunction* Function = Object ? Object->FindFunction(TEXT("Transform")) : nullptr;
			if (!Function) { Probe.Error = TEXT("Cold Blueprint inherited function was unavailable."); return; }
			struct FParameters { int32 Value; int32 ReturnValue; } Parameters{11, MIN_int32};
			Object->ProcessEvent(Function, &Parameters);
			Probe.BlueprintCallResult = Parameters.ReturnValue;
		}
		void ReleaseStartupFixtureResources()
		{
			if (!StartupProbe) return;
			StartupProbe->Blueprint.Reset();
			if (!StartupProbe->MountDirectory.IsEmpty())
			{
				FPackageName::UnRegisterMountPoint(MountRoot, StartupProbe->MountDirectory);
				StartupProbe->MountDirectory.Reset();
			}
		}
	}

	FRuntimeStartupObservation GetRuntimeStartupObservation()
	{
		if (!StartupProbe) return {};
		const FStartupProbe& Probe = *StartupProbe;
		return {true, Probe.StateInTestModuleStartup == EAngelscriptRuntimeState::WaitingForHost,
			Probe.bSawHostCompletion && Probe.bHostSucceeded,
			Probe.bSawReadyNotification && Probe.bPublicationAtPostDefault,
			Probe.bEngineWasNull && !Probe.bEngineInitializedAtHostCompletion,
			Probe.bExpectedClassWasAvailable, Probe.PublishedRuntime, Probe.PublishedScriptEngine};
	}

	bool MarkRuntimeAutomaticPIEComplete(const FAngelscriptRuntime* Runtime)
	{
		if (!StartupProbe || !Runtime || Runtime != StartupProbe->PublishedRuntime
			|| Runtime->GetScriptEngine() != StartupProbe->PublishedScriptEngine) return false;
		StartupProbe->bAutomaticPIECompleted = true;
		return true;
	}

	void InstallRuntimeStartupProbe()
	{
		StartupProbe = MakeUnique<FStartupProbe>();
		// Mount notifications and strong UObject references must be released while
		// the object system and Content Browser data sources are still alive.
		StartupProbe->CleanupHandle = FCoreDelegates::OnEnginePreExit.AddStatic(&ReleaseStartupFixtureResources);
		if (const auto* Runtime = FAngelscriptRuntimeModule::GetRuntime()) StartupProbe->StateInTestModuleStartup = Runtime->GetState();
		StartupProbe->MountDirectory = ReadProbeString(TEXT("BlueprintMountDirectory"));
		if (!StartupProbe->MountDirectory.IsEmpty())
		{
			StartupProbe->MountDirectory = FPaths::ConvertRelativePathToFull(StartupProbe->MountDirectory);
			if (!FPaths::IsUnderDirectory(StartupProbe->MountDirectory, FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration"))))
			{ StartupProbe->Error = TEXT("Startup fixture mount must stay under the test scratch directory."); return; }
			FPaths::NormalizeDirectoryName(StartupProbe->MountDirectory);
			StartupProbe->MountDirectory += TEXT("/");
			FPackageName::RegisterMountPoint(MountRoot, StartupProbe->MountDirectory);
		}
		if (auto* Runtime = FAngelscriptRuntimeModule::GetRuntime())
		{
			StartupProbe->ReadyHandle = Runtime->OnInitialGenerationReady().AddLambda([]()
			{
				if (StartupProbe && !StartupProbe->bSawReadyNotification) ObservePublication(*StartupProbe);
			});
		}
		StartupProbe->PhaseHandle = IPluginManager::Get().OnLoadingPhaseComplete().AddLambda([](ELoadingPhase::Type Phase, bool bSucceeded)
		{
			if (StartupProbe && Phase == ELoadingPhase::PostDefault)
			{
				StartupProbe->bSawHostCompletion = true;
				StartupProbe->bHostSucceeded = bSucceeded;
			}
		});
	}

	void ShutdownRuntimeStartupProbe()
	{
		if (!StartupProbe) return;
		if (StartupProbe->bAutomaticPIECompleted)
		{
			const FAngelscriptRuntime* Runtime = FAngelscriptRuntimeModule::GetRuntime();
			UE_LOG(LogTemp, Display, TEXT("AutomaticPIEShutdown SameRuntime=%d Completed=1 Creates=%u Releases=%u Stopped=%d"),
				Runtime && Runtime == StartupProbe->PublishedRuntime,
				Runtime ? Runtime->GetNativeEngineCreateCount() : 0, Runtime ? Runtime->GetNativeEngineReleaseCount() : 0,
				Runtime && Runtime->GetState() == EAngelscriptRuntimeState::Stopped);
		}
		IPluginManager::Get().OnLoadingPhaseComplete().Remove(StartupProbe->PhaseHandle);
		if (auto* Runtime = FAngelscriptRuntimeModule::GetRuntime()) Runtime->OnInitialGenerationReady().Remove(StartupProbe->ReadyHandle);
		FCoreDelegates::OnEnginePreExit.Remove(StartupProbe->CleanupHandle);
		ReleaseStartupFixtureResources();
		StartupProbe.Reset();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAngelscriptAutomaticStartupTest,
	"Angelscript.UnitTest.Runtime.AutomaticStartup.MatchesConfiguredSourceRoots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAutomaticStartupTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptTest;
	FAngelscriptRuntime* Runtime = FAngelscriptRuntimeModule::GetRuntime();
	if (!TestNotNull(TEXT("The module owns automatic startup"), Runtime)) return false;
	if (!TestNotNull(TEXT("The replacement test module installed the lifecycle observer"), StartupProbe.Get())) return false;
	const FStartupProbe& Probe = *StartupProbe;
	TArray<FString> Roots;
	GConfig->GetArray(TEXT("/Script/AngelscriptRuntime.AngelscriptSettings"), TEXT("RuntimeSourceRoots"), Roots, GEngineIni);
	AddInfo(FString::Printf(TEXT("ConfiguredRoots=%d HostEvent=%d HostState=%d EngineWasNull=%d EngineInitAtHost=%d"),
		Roots.Num(), Probe.bSawHostCompletion, int32(Probe.StateAtPublication), Probe.bEngineWasNull, Probe.bEngineInitializedAtHostCompletion));
	TestTrue(TEXT("Runtime waits while PostDefault plugins are still loading"), Probe.StateInTestModuleStartup == EAngelscriptRuntimeState::WaitingForHost);
	TestTrue(TEXT("A real successful PostDefault completion was observed"), Probe.bSawHostCompletion && Probe.bHostSucceeded);
	TestEqual(TEXT("The module retains a single SDK owner"), Runtime->GetNativeEngineCreateCount(), uint32(1));
	TestTrue(TEXT("The UE subsystem borrows the automatic Runtime"), UAngelscriptSubsystem::Get() && UAngelscriptSubsystem::Get()->GetRuntime() == Runtime);
	TestNull(TEXT("Automatic startup does not publish an ambient legacy Engine"), FAngelscriptEngine::TryGetCurrentEngine());
	if (Roots.IsEmpty())
	{
		TestTrue(TEXT("Empty configuration only prepares the host"), Runtime->GetState() == EAngelscriptRuntimeState::HostReady);
		TestEqual(TEXT("Empty configuration publishes no modules"), Runtime->GetPublishedModuleCount(), 0);
		return !HasAnyErrors();
	}
	if (!TestTrue(TEXT("Configured startup succeeds"), Runtime->IsReady() || Runtime->GetState() == EAngelscriptRuntimeState::HostReady)) return false;
	const FString ExpectedClass = ReadProbeString(TEXT("ExpectedClass"));
	if (ExpectedClass.IsEmpty())
	{
		TestTrue(TEXT("Ready requires a published module"), Runtime->IsReady() == (Runtime->GetPublishedModuleCount() > 0));
		return !HasAnyErrors();
	}
	if (!TestTrue(TEXT("Configured fixture publishes during PostDefault"), Probe.bSawReadyNotification && Probe.bPublicationAtPostDefault && Probe.StateAtPublication == EAngelscriptRuntimeState::Ready)) return false;
	TestFalse(TEXT("Ready consumers run outside the compatibility context"), Probe.bAmbientContextAtPublication);
	TestTrue(TEXT("The observed publication precedes a real GEngine instance"), Probe.bEngineWasNull);
	TestFalse(TEXT("Engine initialization had not completed when the type was published"), Probe.bEngineInitializedAtHostCompletion);
	TestTrue(TEXT("The script class is available to first host-phase consumers"), Probe.bExpectedClassWasAvailable);
	TestTrue(TEXT("The engine-init event eventually reaches the same Runtime"), Runtime->HasEngineInitialization());
	UClass* ParentClass = Runtime->FindScriptClass(ExpectedClass);
	if (!TestNotNull(TEXT("The configured disk class remains published"), ParentClass)) return false;
	const FString AssetToLoad = ReadProbeString(TEXT("BlueprintToLoad"));
	if (!AssetToLoad.IsEmpty())
	{
		TestTrue(*Probe.Error, Probe.Error.IsEmpty());
		TestFalse(TEXT("This is the first package import in the cold process"), Probe.bAssetWasAlreadyLoaded);
		TestTrue(TEXT("A physical Blueprint load was attempted at host completion"), Probe.bTriedAssetLoad);
		TestNotNull(TEXT("The physical Blueprint was loaded"), Probe.Blueprint.Get());
		TestTrue(TEXT("The Blueprint parent resolved to this process's published script class"), Probe.bBlueprintParentMatches);
		TestEqual(TEXT("Cold Blueprint ProcessEvent executes the inherited script before engine init"), Probe.BlueprintCallResult, 40);
		AddInfo(FString::Printf(TEXT("ColdBlueprint=%s BeforeEngineInit=%d Result=%d"), *AssetToLoad, Probe.bEngineWasNull, Probe.BlueprintCallResult));
	}
	const FString AssetPackage = ReadProbeString(TEXT("BlueprintToWrite"));
	if (!AssetPackage.IsEmpty())
	{
		if (!TestTrue(TEXT("The fixture package stays inside its private mount"), AssetPackage.StartsWith(MountRoot))) return false;
		const FString File = Probe.MountDirectory / (FPackageName::GetShortName(AssetPackage) + TEXT(".uasset"));
		if (!TestTrue(TEXT("The fixture directory exists"), IFileManager::Get().MakeDirectory(*Probe.MountDirectory, true))) return false;
		UPackage* Package = CreatePackage(*AssetPackage);
		UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(ParentClass, Package,
			FName(*FPackageName::GetShortName(AssetPackage)), BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("RuntimeStartupProof"));
		if (!TestNotNull(TEXT("A real Blueprint is created from the published disk class"), Blueprint)) return false;
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		TestTrue(TEXT("The Blueprint compiles"), Blueprint->Status != BS_Error && Blueprint->GeneratedClass != nullptr);
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		TestTrue(TEXT("The real Blueprint package is saved for the next UE process"), UPackage::SavePackage(Package, Blueprint, *File, SaveArgs));
		AddInfo(TEXT("PreparedBlueprint=") + File);
	}
	return !HasAnyErrors();
}
#endif
