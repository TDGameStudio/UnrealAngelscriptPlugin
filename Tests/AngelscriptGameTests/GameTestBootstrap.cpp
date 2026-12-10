#include "TestHarness.h"
#include "TestCommon/Initialization.h"

#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptSettings.h"
#include "Core/AngelscriptRuntimeBindRegistration.h"
#include "Testing/AngelscriptTestSettings.h"
#include "Game/HeadlessGameWorld.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Internationalization/Internationalization.h"
#include "Misc/AssertionMacros.h"
#include "Misc/Paths.h"
#include "RuntimeReloadNativeInterfaceTestTypes.h"
#include "AngelscriptContainerTestLibrary.h"
#include "AngelscriptInteropRoundTripLibrary.h"
#include "RuntimeUhtCoverageTestTypes.h"

extern CORE_API const TCHAR* GForeignEngineDir;
extern ENGINE_API void InitializeRenderingCVarsCaching();

namespace GameTestBootstrap_Private
{
	void ConfigureProjectFilePathIfNeeded()
	{
		if (FPaths::IsProjectFilePathSet())
		{
			return;
		}
		const TCHAR* BaseDir = FPlatformProcess::BaseDir();
		const FString ProjectDir = FPaths::ConvertRelativePathToFull(BaseDir, TEXT("../../../"));
		TArray<FString> ProjectFiles;
		IFileManager::Get().FindFiles(ProjectFiles, *(ProjectDir / TEXT("*.uproject")), true, false);
		if (!ProjectFiles.IsEmpty())
		{
			FPaths::SetProjectFilePath(ProjectDir / ProjectFiles[0]);
		}
	}

	void ConfigureForeignEngineDirIfNeeded()
	{
		if (GForeignEngineDir != nullptr)
		{
			return;
		}
		static FString ResolvedEngineDir;
		const TCHAR* BaseDir = FPlatformProcess::BaseDir();
		TArray<FString> Candidates;
		Candidates.Add(FPaths::ConvertRelativePathToFull(BaseDir, TEXT("../../../../Engine/Engine/")));
		Candidates.Add(FPaths::ConvertRelativePathToFull(BaseDir, TEXT("../../../Engine/")));
		const FString EnvEngineRoot = FPlatformMisc::GetEnvironmentVariable(TEXT("UE_ENGINE_ROOT"));
		if (!EnvEngineRoot.IsEmpty())
		{
			Candidates.Add(EnvEngineRoot / TEXT("Engine/"));
		}
		for (FString& Candidate : Candidates)
		{
			FPaths::NormalizeDirectoryName(Candidate);
			if (!Candidate.EndsWith(TEXT("/")))
			{
				Candidate += TEXT("/");
			}
			if (IFileManager::Get().DirectoryExists(*(Candidate / TEXT("Binaries")))
				&& IFileManager::Get().DirectoryExists(*(Candidate / TEXT("Content/Internationalization"))))
			{
				ResolvedEngineDir = MoveTemp(Candidate);
				GForeignEngineDir = *ResolvedEngineDir;
				return;
			}
		}
	}
}

GROUP_BEFORE_GLOBAL(Catch::DefaultGroup)
{
	GameTestBootstrap_Private::ConfigureProjectFilePathIfNeeded();
	GameTestBootstrap_Private::ConfigureForeignEngineDirIfNeeded();
	FInternationalization::Get();
	InitAll(true, false);
	UseDefaultPlatformFile();
	AngelscriptBindTests::EnsureHeadlessGameEngine();
	InitializeRenderingCVarsCaching();
	RegisterAngelscriptRuntimeBinds();
	// Ensure shared UHT test types from AngelscriptTestTypes are constructed before SharedDefinitions freezes.
	UAngelscriptNativeParentInterface::StaticClass();
	UAngelscriptUhtCoverageTestObject::StaticClass();
	UAngelscriptUhtCoverageTestLibrary::StaticClass();
	UAngelscriptContainerTestLibrary::StaticClass();
	UAngelscriptInteropDelegateHost::StaticClass();
	UAngelscriptInteropProbeInterface::StaticClass();
	UAngelscriptInteropProbeBase::StaticClass();
	UAngelscriptInteropRoundTripLibrary::StaticClass();
	FAngelscriptInteropSubPayload::StaticStruct();
	FAngelscriptInteropPayload::StaticStruct();
	// Keep isolated low-level unit tests independent of cross-run disk cache unless a test explicitly opts in.
	GetMutableDefault<UAngelscriptSettings>()->bEnableModuleCache = false;
	// Headless GameTests host runs UAngelscriptTestSuite synchronously without injecting into UE Automation.
	GetMutableDefault<UAngelscriptTestSettings>()->bRegisterWithUnrealAutomation = false;

	FString Diagnostic;
	const bool bHostReady = FAngelscriptBind::EnsureSharedDefinitionsCollection(Diagnostic);
	checkf(bHostReady, TEXT("EnsureSharedDefinitionsCollection failed during AngelscriptGameTests bootstrap: %s"), *Diagnostic);
}

GROUP_AFTER_GLOBAL(Catch::DefaultGroup)
{
	AngelscriptBindTests::ShutdownHeadlessGameEngine();
	FModuleManager::Get().UnloadModule(TEXT("ChaosSolvers"), true);
	FModuleManager::Get().UnloadModule(TEXT("Landscape"), true);
	CleanupAll();
}
