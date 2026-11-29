#include "TestHarness.h"
#include "TestCommon/Initialization.h"

#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptRuntimeBindRegistration.h"
#include "Game/HeadlessGameWorld.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Internationalization/Internationalization.h"
#include "Misc/AssertionMacros.h"
#include "Misc/Paths.h"

extern CORE_API const TCHAR* GForeignEngineDir;
extern ENGINE_API void InitializeRenderingCVarsCaching();

namespace
{
	void ConfigureForeignEngineDirIfNeeded()
	{
		if (GForeignEngineDir != nullptr)
		{
			return;
		}
		static FString ResolvedEngineDir;
		const TCHAR* BaseDir = FPlatformProcess::BaseDir();
		const TCHAR* Candidates[] = {
			TEXT("../../../../Engine/Engine/"),
			TEXT("../../../Engine/"),
		};
		for (const TCHAR* Relative : Candidates)
		{
			FString Candidate = FPaths::ConvertRelativePathToFull(BaseDir, Relative);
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
	ConfigureForeignEngineDirIfNeeded();
	FInternationalization::Get();
	InitAll(true, false);
	UseDefaultPlatformFile();
	AngelscriptBindTests::EnsureHeadlessGameEngine();
	InitializeRenderingCVarsCaching();
	RegisterAngelscriptRuntimeBinds();

	FString Diagnostic;
	const bool bHostReady = FAngelscriptBind::EnsureProcessHostCollection(Diagnostic);
	checkf(bHostReady, TEXT("EnsureProcessHostCollection failed during AngelscriptBindTests bootstrap: %s"), *Diagnostic);
}

GROUP_AFTER_GLOBAL(Catch::DefaultGroup)
{
	AngelscriptBindTests::ShutdownHeadlessGameEngine();
	FModuleManager::Get().UnloadModule(TEXT("ChaosSolvers"), true);
	FModuleManager::Get().UnloadModule(TEXT("Landscape"), true);
	CleanupAll();
}
