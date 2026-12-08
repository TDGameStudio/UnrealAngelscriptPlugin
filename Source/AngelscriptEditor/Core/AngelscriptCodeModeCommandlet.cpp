#include "Core/AngelscriptCodeModeCommandlet.h"

#include "Core/AngelscriptEditorCodeModeHook.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptCodeMode.h"
#include "Editor.h"
#include "Editor/Transactor.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

DEFINE_LOG_CATEGORY_STATIC(LogAngelscriptCodeModeCommandlet, Log, All);

UAngelscriptCodeModeCommandlet::UAngelscriptCodeModeCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
	ShowErrorCount = true;
}

int32 UAngelscriptCodeModeCommandlet::Main(const FString& Params)
{
	TUniquePtr<FAngelscriptEngine> OwnedEngine;
	FString TempSeedRoot;
	FAngelscriptEngine* EnginePtr = nullptr;

	if (FAngelscriptEngine::IsInitialized())
	{
		EnginePtr = &FAngelscriptEngine::Get();
	}
	else
	{
		TempSeedRoot = FPaths::ConvertRelativePathToFull(
			FString(FPlatformProcess::UserTempDir()) / (TEXT("ASCodeModeCmdlet_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)));
		IFileManager::Get().MakeDirectory(*TempSeedRoot, true);
		FFileHelper::SaveStringToFile(TEXT("void __CodeModeCmdletSeed() {}\n"), *(TempSeedRoot / TEXT("Seed.as")));

		FAngelscriptEngineStartupRequest StartupReq;
		StartupReq.bHostModulesReady = true;
		StartupReq.bEngineInitialized = true;
		StartupReq.SourceRoots.Add(TempSeedRoot);
		StartupReq.ScriptPackageName = TEXT("/Script/ASCodeModeCommandlet");
		StartupReq.bEnableModuleCache = false;

		FAngelscriptEngineConfig EngineConfig = FAngelscriptEngineConfig::FromCurrentProcess();
		OwnedEngine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies::CreateDefault());
		OwnedEngine->Start(StartupReq);
		if (!OwnedEngine->IsReady())
		{
			UE_LOG(LogAngelscriptCodeModeCommandlet, Error, TEXT("Failed to start local Angelscript engine for Code Mode commandlet: %s"), *OwnedEngine->GetDiagnostic());
			IFileManager::Get().DeleteDirectory(*TempSeedRoot, false, true);
			return 1;
		}
		EnginePtr = OwnedEngine.Get();
	}

	ON_SCOPE_EXIT
	{
		if (OwnedEngine.IsValid())
		{
			OwnedEngine->Stop();
			OwnedEngine.Reset();
		}
		if (!TempSeedRoot.IsEmpty())
		{
			IFileManager::Get().DeleteDirectory(*TempSeedRoot, false, true);
		}
	};

	FAngelscriptEngine& Engine = *EnginePtr;
	if (!Engine.ShouldUseEditorScripts())
	{
		UE_LOG(
			LogAngelscriptCodeModeCommandlet,
			Error,
			TEXT("AngelscriptCodeModeCommandlet requires -as-force-preprocess-editor-code so #if EDITOR and UEditorSubsystem bindings are active."));
		return 1;
	}

	// Commandlets run UEditorEngine::InitEditor() which skips CreateTrans(); initialize explicitly so Undo works
	if (GEditor == nullptr)
	{
		UE_LOG(LogAngelscriptCodeModeCommandlet, Error, TEXT("GEditor is null in AngelscriptCodeModeCommandlet."));
		return 1;
	}
	if (GEditor->Trans == nullptr)
	{
		GEditor->Trans = GEditor->CreateTrans();
	}
	if (GEditor->Trans == nullptr)
	{
		UE_LOG(LogAngelscriptCodeModeCommandlet, Error, TEXT("Failed to initialize GEditor->Trans for Code Mode Undo support."));
		return 1;
	}

	FString ScriptPath;
	FString LibRoot;
	FString InputJson;
	FString InputJsonFile;
	FString OutputJsonPath;
	FString ArtifactDir;
	FParse::Value(*Params, TEXT("Script="), ScriptPath);
	FParse::Value(*Params, TEXT("LibRoot="), LibRoot);
	FParse::Value(*Params, TEXT("InputJson="), InputJson);
	FParse::Value(*Params, TEXT("InputJsonFile="), InputJsonFile);
	FParse::Value(*Params, TEXT("OutputJson="), OutputJsonPath);
	FParse::Value(*Params, TEXT("ArtifactDir="), ArtifactDir);
	const bool bMutate = FParse::Param(*Params, TEXT("Mutate"));

	ScriptPath = ScriptPath.TrimQuotes();
	LibRoot = LibRoot.TrimQuotes();
	InputJsonFile = InputJsonFile.TrimQuotes();
	OutputJsonPath = OutputJsonPath.TrimQuotes();
	ArtifactDir = ArtifactDir.TrimQuotes();

	if (ScriptPath.IsEmpty())
	{
		UE_LOG(LogAngelscriptCodeModeCommandlet, Error, TEXT("Missing required -Script=<path> argument."));
		return 1;
	}

	if (FPaths::IsRelative(ScriptPath))
	{
		ScriptPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), ScriptPath);
	}

	FString SourceText;
	if (!FFileHelper::LoadFileToString(SourceText, *ScriptPath))
	{
		UE_LOG(LogAngelscriptCodeModeCommandlet, Error, TEXT("Failed to read script file: %s"), *ScriptPath);
		return 1;
	}

	if (!InputJsonFile.IsEmpty())
	{
		if (FPaths::IsRelative(InputJsonFile))
		{
			InputJsonFile = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), InputJsonFile);
		}
		if (!FFileHelper::LoadFileToString(InputJson, *InputJsonFile))
		{
			UE_LOG(LogAngelscriptCodeModeCommandlet, Error, TEXT("Failed to read InputJsonFile: %s"), *InputJsonFile);
			return 1;
		}
	}

	if (!ArtifactDir.IsEmpty() && FPaths::IsRelative(ArtifactDir))
	{
		ArtifactDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), ArtifactDir);
	}

	if (!LibRoot.IsEmpty())
	{
		if (FPaths::IsRelative(LibRoot))
		{
			LibRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), LibRoot);
		}
		FString LoadErr;
		if (!FAngelscriptCodeModeRunner::LoadLibraryRoot(Engine, LibRoot, nullptr, &LoadErr))
		{
			UE_LOG(LogAngelscriptCodeModeCommandlet, Error, TEXT("LoadLibraryRoot failed: %s"), *LoadErr);
			return 1;
		}
	}

	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled")))
	{
		CVar->Set(1);
	}

	ON_SCOPE_EXIT
	{
		FAngelscriptEditorCodeModeHook::CleanupTrackedFixturePackages();
		FAngelscriptCodeModeRunner::ClearAllSessions();
	};

	FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
		SourceText,
		EAngelscriptCodeModeSourceMode::FullSource,
		bMutate ? EAngelscriptCodeModeAccess::Mutate : EAngelscriptCodeModeAccess::ReadOnly);
	Req.Label = FPaths::GetBaseFilename(ScriptPath);
	Req.WorldContextObject = GEditor->GetEditorWorldContext().World();
	Req.InputJson = InputJson;
	Req.ArtifactRootDir = ArtifactDir;
	Req.TimeoutMs = 0;
	Req.MaxSteps = 0;
	Req.MaxOutputChars = 4 * 1024 * 1024;
	Req.MaxLogLines = 5000;

	const FAngelscriptCodeModeResult Result = FAngelscriptCodeModeRunner::Execute(Engine, Req);
	if (!OutputJsonPath.IsEmpty())
	{
		if (FPaths::IsRelative(OutputJsonPath))
		{
			OutputJsonPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), OutputJsonPath);
		}
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutputJsonPath), true);
		FFileHelper::SaveStringToFile(
			FAngelscriptCodeModeRunner::ResultToJson(Result),
			*OutputJsonPath,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	if (!Result.bSucceeded)
	{
		UE_LOG(
			LogAngelscriptCodeModeCommandlet,
			Error,
			TEXT("Code Mode script failed (%s): %s"),
			*ScriptPath,
			*Result.ErrorMessage);
		return 1;
	}

	UE_LOG(
		LogAngelscriptCodeModeCommandlet,
		Display,
		TEXT("Code Mode script succeeded (%s) in %.2fms"),
		*ScriptPath,
		Result.TotalMs);
	return 0;
}
