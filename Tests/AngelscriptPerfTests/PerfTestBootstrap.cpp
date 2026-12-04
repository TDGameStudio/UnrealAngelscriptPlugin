#include "TestHarness.h"
#include "TestCommon/Initialization.h"

#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptRuntimeBindRegistration.h"
#include "Core/AngelscriptSettings.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Framework/Performance/AngelscriptPerfBenchTarget.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Internationalization/Internationalization.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

extern CORE_API const TCHAR* GForeignEngineDir;
extern ENGINE_API void InitializeRenderingCVarsCaching();

namespace PerfTestBootstrap_Private
{
	static void ConfigureProjectFilePathIfNeeded()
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

	static void ConfigureForeignEngineDirIfNeeded()
	{
		if (GForeignEngineDir != nullptr)
		{
			return;
		}
		static FString ResolvedEngineDir;
		const TCHAR* BaseDir = FPlatformProcess::BaseDir();
		TArray<FString> Candidates;
		const FString EnvEngineRoot = FPlatformMisc::GetEnvironmentVariable(TEXT("UE_ENGINE_ROOT"));
		if (!EnvEngineRoot.IsEmpty())
		{
			Candidates.Add(EnvEngineRoot / TEXT("Engine/"));
		}
		Candidates.Add(FPaths::ConvertRelativePathToFull(BaseDir, TEXT("../../../../../../Engine/Engine/")));
		Candidates.Add(FPaths::ConvertRelativePathToFull(BaseDir, TEXT("../../../../Engine/Engine/")));
		Candidates.Add(FPaths::ConvertRelativePathToFull(BaseDir, TEXT("../../../Engine/")));
		for (FString& Candidate : Candidates)
		{
			FPaths::NormalizeDirectoryName(Candidate);
			if (!Candidate.EndsWith(TEXT("/")))
			{
				Candidate += TEXT("/");
			}
			if (IFileManager::Get().DirectoryExists(*(Candidate / TEXT("Binaries"))) && IFileManager::Get().DirectoryExists(*(Candidate / TEXT("Content/Internationalization"))))
			{
				ResolvedEngineDir = MoveTemp(Candidate);
				GForeignEngineDir = *ResolvedEngineDir;
				return;
			}
		}
	}

	static void LoadOptionalRuntimeJITModules()
	{
		static const TCHAR* OptionalBackendModules[] = {
			TEXT("AngelscriptMIRJIT"),
			TEXT("AngelscriptLLVMJIT"),
		};
		for (const TCHAR* ModuleName : OptionalBackendModules)
		{
			if (FModuleManager::Get().ModuleExists(ModuleName))
			{
				FModuleManager::Get().LoadModule(ModuleName);
			}
		}
	}
}

GROUP_BEFORE_GLOBAL(Catch::DefaultGroup)
{
	PerfTestBootstrap_Private::ConfigureProjectFilePathIfNeeded();
	PerfTestBootstrap_Private::ConfigureForeignEngineDirIfNeeded();
	FInternationalization::Get();
	InitAll(true, false);
	UseDefaultPlatformFile();
	InitializeRenderingCVarsCaching();
	RegisterAngelscriptRuntimeBinds();
	AngelscriptPerfBench::RegisterAngelscriptPerfTargetBinds();
	AngelscriptTest::FAngelscriptTestCode::GetInstance().ActivateRegistrations();
	GetMutableDefault<UAngelscriptSettings>()->bEnableModuleCache = false;
	PerfTestBootstrap_Private::LoadOptionalRuntimeJITModules();
}

GROUP_AFTER_GLOBAL(Catch::DefaultGroup)
{
	CleanupAll();
}
