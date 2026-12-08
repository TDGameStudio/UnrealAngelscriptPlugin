#include "AngelscriptSnippet.h"

#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "AngelscriptSettings.h"
#include "AngelscriptSource.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "FunctionBinding/NativeBindingTableBridge.h"
#include "GameFramework/Actor.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformAtomics.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformTLS.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/WeakObjectPtr.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_context.h"
#include "as_module.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

namespace AngelscriptSnippet_Private
{
	static int32 GSnippetCounter = 0;
	static constexpr int32 StatementModeLineOffset = 2;
	static constexpr int32 MaxEvalNestingDepth = 2;

	static FCriticalSection GHookLock;
	static IAngelscriptCodeModeExecutionHook* GExecutionHook = nullptr;

	struct FCodeModeSessionState
	{
		TMap<FString, FString> Values;
		int32 CallCount = 0;
		double TotalMs = 0.0;
	};

	static FCriticalSection GSessionLock;
	static TMap<FString, FCodeModeSessionState> GCodeModeSessions;

	static FCriticalSection GCorpusRootLock;
	static FString GCorpusRootOverride;

	class FThreadScopedLogCapture;

	struct FActiveCodeModeTLS
	{
		FAngelscriptEngine* Engine = nullptr;
		FAngelscriptSnippetResult* Result = nullptr;
		const FAngelscriptSnippetRequest* Request = nullptr;
		TWeakObjectPtr<UWorld> ResolvedWorld;
		FThreadScopedLogCapture* ActiveLogCapture = nullptr;
		double StartSeconds = 0.0;
		double DeadlineSeconds = 0.0;
		int32 NestingDepth = 0;
		int32 OutputChars = 0;
		bool bActive = false;
	};

	static thread_local FActiveCodeModeTLS GActiveCodeMode;

	static FString EscapeCodeModeJson(const FString& InStr)
	{
		FString Out;
		Out.Reserve(InStr.Len() + 16);
		for (const TCHAR Ch : InStr)
		{
			switch (Ch)
			{
				case TEXT('\"'): Out += TEXT("\\\""); break;
				case TEXT('\\'): Out += TEXT("\\\\"); break;
				case TEXT('\b'): Out += TEXT("\\b"); break;
				case TEXT('\f'): Out += TEXT("\\f"); break;
				case TEXT('\n'): Out += TEXT("\\n"); break;
				case TEXT('\r'): Out += TEXT("\\r"); break;
				case TEXT('\t'): Out += TEXT("\\t"); break;
				default:
				{
					if (static_cast<uint32>(Ch) < 0x20u)
					{
						Out += FString::Printf(TEXT("\\u%04x"), static_cast<uint32>(Ch));
					}
					else
					{
						Out.AppendChar(Ch);
					}
					break;
				}
			}
		}
		return Out;
	}

	static const TCHAR* ResultCodeToString(EAngelscriptSnippetResultCode Code)
	{
		switch (Code)
		{
			case EAngelscriptSnippetResultCode::Succeeded: return TEXT("Succeeded");
			case EAngelscriptSnippetResultCode::DisabledInShipping: return TEXT("DisabledInShipping");
			case EAngelscriptSnippetResultCode::DisabledByCVar: return TEXT("DisabledByCVar");
			case EAngelscriptSnippetResultCode::InvalidRequest: return TEXT("InvalidRequest");
			case EAngelscriptSnippetResultCode::PreprocessFailed: return TEXT("PreprocessFailed");
			case EAngelscriptSnippetResultCode::CompileFailed: return TEXT("CompileFailed");
			case EAngelscriptSnippetResultCode::EntryPointMissing: return TEXT("EntryPointMissing");
			case EAngelscriptSnippetResultCode::DisallowedDeclaration: return TEXT("DisallowedDeclaration");
			case EAngelscriptSnippetResultCode::DisallowedEscape: return TEXT("DisallowedEscape");
			case EAngelscriptSnippetResultCode::TimedOut: return TEXT("TimedOut");
			case EAngelscriptSnippetResultCode::EngineBusy: return TEXT("EngineBusy");
			case EAngelscriptSnippetResultCode::ExecutionException: return TEXT("ExecutionException");
			case EAngelscriptSnippetResultCode::AssertionFailed: return TEXT("AssertionFailed");
			default: return TEXT("Unknown");
		}
	}

	static bool TryResolveUnderRoot(
		const FString& RootDir,
		const FString& RelativePath,
		FString& OutFullPath,
		FString* OutError)
	{
		if (RootDir.IsEmpty())
		{
			if (OutError != nullptr)
			{
				*OutError = TEXT("Root directory is empty");
			}
			return false;
		}

		FString CleanRel = RelativePath;
		CleanRel.TrimStartAndEndInline();
		CleanRel.ReplaceInline(TEXT("\\"), TEXT("/"));
		if (CleanRel.IsEmpty() || CleanRel.StartsWith(TEXT("/")) || CleanRel.StartsWith(TEXT("//")) || CleanRel.Contains(TEXT(":")))
		{
			if (OutError != nullptr)
			{
				*OutError = TEXT("Relative path must not be empty, absolute, UNC, or contain drive letters");
			}
			return false;
		}

		TArray<FString> Segments;
		CleanRel.ParseIntoArray(Segments, TEXT("/"), true);
		for (const FString& Segment : Segments)
		{
			if (Segment == TEXT(".."))
			{
				if (OutError != nullptr)
				{
					*OutError = TEXT("Relative path must not contain '..' traversal segments");
				}
				return false;
			}
		}

		FString FullRoot = FPaths::ConvertRelativePathToFull(RootDir);
		FPaths::NormalizeDirectoryName(FullRoot);
		FPaths::CollapseRelativeDirectories(FullRoot);

		FString Candidate = FPaths::ConvertRelativePathToFull(FullRoot / CleanRel);
		FPaths::NormalizeFilename(Candidate);
		FPaths::CollapseRelativeDirectories(Candidate);

		if (!FPaths::IsUnderDirectory(Candidate, FullRoot))
		{
			if (OutError != nullptr)
			{
				*OutError = TEXT("Resolved path escapes allowed root directory");
			}
			return false;
		}

		OutFullPath = MoveTemp(Candidate);
		return true;
	}

	static void CodeModeEmitImpl(const FString& Value)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Result == nullptr || GActiveCodeMode.Request == nullptr)
		{
			return;
		}
		if (GActiveCodeMode.OutputChars + Value.Len() > GActiveCodeMode.Request->MaxOutputChars)
		{
			GActiveCodeMode.Result->bTruncated = true;
			return;
		}
		if (!GActiveCodeMode.Result->ResultPayload.IsEmpty())
		{
			GActiveCodeMode.Result->ResultPayload += TEXT("\n");
		}
		GActiveCodeMode.Result->ResultPayload += Value;
		GActiveCodeMode.OutputChars += Value.Len();
	}

	static void CodeModeSetResultJsonImpl(const FString& Json)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Result == nullptr || GActiveCodeMode.Request == nullptr)
		{
			return;
		}
		if (Json.Len() > GActiveCodeMode.Request->MaxOutputChars)
		{
			GActiveCodeMode.Result->ResultPayload = Json.Left(GActiveCodeMode.Request->MaxOutputChars);
			GActiveCodeMode.Result->bTruncated = true;
			return;
		}
		GActiveCodeMode.Result->ResultPayload = Json;
		GActiveCodeMode.OutputChars = Json.Len();
	}

	static FString CodeModeGetInputJsonImpl()
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr)
		{
			return FString();
		}
		return GActiveCodeMode.Request->InputJson;
	}

	static UWorld* CodeModeGetWorldImpl()
	{
		if (!GActiveCodeMode.bActive)
		{
			return nullptr;
		}
		return GActiveCodeMode.ResolvedWorld.Get();
	}

	static FString CodeModeGetWorldNameImpl()
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Result == nullptr)
		{
			return FString();
		}
		return GActiveCodeMode.Result->WorldName;
	}

	static FString CodeModeGetWorldTypeImpl()
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Result == nullptr)
		{
			return TEXT("None");
		}
		return GActiveCodeMode.Result->WorldType;
	}

	static bool CodeModeIsMutateAllowedImpl()
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr)
		{
			return false;
		}
		return GActiveCodeMode.Request->AccessMode == EAngelscriptCodeModeAccess::Mutate;
	}

	static bool CodeModeHasEngineNativeApiImpl()
	{
		return GAngelscriptHasLoadedEngineNativeBindingTables();
	}

	static double CodeModeGetElapsedMsImpl()
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.StartSeconds <= 0.0)
		{
			return 0.0;
		}
		return FMath::Max(0.0, (FPlatformTime::Seconds() - GActiveCodeMode.StartSeconds) * 1000.0);
	}

	static void CodeModeCollectGarbageImpl()
	{
		::CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	}

	static void CodeModeRecordCheckImpl(const FString& Name, bool bPassed, const FString& DetailJson)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Result == nullptr)
		{
			return;
		}
		FAngelscriptSnippetCheckRecord& Rec = GActiveCodeMode.Result->Checks.AddDefaulted_GetRef();
		Rec.Name = Name;
		Rec.bPassed = bPassed;
		Rec.DetailJson = DetailJson;
		if (!bPassed)
		{
			++GActiveCodeMode.Result->FailedCheckCount;
		}
	}

	static void CodeModeAssertImpl(bool bCondition, const FString& Message)
	{
		CodeModeRecordCheckImpl(Message.IsEmpty() ? TEXT("Assert") : Message, bCondition, FString());
		if (!bCondition)
		{
			if (asIScriptContext* Ctx = asGetActiveContext())
			{
				const FString ExcMsg = Message.IsEmpty()
					? TEXT("CodeMode::Assert failed")
					: FString::Printf(TEXT("CodeMode::Assert failed: %s"), *Message);
				Ctx->SetException(TCHAR_TO_UTF8(*ExcMsg));
			}
		}
	}

	static bool CodeModeWriteArtifactImpl(const FString& RelativePath, const FString& Content)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Result == nullptr)
		{
			return false;
		}
		FString FullPath;
		if (!FAngelscriptSnippetRunner::TryResolveSafeArtifactPath(GActiveCodeMode.Request->ArtifactRootDir, RelativePath, FullPath, nullptr))
		{
			return false;
		}
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullPath), true);
		if (!FFileHelper::SaveStringToFile(Content, *FullPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			return false;
		}
		GActiveCodeMode.Result->WrittenArtifacts.AddUnique(FullPath);
		return true;
	}

	static bool CodeModeAppendJsonlCheckpointImpl(const FString& RelativePath, const FString& JsonLine)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Result == nullptr)
		{
			return false;
		}
		FString FullPath;
		if (!FAngelscriptSnippetRunner::TryResolveSafeArtifactPath(GActiveCodeMode.Request->ArtifactRootDir, RelativePath, FullPath, nullptr))
		{
			return false;
		}
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullPath), true);
		IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
		TUniquePtr<IFileHandle> Handle(PlatformFile.OpenWrite(*FullPath, /*bAppend=*/true, /*bAllowRead=*/true));
		if (!Handle.IsValid())
		{
			return false;
		}
		FString Line = JsonLine;
		Line.ReplaceInline(TEXT("\r"), TEXT(" "));
		Line.ReplaceInline(TEXT("\n"), TEXT(" "));
		Line += TEXT("\n");
		const FTCHARToUTF8 Utf8(*Line);
		const bool bWrote = Handle->Write(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
		Handle->Flush(/*bFullFlush=*/true);
		if (bWrote)
		{
			GActiveCodeMode.Result->WrittenArtifacts.AddUnique(FullPath);
		}
		return bWrote;
	}

	static TArray<FString> CodeModeListCorpusFilesImpl(const FString& RelativeSubdir)
	{
		TArray<FString> OutFiles;
		const FString CorpusRoot = FAngelscriptSnippetRunner::GetCorpusRootDir();
		FString SearchDir = CorpusRoot;
		if (!RelativeSubdir.IsEmpty())
		{
			if (!TryResolveUnderRoot(CorpusRoot, RelativeSubdir, SearchDir, nullptr))
			{
				return OutFiles;
			}
		}
		TArray<FString> Found;
		IFileManager::Get().FindFilesRecursive(Found, *SearchDir, TEXT("*.as"), true, false);
		Found.Sort();
		FString NormalizedRoot = CorpusRoot;
		FPaths::NormalizeDirectoryName(NormalizedRoot);
		for (FString& FullPath : Found)
		{
			FPaths::NormalizeFilename(FullPath);
			FString Rel = FullPath;
			FPaths::MakePathRelativeTo(Rel, *(NormalizedRoot + TEXT("/")));
			OutFiles.Add(MoveTemp(Rel));
		}
		return OutFiles;
	}

	static FString CodeModeReadCorpusFileImpl(const FString& RelativePath)
	{
		const FString CorpusRoot = FAngelscriptSnippetRunner::GetCorpusRootDir();
		FString FullPath;
		if (!TryResolveUnderRoot(CorpusRoot, RelativePath, FullPath, nullptr))
		{
			return FString();
		}
		FString Content;
		if (!FFileHelper::LoadFileToString(Content, *FullPath))
		{
			return FString();
		}
		return Content;
	}

	static FString CodeModeEvalInternal(
		const FString& Source,
		bool bFullSource,
		bool bCompileOnly,
		bool bMutate,
		const FString& InputJson,
		int32 TimeoutMs,
		int32 MaxSteps)
	{
		FAngelscriptSnippetResult ChildResult;
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Engine == nullptr || GActiveCodeMode.Request == nullptr)
		{
			ChildResult.ResultCode = EAngelscriptSnippetResultCode::InvalidRequest;
			ChildResult.ErrorMessage = TEXT("EvalSnippet requires an active Code Mode execution context.");
			return FAngelscriptSnippetRunner::ResultToJson(ChildResult);
		}

		if (GActiveCodeMode.NestingDepth >= MaxEvalNestingDepth)
		{
			ChildResult.ResultCode = EAngelscriptSnippetResultCode::EngineBusy;
			ChildResult.ErrorMessage = FString::Printf(
				TEXT("EvalSnippet nesting depth limit (%d) exceeded."),
				MaxEvalNestingDepth);
			return FAngelscriptSnippetRunner::ResultToJson(ChildResult);
		}

		FAngelscriptSnippetRequest ChildReq = FAngelscriptSnippetRequest::ForCodeMode(
			Source,
			bFullSource ? EAngelscriptSnippetSourceMode::FullSource : EAngelscriptSnippetSourceMode::Statements,
			bMutate ? EAngelscriptCodeModeAccess::Mutate : EAngelscriptCodeModeAccess::ReadOnly);
		UWorld* LiveWorld = GActiveCodeMode.ResolvedWorld.Get();
		ChildReq.WorldContextObject = LiveWorld != nullptr
			? static_cast<UObject*>(LiveWorld)
			: nullptr;
		ChildReq.bCompileOnly = bCompileOnly;
		ChildReq.InputJson = InputJson;
		ChildReq.ArtifactRootDir = GActiveCodeMode.Request->ArtifactRootDir;
		ChildReq.SessionId = GActiveCodeMode.Request->SessionId;
		ChildReq.TimeoutMs = TimeoutMs > 0 ? TimeoutMs : 3000;
		ChildReq.MaxSteps = MaxSteps > 0 ? MaxSteps : 500000;

		// Inherit remaining timeout budget when outer request has a finite timeout
		if (GActiveCodeMode.DeadlineSeconds > 0.0)
		{
			const double ElapsedSec = FPlatformTime::Seconds() - GActiveCodeMode.StartSeconds;
			const double RemainingSec = GActiveCodeMode.DeadlineSeconds - ElapsedSec;
			if (RemainingSec <= 0.0)
			{
				ChildResult.ResultCode = EAngelscriptSnippetResultCode::TimedOut;
				ChildResult.ErrorMessage = TEXT("Outer Code Mode execution timeout budget already exhausted.");
				return FAngelscriptSnippetRunner::ResultToJson(ChildResult);
			}
			const int32 RemainingMs = FMath::Max(1, static_cast<int32>(RemainingSec * 1000.0));
			ChildReq.TimeoutMs = FMath::Min(ChildReq.TimeoutMs, RemainingMs);
		}

		ChildResult = FAngelscriptSnippetRunner::Execute(*GActiveCodeMode.Engine, ChildReq);
		return FAngelscriptSnippetRunner::ResultToJson(ChildResult);
	}

	static FString CodeModeEvalCompileOnlyImpl(const FString& Source, bool bFullSource)
	{
		return CodeModeEvalInternal(Source, bFullSource, true, false, FString(), 3000, 500000);
	}

	static FString CodeModeEvalSnippetImpl(
		const FString& Source,
		bool bFullSource,
		bool bMutate,
		const FString& InputJson,
		int32 TimeoutMs,
		int32 MaxSteps)
	{
		return CodeModeEvalInternal(Source, bFullSource, false, bMutate, InputJson, TimeoutMs, MaxSteps);
	}

	static void CodeModeSessionSetImpl(const FString& Key, const FString& Value)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Request->SessionId.IsEmpty())
		{
			return;
		}
		FScopeLock Lock(&GSessionLock);
		GCodeModeSessions.FindOrAdd(GActiveCodeMode.Request->SessionId).Values.Add(Key, Value);
	}

	static FString CodeModeSessionGetImpl(const FString& Key)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Request->SessionId.IsEmpty())
		{
			return FString();
		}
		FScopeLock Lock(&GSessionLock);
		if (const FCodeModeSessionState* State = GCodeModeSessions.Find(GActiveCodeMode.Request->SessionId))
		{
			if (const FString* Found = State->Values.Find(Key))
			{
				return *Found;
			}
		}
		return FString();
	}

	static bool CodeModeSessionHasImpl(const FString& Key)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Request->SessionId.IsEmpty())
		{
			return false;
		}
		FScopeLock Lock(&GSessionLock);
		if (const FCodeModeSessionState* State = GCodeModeSessions.Find(GActiveCodeMode.Request->SessionId))
		{
			return State->Values.Contains(Key);
		}
		return false;
	}

	static void CodeModeSessionClearImpl()
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Request->SessionId.IsEmpty())
		{
			return;
		}
		FScopeLock Lock(&GSessionLock);
		GCodeModeSessions.Remove(GActiveCodeMode.Request->SessionId);
	}

	static TArray<FString> CodeModeSessionListKeysImpl()
	{
		TArray<FString> Keys;
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Request->SessionId.IsEmpty())
		{
			return Keys;
		}
		FScopeLock Lock(&GSessionLock);
		if (const FCodeModeSessionState* State = GCodeModeSessions.Find(GActiveCodeMode.Request->SessionId))
		{
			State->Values.GetKeys(Keys);
			Keys.Sort();
		}
		return Keys;
	}

	static FString CodeModeSessionGetStatsJsonImpl()
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Request->SessionId.IsEmpty())
		{
			return TEXT("{\"sessionId\":\"\",\"callCount\":0,\"totalMs\":0.0,\"keys\":[]}");
		}
		FScopeLock Lock(&GSessionLock);
		const FString& Sid = GActiveCodeMode.Request->SessionId;
		int32 Calls = 0;
		double TotalMs = 0.0;
		TArray<FString> Keys;
		if (const FCodeModeSessionState* State = GCodeModeSessions.Find(Sid))
		{
			Calls = State->CallCount;
			TotalMs = State->TotalMs;
			State->Values.GetKeys(Keys);
			Keys.Sort();
		}
		FString KeysJson = TEXT("[");
		for (int32 i = 0; i < Keys.Num(); ++i)
		{
			if (i > 0)
			{
				KeysJson += TEXT(",");
			}
			KeysJson += FString::Printf(TEXT("\"%s\""), *EscapeCodeModeJson(Keys[i]));
		}
		KeysJson += TEXT("]");
		return FString::Printf(
			TEXT("{\"sessionId\":\"%s\",\"callCount\":%d,\"totalMs\":%.3f,\"keys\":%s}"),
			*EscapeCodeModeJson(Sid),
			Calls,
			TotalMs,
			*KeysJson);
	}

	static bool CodeModeModifyImpl(UObject* Object)
	{
		if (Object == nullptr)
		{
			return false;
		}
		const bool bModified = Object->Modify();
		if (AActor* Actor = Cast<AActor>(Object))
		{
			if (USceneComponent* Root = Actor->GetRootComponent())
			{
				Root->Modify();
			}
		}
		return bModified;
	}

	static TArray<FString> CodeModeReflectionListPropertyNamesImpl(UObject* Object)
	{
		TArray<FString> OutNames;
		if (Object == nullptr || Object->GetClass() == nullptr)
		{
			return OutNames;
		}
		for (TFieldIterator<FProperty> It(Object->GetClass()); It; ++It)
		{
			if (const FProperty* Prop = *It)
			{
				OutNames.Add(Prop->GetName());
			}
		}
		return OutNames;
	}

	static FString CodeModeReflectionGetPropertyTextImpl(UObject* Object, const FString& PropertyName)
	{
		if (Object == nullptr || Object->GetClass() == nullptr || PropertyName.IsEmpty())
		{
			return FString();
		}
		FProperty* Prop = Object->GetClass()->FindPropertyByName(FName(*PropertyName));
		if (Prop == nullptr)
		{
			return FString();
		}
		FString OutValue;
		Prop->ExportTextItem_Direct(OutValue, Prop->ContainerPtrToValuePtr<void>(Object), nullptr, Object, PPF_None);
		return OutValue;
	}

	static bool CodeModeReflectionSetPropertyTextImpl(UObject* Object, const FString& PropertyName, const FString& TextValue)
	{
		if (!CodeModeIsMutateAllowedImpl())
		{
			return false;
		}
		if (Object == nullptr || Object->GetClass() == nullptr || PropertyName.IsEmpty())
		{
			return false;
		}
		FProperty* Prop = Object->GetClass()->FindPropertyByName(FName(*PropertyName));
		if (Prop == nullptr)
		{
			return false;
		}
		const TCHAR* ParseResult = Prop->ImportText_Direct(*TextValue, Prop->ContainerPtrToValuePtr<void>(Object), Object, PPF_None);
		return ParseResult != nullptr;
	}

	static const FAngelscriptBind GCodeModeNamespaceBind(
		TEXT("CodeMode.Namespace"),
		EAngelscriptBindPhase::PostReflectionBindings,
		[](FAngelscriptBinds& Binds)
		{
			{
				FAngelscriptBinds::FNamespace Ns(Binds, "CodeMode");
				Binds.BindGlobalFunctionForTarget("void Emit(const FString& Value)", FUNC(CodeModeEmitImpl));
				Binds.BindGlobalFunctionForTarget("void SetResultJson(const FString& Json)", FUNC(CodeModeSetResultJsonImpl));
				Binds.BindGlobalFunctionForTarget("FString GetInputJson()", FUNC(CodeModeGetInputJsonImpl));
				Binds.BindGlobalFunctionForTarget("UWorld GetWorld()", FUNC(CodeModeGetWorldImpl));
				Binds.BindGlobalFunctionForTarget("FString GetWorldName()", FUNC(CodeModeGetWorldNameImpl));
				Binds.BindGlobalFunctionForTarget("FString GetWorldType()", FUNC(CodeModeGetWorldTypeImpl));
				Binds.BindGlobalFunctionForTarget("bool IsMutateAllowed()", FUNC(CodeModeIsMutateAllowedImpl));
				Binds.BindGlobalFunctionForTarget("bool HasEngineNativeApi()", FUNC(CodeModeHasEngineNativeApiImpl));
				Binds.BindGlobalFunctionForTarget("float64 GetElapsedMs()", FUNC(CodeModeGetElapsedMsImpl));
				Binds.BindGlobalFunctionForTarget("void CollectGarbage()", FUNC(CodeModeCollectGarbageImpl));
				Binds.BindGlobalFunctionForTarget("void RecordCheck(const FString& Name, bool bPassed, const FString& DetailJson = \"\")", FUNC(CodeModeRecordCheckImpl));
				Binds.BindGlobalFunctionForTarget("void Assert(bool bCondition, const FString& Message = \"\")", FUNC(CodeModeAssertImpl));
				Binds.BindGlobalFunctionForTarget("bool WriteArtifact(const FString& RelativePath, const FString& Content)", FUNC(CodeModeWriteArtifactImpl));
				Binds.BindGlobalFunctionForTarget("bool AppendJsonlCheckpoint(const FString& RelativePath, const FString& JsonLine)", FUNC(CodeModeAppendJsonlCheckpointImpl));
				Binds.BindGlobalFunctionForTarget("TArray<FString> ListCorpusFiles(const FString& RelativeSubdir = \"\")", FUNC(CodeModeListCorpusFilesImpl));
				Binds.BindGlobalFunctionForTarget("FString ReadCorpusFile(const FString& RelativePath)", FUNC(CodeModeReadCorpusFileImpl));
				Binds.BindGlobalFunctionForTarget("FString EvalCompileOnly(const FString& Source, bool bFullSource = true)", FUNC(CodeModeEvalCompileOnlyImpl));
				Binds.BindGlobalFunctionForTarget(
					"FString EvalSnippet(const FString& Source, bool bFullSource = true, bool bMutate = false, const FString& InputJson = \"\", int32 TimeoutMs = 3000, int32 MaxSteps = 500000)",
					FUNC(CodeModeEvalSnippetImpl));
				// Legacy aliases preserved for backward compatibility
				Binds.BindGlobalFunctionForTarget("void SessionSet(const FString& Key, const FString& Value)", FUNC(CodeModeSessionSetImpl));
				Binds.BindGlobalFunctionForTarget("FString SessionGet(const FString& Key)", FUNC(CodeModeSessionGetImpl));
				Binds.BindGlobalFunctionForTarget("bool SessionHas(const FString& Key)", FUNC(CodeModeSessionHasImpl));
				Binds.BindGlobalFunctionForTarget("void SessionClear()", FUNC(CodeModeSessionClearImpl));
				Binds.BindGlobalFunctionForTarget("bool Modify(UObject Object)", FUNC(CodeModeModifyImpl));
			}
			{
				FAngelscriptBinds::FNamespace Ns(Binds, "CodeMode::Session");
				Binds.BindGlobalFunctionForTarget("void Set(const FString& Key, const FString& Value)", FUNC(CodeModeSessionSetImpl));
				Binds.BindGlobalFunctionForTarget("FString Get(const FString& Key)", FUNC(CodeModeSessionGetImpl));
				Binds.BindGlobalFunctionForTarget("bool Has(const FString& Key)", FUNC(CodeModeSessionHasImpl));
				Binds.BindGlobalFunctionForTarget("void Clear()", FUNC(CodeModeSessionClearImpl));
				Binds.BindGlobalFunctionForTarget("TArray<FString> ListKeys()", FUNC(CodeModeSessionListKeysImpl));
				Binds.BindGlobalFunctionForTarget("FString GetStatsJson()", FUNC(CodeModeSessionGetStatsJsonImpl));
			}
			{
				FAngelscriptBinds::FNamespace Ns(Binds, "CodeMode::Reflection");
				Binds.BindGlobalFunctionForTarget("TArray<FString> ListPropertyNames(UObject Object)", FUNC(CodeModeReflectionListPropertyNamesImpl));
				Binds.BindGlobalFunctionForTarget("FString GetPropertyText(UObject Object, const FString& PropertyName)", FUNC(CodeModeReflectionGetPropertyTextImpl));
				Binds.BindGlobalFunctionForTarget("bool SetPropertyText(UObject Object, const FString& PropertyName, const FString& TextValue)", FUNC(CodeModeReflectionSetPropertyTextImpl));
			}
		});

#if !UE_BUILD_SHIPPING
	static TAutoConsoleVariable<int32> CVarCodeModeEnabled(
		TEXT("as.CodeMode.Enabled"),
#if WITH_EDITOR
		1,
#else
		0,
#endif
		TEXT("Enable AngelScript Code Mode transient sandbox evaluation in non-Shipping builds."));
#endif

	class FThreadScopedLogCapture final : public FOutputDevice
	{
	public:
		FThreadScopedLogCapture(FAngelscriptSnippetResult& InResult, int32 InMaxLines, int32 InMaxChars)
			: Result(InResult)
			, MaxLines(FMath::Max(1, InMaxLines))
			, MaxChars(FMath::Max(64, InMaxChars))
			, OwnerThreadId(FPlatformTLS::GetCurrentThreadId())
		{
		}

		void SetPaused(bool bInPaused)
		{
			bPaused = bInPaused;
		}

		virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			if (bPaused || FPlatformTLS::GetCurrentThreadId() != OwnerThreadId)
			{
				return;
			}
			const bool bIsCoreCategory = (Category == TEXT("Angelscript") || Category == TEXT("LogTemp"));
			const bool bIsElevatedVerbosity = (Verbosity <= ELogVerbosity::Display);
			if (!bIsCoreCategory && !bIsElevatedVerbosity)
			{
				return;
			}
			if (Result.CapturedLogs.Num() >= MaxLines)
			{
				Result.bTruncated = true;
				return;
			}
			FString Line = bIsCoreCategory
				? FString(V)
				: FString::Printf(TEXT("[%s] %s"), *Category.ToString(), V);
			if (TotalChars + Line.Len() > MaxChars)
			{
				const int32 Remaining = FMath::Max(0, MaxChars - TotalChars);
				if (Remaining > 0)
				{
					Result.CapturedLogs.Add(Line.Left(Remaining));
					TotalChars += Remaining;
				}
				Result.bTruncated = true;
				return;
			}
			TotalChars += Line.Len();
			Result.CapturedLogs.Add(MoveTemp(Line));
		}

	private:
		FAngelscriptSnippetResult& Result;
		int32 MaxLines;
		int32 MaxChars;
		uint32 OwnerThreadId;
		int32 TotalChars = 0;
		bool bPaused = false;
	};

	struct FExecutionGuardState
	{
		int32 StepCount = 0;
		int32 MaxSteps = 500000;
		double StartSeconds = 0.0;
		double DeadlineSeconds = 3.0;
		int32 LastRow = 0;
		bool bTimedOut = false;
	};

	static thread_local FExecutionGuardState* GActiveGuardState = nullptr;

	static void CodeModeLineCallback(asCContext* Ctx)
	{
		FExecutionGuardState* const State = GActiveGuardState;
		if (Ctx == nullptr || State == nullptr)
		{
			return;
		}
		++State->StepCount;
		State->LastRow = Ctx->GetLineNumber(0, nullptr, nullptr);
		if (State->MaxSteps > 0 && State->StepCount > State->MaxSteps)
		{
			State->bTimedOut = true;
			Ctx->Abort();
			return;
		}
		if (State->DeadlineSeconds > 0.0 && (State->StepCount & 63) == 0)
		{
			if ((FPlatformTime::Seconds() - State->StartSeconds) >= State->DeadlineSeconds)
			{
				State->bTimedOut = true;
				Ctx->Abort();
			}
		}
	}

	struct FSnippetIdentity
	{
		int32 Id = 0;
		FString LeafName;
		FString EntryPointName;
		FString EntryPointDeclaration;
	};

	FSnippetIdentity MakeSnippetIdentity(const FString& Label)
	{
		const int32 SnippetId = FPlatformAtomics::InterlockedIncrement(&GSnippetCounter);
		FString SanitizedLabel = Label;
		if (!SanitizedLabel.IsEmpty())
		{
			for (TCHAR& Character : SanitizedLabel)
			{
				if (!FChar::IsAlnum(Character) && Character != TEXT('_'))
				{
					Character = TEXT('_');
				}
			}
			SanitizedLabel = SanitizedLabel.TrimStartAndEnd();
		}

		FSnippetIdentity Identity;
		Identity.Id = SnippetId;
		Identity.EntryPointName = FString::Printf(TEXT("__SnippetMain_%03d"), SnippetId);
		Identity.EntryPointDeclaration = FString::Printf(TEXT("void %s()"), *Identity.EntryPointName);
		if (SanitizedLabel.IsEmpty())
		{
			Identity.LeafName = FString::Printf(TEXT("Snippet_%03d.as"), SnippetId);
			return Identity;
		}

		Identity.LeafName = FString::Printf(TEXT("Snippet_%03d_%s.as"), SnippetId, *SanitizedLabel);
		return Identity;
	}

	asIScriptFunction* FindEntryPoint(asIScriptModule& Module, const FString& EntryPointName, bool& bOutReturnsString)
	{
		bOutReturnsString = false;
		asIScriptFunction* Match = nullptr;
		const asITypeInfo* StringType = Module.GetEngine() != nullptr
			? Module.GetEngine()->GetTypeInfoByName("FString")
			: nullptr;
		const int32 StringTypeId = StringType != nullptr ? StringType->GetTypeId() : -1;

		for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
		{
			asIScriptFunction* Function = Module.GetFunctionByIndex(Index);
			if (Function == nullptr || Function->GetObjectType() != nullptr
				|| Function->GetNamespace()[0] != '\0'
				|| EntryPointName != UTF8_TO_TCHAR(Function->GetName())
				|| Function->GetParamCount() != 0)
			{
				continue;
			}
			const int32 RetTypeId = Function->GetReturnTypeId();
			const bool bIsVoid = (RetTypeId == asTYPEID_VOID);
			const bool bIsString = (StringTypeId >= 0 && RetTypeId == StringTypeId);
			if (!bIsVoid && !bIsString)
			{
				continue;
			}
			if (Match != nullptr)
			{
				return nullptr;
			}
			Match = Function;
			bOutReturnsString = bIsString;
		}
		return Match;
	}

	static bool HasFunctionPointerEscape(asIScriptModule& Module)
	{
		const asUINT FnCount = Module.GetFunctionCount();
		for (asUINT i = 0; i < FnCount; ++i)
		{
			asIScriptFunction* const Fn = Module.GetFunctionByIndex(i);
			if (Fn == nullptr)
			{
				continue;
			}
			asUINT Length = 0;
			asDWORD* const Bytecode = Fn->GetByteCode(&Length);
			if (Bytecode == nullptr || Length == 0)
			{
				continue;
			}
			asUINT Pos = 0;
			while (Pos < Length)
			{
				const asEBCInstr Op = static_cast<asEBCInstr>(*reinterpret_cast<const asBYTE*>(Bytecode + Pos));
				if (Op == asBC_FuncPtr)
				{
					const asCScriptFunction* const TargetFn = reinterpret_cast<const asCScriptFunction*>(asBC_PTRARG(Bytecode + Pos));
					if (TargetFn != nullptr && TargetFn->module == &Module)
					{
						return true;
					}
				}
				const asUINT Size = static_cast<asUINT>(asBCTypeSize[asBCInfo[Op].type]);
				Pos += FMath::Max<asUINT>(1, Size);
			}
		}
		return false;
	}

	static int32 CountLingeringModuleRefs(FAngelscriptEngine& Engine, const FString& ModuleName)
	{
		asIScriptEngine* const ScriptEngine = Engine.GetScriptEngine();
		if (ScriptEngine == nullptr || ModuleName.IsEmpty())
		{
			return 0;
		}
		ScriptEngine->GarbageCollect(asGC_FULL_CYCLE);
		int32 Lingering = 0;
		TSharedPtr<FAngelscriptModuleDesc> ModDesc = Engine.GetModule(ModuleName);
		asIScriptModule* const Mod = ModDesc.IsValid() ? ModDesc->ScriptModule : nullptr;
		if (Mod != nullptr)
		{
			const asCModule* const InternalMod = static_cast<const asCModule*>(Mod);
			// Count any module functions with refs above the normal published baseline of 2 (asCModule + asCDefinitions)
			const asUINT FnCount = Mod->GetFunctionCount();
			for (asUINT i = 0; i < FnCount; ++i)
			{
				if (asIScriptFunction* Fn = Mod->GetFunctionByIndex(i))
				{
					asCScriptFunction* const InternalFn = static_cast<asCScriptFunction*>(Fn);
					const int32 RefCount = InternalFn->GetRefCount();
					if (RefCount > 2)
					{
						Lingering += (RefCount - 2);
					}
				}
			}
			(void)InternalMod;
		}
		return Lingering;
	}

	static FString WorldTypeToString(EWorldType::Type WorldType)
	{
		switch (WorldType)
		{
			case EWorldType::Editor: return TEXT("Editor");
			case EWorldType::PIE: return TEXT("PIE");
			case EWorldType::Game: return TEXT("Game");
			case EWorldType::EditorPreview: return TEXT("EditorPreview");
			case EWorldType::GamePreview: return TEXT("GamePreview");
			default: return TEXT("None");
		}
	}

	FString MakeVirtualPath(const FSnippetIdentity& Identity)
	{
		const FAngelscriptVirtualPath VirtualPath = FAngelscriptVirtualPath::FromMemoryRelativePath(
			TEXT("Immediate"),
			Identity.LeafName);
		return VirtualPath.ToString();
	}

	static FString CollectAutoImportHeader(FAngelscriptEngine& Engine, int32& OutPrependedLines)
	{
		OutPrependedLines = 0;
		asIScriptEngine* const ScriptEngine = Engine.GetScriptEngine();
		if (ScriptEngine == nullptr)
		{
			return FString();
		}
		TArray<FString> LibModuleNames;
		const asUINT ModCount = ScriptEngine->GetModuleCount();
		for (asUINT i = 0; i < ModCount; ++i)
		{
			asIScriptModule* const Mod = ScriptEngine->GetModuleByIndex(i);
			if (Mod == nullptr || Mod->GetName() == nullptr)
			{
				continue;
			}
			if (FCStringAnsi::Strstr(Mod->GetName(), "CodeModeLib.") == nullptr)
			{
				continue;
			}
			LibModuleNames.AddUnique(UTF8_TO_TCHAR(Mod->GetName()));
		}
		LibModuleNames.Sort();
		FString Header;
		for (const FString& ModName : LibModuleNames)
		{
			// Auto-discovery across script modules replaces retired import directives.
			++OutPrependedLines;
		}
		return Header;
	}

	FString MakeSourceText(
		const FAngelscriptSnippetRequest& Request,
		const FSnippetIdentity& Identity,
		const FString& AutoImportHeader)
	{
		if (Request.SourceMode == EAngelscriptSnippetSourceMode::FullSource)
		{
			return AutoImportHeader + Request.SourceText;
		}

		return FString::Printf(
			TEXT("%svoid %s()\n{\n%s\n}\n"),
			*AutoImportHeader,
			*Identity.EntryPointName,
			*Request.SourceText);
	}

	int32 ToUserRow(EAngelscriptSnippetSourceMode SourceMode, int32 Row, int32 AutoImportLineOffset = 0)
	{
		if (Row <= 0)
		{
			return Row;
		}

		const int32 BaseOffset = AutoImportLineOffset
			+ (SourceMode == EAngelscriptSnippetSourceMode::Statements ? StatementModeLineOffset : 0);
		if (BaseOffset > 0)
		{
			return FMath::Max(1, Row - BaseOffset);
		}

		return Row;
	}

	void CollectDiagnostics(
		const FAngelscriptEngine& Engine,
		const FString& VirtualPath,
		EAngelscriptSnippetSourceMode SourceMode,
		int32 AutoImportLineOffset,
		TArray<FAngelscriptSnippetDiagnostic>& OutDiagnostics)
	{
		const FAngelscriptEngine::FDiagnostics* Diagnostics = Engine.Diagnostics.Find(VirtualPath);
		if (Diagnostics == nullptr || Diagnostics->Diagnostics.IsEmpty())
		{
			Diagnostics = Engine.Diagnostics.Find(FString());
		}
		if (Diagnostics == nullptr)
		{
			return;
		}

		for (const FAngelscriptEngine::FDiagnostic& Diagnostic : Diagnostics->Diagnostics)
		{
			FAngelscriptSnippetDiagnostic& OutDiagnostic = OutDiagnostics.AddDefaulted_GetRef();
			OutDiagnostic.Section = VirtualPath;
			OutDiagnostic.Row = Diagnostic.Row;
			OutDiagnostic.Column = Diagnostic.Column;
			OutDiagnostic.bIsError = Diagnostic.bIsError;
			OutDiagnostic.bIsInfo = Diagnostic.bIsInfo;
			OutDiagnostic.Message = Diagnostic.Message;
			OutDiagnostic.UserRow = ToUserRow(SourceMode, Diagnostic.Row, AutoImportLineOffset);
		}
	}

	void DiscardModuleIfRequested(FAngelscriptEngine& Engine, const FAngelscriptSnippetRequest& Request, const FString& ModuleName)
	{
		if (!ModuleName.IsEmpty() && Request.bDiscardModuleAfterExecute && !Request.bKeepModuleForDebugging)
		{
			Engine.DiscardModule(*ModuleName);
		}
	}

	void RemoveSnippetDiagnostics(FAngelscriptEngine& Engine, const FString& VirtualPath)
	{
		Engine.Diagnostics.Remove(VirtualPath);
	}

	void FillExceptionResult(
		asIScriptContext& Context,
		EAngelscriptSnippetSourceMode SourceMode,
		int32 AutoImportLineOffset,
		FAngelscriptSnippetResult& Result)
	{
		Result.ResultCode = Result.FailedCheckCount > 0
			? EAngelscriptSnippetResultCode::AssertionFailed
			: EAngelscriptSnippetResultCode::ExecutionException;
		Result.ExceptionMessage = Context.GetExceptionString() != nullptr
			? UTF8_TO_TCHAR(Context.GetExceptionString())
			: TEXT("");

		const char* SectionName = nullptr;
		const int32 ExceptionLine = Context.GetExceptionLineNumber(nullptr, &SectionName);
		Result.ExceptionSection = SectionName != nullptr ? UTF8_TO_TCHAR(SectionName) : TEXT("");
		Result.ExceptionLine = ToUserRow(SourceMode, ExceptionLine, AutoImportLineOffset);
		Result.ErrorMessage = Result.ExceptionMessage;
	}

	FString ResolveConsoleSnippetPath(const FString& InputPath)
	{
		const FString TrimmedPath = InputPath.TrimQuotes();
		if (FPaths::IsRelative(TrimmedPath))
		{
			return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), TrimmedPath);
		}

		return FPaths::ConvertRelativePathToFull(TrimmedPath);
	}

	void WriteSnippetResultToConsole(const FAngelscriptSnippetResult& Result, FOutputDevice& OutputDevice)
	{
		if (Result.bSucceeded)
		{
			OutputDevice.Logf(
				TEXT("Angelscript snippet succeeded: %s (%s) [%.2fms]"),
				*Result.VirtualPath,
				*Result.ModuleName,
				Result.TotalMs);
			if (!Result.ResultPayload.IsEmpty())
			{
				OutputDevice.Logf(TEXT("%s"), *Result.ResultPayload);
			}
			return;
		}

		OutputDevice.Logf(
			TEXT("Angelscript snippet failed: %s (%s)"),
			*Result.ErrorMessage,
			*Result.VirtualPath);
		for (const FAngelscriptSnippetDiagnostic& Diagnostic : Result.Diagnostics)
		{
			OutputDevice.Logf(
				TEXT("%s(%d:%d): %s"),
				*Diagnostic.Section,
				Diagnostic.UserRow,
				Diagnostic.Column,
				*Diagnostic.Message);
		}
	}

	void ExecuteSnippetFileConsoleCommand(const TArray<FString>& Args, FOutputDevice& OutputDevice)
	{
		if (Args.Num() == 0 || Args[0].TrimStartAndEnd().IsEmpty())
		{
			OutputDevice.Logf(TEXT("as.Snippet.ExecuteFile failed: missing file path."));
			return;
		}

		const FString Filename = ResolveConsoleSnippetPath(Args[0]);
		FString SourceText;
		if (!FFileHelper::LoadFileToString(SourceText, *Filename))
		{
			OutputDevice.Logf(TEXT("as.Snippet.ExecuteFile failed to read: %s"), *Filename);
			return;
		}

		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetCurrentEngine();
		if (Engine == nullptr && FAngelscriptEngine::IsInitialized())
		{
			Engine = &FAngelscriptEngine::Get();
		}
		if (Engine == nullptr)
		{
			OutputDevice.Logf(TEXT("as.Snippet.ExecuteFile failed: Angelscript engine is not initialized."));
			return;
		}

		FAngelscriptSnippetRequest Request;
		Request.SourceText = MoveTemp(SourceText);
		Request.SourceMode = EAngelscriptSnippetSourceMode::Statements;
		Request.Label = FPaths::GetBaseFilename(Filename);
		const FAngelscriptSnippetResult Result = FAngelscriptSnippetRunner::Execute(*Engine, Request);
		WriteSnippetResultToConsole(Result, OutputDevice);
	}

#if !UE_BUILD_SHIPPING
	FAutoConsoleCommand GExecuteSnippetFileCommand(
		TEXT("as.Snippet.ExecuteFile"),
		TEXT("Execute an Angelscript statement snippet from a file. Usage: as.Snippet.ExecuteFile <path>"),
		FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(&ExecuteSnippetFileConsoleCommand));
#endif
}

void FAngelscriptSnippetRunner::RegisterExecutionHook(IAngelscriptCodeModeExecutionHook* Hook)
{
	FScopeLock Lock(&AngelscriptSnippet_Private::GHookLock);
	AngelscriptSnippet_Private::GExecutionHook = Hook;
}

void FAngelscriptSnippetRunner::UnregisterExecutionHook(IAngelscriptCodeModeExecutionHook* Hook)
{
	FScopeLock Lock(&AngelscriptSnippet_Private::GHookLock);
	if (AngelscriptSnippet_Private::GExecutionHook == Hook)
	{
		AngelscriptSnippet_Private::GExecutionHook = nullptr;
	}
}

void FAngelscriptSnippetRunner::ClearSession(const FString& SessionId)
{
	FScopeLock Lock(&AngelscriptSnippet_Private::GSessionLock);
	AngelscriptSnippet_Private::GCodeModeSessions.Remove(SessionId);
}

void FAngelscriptSnippetRunner::ClearAllSessions()
{
	FScopeLock Lock(&AngelscriptSnippet_Private::GSessionLock);
	AngelscriptSnippet_Private::GCodeModeSessions.Empty();
}

bool FAngelscriptSnippetRunner::TryResolveSafeArtifactPath(
	const FString& ArtifactRootDir,
	const FString& RelativePath,
	FString& OutFullPath,
	FString* OutError)
{
	return AngelscriptSnippet_Private::TryResolveUnderRoot(ArtifactRootDir, RelativePath, OutFullPath, OutError);
}

FString FAngelscriptSnippetRunner::GetActiveArtifactRootDir()
{
	using namespace AngelscriptSnippet_Private;
	if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr)
	{
		return FString();
	}
	return GActiveCodeMode.Request->ArtifactRootDir;
}

void FAngelscriptSnippetRunner::RecordWrittenArtifact(const FString& FullPath)
{
	using namespace AngelscriptSnippet_Private;
	if (GActiveCodeMode.bActive && GActiveCodeMode.Result != nullptr && !FullPath.IsEmpty())
	{
		GActiveCodeMode.Result->WrittenArtifacts.AddUnique(FullPath);
	}
}

void FAngelscriptSnippetRunner::SetActiveWorld(UWorld* NewWorld)
{
	using namespace AngelscriptSnippet_Private;
	if (GActiveCodeMode.bActive)
	{
		GActiveCodeMode.ResolvedWorld = NewWorld;
		if (GActiveCodeMode.Engine != nullptr)
		{
			GActiveCodeMode.Engine->SetCurrentWorldContextObject(NewWorld);
		}
		if (GActiveCodeMode.Result != nullptr)
		{
			if (NewWorld != nullptr)
			{
				GActiveCodeMode.Result->WorldName = NewWorld->GetName();
				GActiveCodeMode.Result->WorldType = WorldTypeToString(NewWorld->WorldType);
			}
			else
			{
				GActiveCodeMode.Result->WorldName.Reset();
				GActiveCodeMode.Result->WorldType = TEXT("None");
			}
		}
	}
}

FString FAngelscriptSnippetRunner::GetCorpusRootDir()
{
	FScopeLock Lock(&AngelscriptSnippet_Private::GCorpusRootLock);
	if (!AngelscriptSnippet_Private::GCorpusRootOverride.IsEmpty())
	{
		return AngelscriptSnippet_Private::GCorpusRootOverride;
	}
	FString EnvRoot = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_CORPUS_ROOT"));
	if (!EnvRoot.IsEmpty())
	{
		FPaths::NormalizeDirectoryName(EnvRoot);
		return EnvRoot;
	}
	FString DefaultRoot = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectPluginsDir() / TEXT("Angelscript/Tests/TestCode"));
	FPaths::NormalizeDirectoryName(DefaultRoot);
	return DefaultRoot;
}

void FAngelscriptSnippetRunner::SetCorpusRootDirOverride(const FString& DirectoryPath)
{
	FScopeLock Lock(&AngelscriptSnippet_Private::GCorpusRootLock);
	AngelscriptSnippet_Private::GCorpusRootOverride = DirectoryPath;
}

bool FAngelscriptSnippetRunner::LoadLibraryRoot(
	FAngelscriptEngine& Engine,
	const FString& DirectoryPath,
	TArray<FString>* OutLoadedModules,
	FString* OutError)
{
	FString FullDir = FPaths::ConvertRelativePathToFull(DirectoryPath);
	FPaths::NormalizeDirectoryName(FullDir);
	if (!IFileManager::Get().DirectoryExists(*FullDir))
	{
		if (OutError != nullptr)
		{
			*OutError = FString::Printf(TEXT("Library root does not exist: %s"), *FullDir);
		}
		return false;
	}

	TArray<FString> ScriptFiles;
	IFileManager::Get().FindFilesRecursive(ScriptFiles, *FullDir, TEXT("*.as"), true, false);
	ScriptFiles.Sort();
	if (ScriptFiles.IsEmpty())
	{
		return true;
	}

	FAngelscriptEngineScope EngineScope(Engine, nullptr);
	TArray<FAngelscriptSource> LibSources;
	LibSources.Reserve(ScriptFiles.Num());
	for (FString& FilePath : ScriptFiles)
	{
		FPaths::NormalizeFilename(FilePath);
		FString SourceText;
		if (!FFileHelper::LoadFileToString(SourceText, *FilePath))
		{
			if (OutError != nullptr)
			{
				*OutError = FString::Printf(TEXT("Failed to read library file: %s"), *FilePath);
			}
			return false;
		}
		FString RelPath = FilePath;
		FPaths::MakePathRelativeTo(RelPath, *(FullDir + TEXT("/")));
		const FAngelscriptVirtualPath VirtualPath = FAngelscriptVirtualPath::FromMemoryRelativePath(
			TEXT("CodeModeLib"),
			RelPath);
		FAngelscriptSource Source;
		FString SourceErr;
		if (!FAngelscriptSource::TryFromMemorySource(VirtualPath.ToString(), SourceText, Source, &SourceErr))
		{
			if (OutError != nullptr)
			{
				*OutError = SourceErr;
			}
			return false;
		}
		LibSources.Add(MoveTemp(Source));
	}

	TArray<FAngelscriptRawModuleBuildInput> LibInputs;
	LibInputs.Reserve(LibSources.Num());
	for (const FAngelscriptSource& LibSource : LibSources)
	{
		LibInputs.Add(FAngelscriptRawModuleBuildInput{ &LibSource, false });
	}

	TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile;
	FString ShellError;
	if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(LibInputs, nullptr, ModulesToCompile, ShellError))
	{
		if (OutError != nullptr)
		{
			*OutError = FString::Printf(TEXT("Failed to prepare library root: %s (%s)"), *FullDir, *ShellError);
		}
		return false;
	}

	TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
	const ECompileResult CompileResult = Engine.CompileModules(ECompileType::SoftReloadOnly, ModulesToCompile, CompiledModules);
	if (CompileResult != ECompileResult::FullyHandled && CompileResult != ECompileResult::PartiallyHandled)
	{
		if (OutError != nullptr)
		{
			FString Detail;
			for (const TPair<FString, FAngelscriptEngine::FDiagnostics>& Pair : Engine.Diagnostics)
			{
				for (const FAngelscriptEngine::FDiagnostic& Diag : Pair.Value.Diagnostics)
				{
					if (Diag.bIsError)
					{
						Detail += FString::Printf(TEXT("\n  %s(%d:%d): %s"), *Pair.Key, Diag.Row, Diag.Column, *Diag.Message);
					}
				}
			}
			*OutError = FString::Printf(TEXT("Failed to compile library root: %s%s"), *FullDir, *Detail);
		}
		return false;
	}

	if (OutLoadedModules != nullptr)
	{
		for (const TSharedRef<FAngelscriptModuleDesc>& Mod : CompiledModules)
		{
			OutLoadedModules->Add(Mod->ModuleName);
		}
	}
	return true;
}

FString FAngelscriptSnippetRunner::ResultToJson(const FAngelscriptSnippetResult& Result)
{
	using namespace AngelscriptSnippet_Private;

	FString Out;
	Out.Reserve(1024);
	Out += TEXT("{");
	Out += FString::Printf(TEXT("\"bSucceeded\":%s,"), Result.bSucceeded ? TEXT("true") : TEXT("false"));
	Out += FString::Printf(TEXT("\"resultCode\":\"%s\","), ResultCodeToString(Result.ResultCode));
	Out += FString::Printf(TEXT("\"moduleName\":\"%s\","), *EscapeCodeModeJson(Result.ModuleName));
	Out += FString::Printf(TEXT("\"errorMessage\":\"%s\","), *EscapeCodeModeJson(Result.ErrorMessage));
	Out += FString::Printf(TEXT("\"exceptionMessage\":\"%s\","), *EscapeCodeModeJson(Result.ExceptionMessage));
	Out += FString::Printf(TEXT("\"exceptionLine\":%d,"), Result.ExceptionLine);
	Out += FString::Printf(TEXT("\"resultPayload\":\"%s\","), *EscapeCodeModeJson(Result.ResultPayload));
	Out += FString::Printf(TEXT("\"bTruncated\":%s,"), Result.bTruncated ? TEXT("true") : TEXT("false"));
	Out += FString::Printf(TEXT("\"executedSteps\":%d,"), Result.ExecutedSteps);
	Out += FString::Printf(TEXT("\"worldName\":\"%s\","), *EscapeCodeModeJson(Result.WorldName));
	Out += FString::Printf(TEXT("\"worldType\":\"%s\","), *EscapeCodeModeJson(Result.WorldType));
	Out += FString::Printf(TEXT("\"lingeringExternalRefCount\":%d,"), Result.LingeringExternalRefCount);
	Out += FString::Printf(
		TEXT("\"timing\":{\"preprocessMs\":%.3f,\"compileMs\":%.3f,\"executeMs\":%.3f,\"totalMs\":%.3f},"),
		Result.PreprocessMs,
		Result.CompileMs,
		Result.ExecuteMs,
		Result.TotalMs);
	Out += FString::Printf(
		TEXT("\"session\":{\"callCount\":%d,\"totalMs\":%.3f,\"keys\":["),
		Result.SessionCallCount,
		Result.SessionTotalMs);
	for (int32 i = 0; i < Result.SessionKeys.Num(); ++i)
	{
		if (i > 0)
		{
			Out += TEXT(",");
		}
		Out += FString::Printf(TEXT("\"%s\""), *EscapeCodeModeJson(Result.SessionKeys[i]));
	}
	Out += TEXT("]},");

	Out += TEXT("\"diagnostics\":[");
	for (int32 i = 0; i < Result.Diagnostics.Num(); ++i)
	{
		const FAngelscriptSnippetDiagnostic& D = Result.Diagnostics[i];
		if (i > 0)
		{
			Out += TEXT(",");
		}
		Out += FString::Printf(
			TEXT("{\"userRow\":%d,\"row\":%d,\"column\":%d,\"bIsError\":%s,\"message\":\"%s\"}"),
			D.UserRow,
			D.Row,
			D.Column,
			D.bIsError ? TEXT("true") : TEXT("false"),
			*EscapeCodeModeJson(D.Message));
	}
	Out += TEXT("],");

	Out += FString::Printf(TEXT("\"failedCheckCount\":%d,\"checks\":["), Result.FailedCheckCount);
	for (int32 i = 0; i < Result.Checks.Num(); ++i)
	{
		const FAngelscriptSnippetCheckRecord& C = Result.Checks[i];
		if (i > 0)
		{
			Out += TEXT(",");
		}
		Out += FString::Printf(
			TEXT("{\"name\":\"%s\",\"bPassed\":%s,\"detailJson\":\"%s\"}"),
			*EscapeCodeModeJson(C.Name),
			C.bPassed ? TEXT("true") : TEXT("false"),
			*EscapeCodeModeJson(C.DetailJson));
	}
	Out += TEXT("],");

	Out += TEXT("\"writtenArtifacts\":[");
	for (int32 i = 0; i < Result.WrittenArtifacts.Num(); ++i)
	{
		if (i > 0)
		{
			Out += TEXT(",");
		}
		Out += FString::Printf(TEXT("\"%s\""), *EscapeCodeModeJson(Result.WrittenArtifacts[i]));
	}
	Out += TEXT("],");

	Out += TEXT("\"capturedLogs\":[");
	for (int32 i = 0; i < Result.CapturedLogs.Num(); ++i)
	{
		if (i > 0)
		{
			Out += TEXT(",");
		}
		Out += FString::Printf(TEXT("\"%s\""), *EscapeCodeModeJson(Result.CapturedLogs[i]));
	}
	Out += TEXT("]}");
	return Out;
}

FAngelscriptSnippetResult FAngelscriptSnippetRunner::Execute(FAngelscriptEngine& Engine, const FAngelscriptSnippetRequest& Request)
{
	using namespace AngelscriptSnippet_Private;

	const double TotalStartSeconds = FPlatformTime::Seconds();
	FAngelscriptSnippetResult Result;

	ON_SCOPE_EXIT
	{
		Result.TotalMs = FMath::Max(0.0, (FPlatformTime::Seconds() - TotalStartSeconds) * 1000.0);
		if (!Request.SessionId.IsEmpty())
		{
			FScopeLock Lock(&GSessionLock);
			FCodeModeSessionState& State = GCodeModeSessions.FindOrAdd(Request.SessionId);
			++State.CallCount;
			State.TotalMs += Result.TotalMs;
			Result.SessionCallCount = State.CallCount;
			Result.SessionTotalMs = State.TotalMs;
			State.Values.GetKeys(Result.SessionKeys);
			Result.SessionKeys.Sort();
		}
	};

#if UE_BUILD_SHIPPING
	Result.ResultCode = EAngelscriptSnippetResultCode::DisabledInShipping;
	Result.ErrorMessage = TEXT("Angelscript snippet execution is disabled in shipping builds.");
	return Result;
#else
	if (Request.bUseCodeModeGate && CVarCodeModeEnabled.GetValueOnAnyThread() == 0)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::DisabledByCVar;
		Result.ErrorMessage = TEXT("Angelscript Code Mode is disabled by as.CodeMode.Enabled=0.");
		return Result;
	}

	if (Request.SourceText.TrimStartAndEnd().IsEmpty())
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::InvalidRequest;
		Result.ErrorMessage = TEXT("Snippet source text is empty.");
		return Result;
	}

	// Resolve world identity echo
	UWorld* ResolvedWorld = Request.WorldContextObject != nullptr ? Request.WorldContextObject->GetWorld() : nullptr;
	if (ResolvedWorld == nullptr && Request.WorldContextObject != nullptr)
	{
		ResolvedWorld = Cast<UWorld>(Request.WorldContextObject);
	}
	if (ResolvedWorld != nullptr)
	{
		Result.WorldName = ResolvedWorld->GetName();
		Result.WorldType = WorldTypeToString(ResolvedWorld->WorldType);
	}
	else
	{
		Result.WorldType = TEXT("None");
	}

	const FSnippetIdentity Identity = MakeSnippetIdentity(Request.Label);
	Result.VirtualPath = MakeVirtualPath(Identity);
	Result.EntryPointDeclaration = Request.SourceMode == EAngelscriptSnippetSourceMode::Statements
		? Identity.EntryPointDeclaration
		: FString(TEXT("void Main()"));
	int32 AutoImportLineOffset = 0;
	const FString AutoImportHeader = CollectAutoImportHeader(Engine, AutoImportLineOffset);

	FAngelscriptSource Source;
	FString SourceError;
	if (!FAngelscriptSource::TryFromMemorySource(Result.VirtualPath, MakeSourceText(Request, Identity, AutoImportHeader), Source, &SourceError))
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::InvalidRequest;
		Result.ErrorMessage = SourceError;
		return Result;
	}
	Result.ModuleName = Source.ModuleName;

	const bool bHadEmptyDiagnosticsBucket = Engine.Diagnostics.Contains(FString());

	// Unified cleanup guard for all exit paths
	ON_SCOPE_EXIT
	{
		if (!Result.ModuleName.IsEmpty())
		{
			Result.LingeringExternalRefCount = CountLingeringModuleRefs(Engine, Result.ModuleName);
		}
		DiscardModuleIfRequested(Engine, Request, Result.ModuleName);
		RemoveSnippetDiagnostics(Engine, Result.VirtualPath);
		if (!bHadEmptyDiagnosticsBucket)
		{
			Engine.Diagnostics.Remove(FString());
		}
	};

	Engine.Diagnostics.Remove(Result.VirtualPath);
	FAngelscriptEngine::FDiagnostics& SnippetDiagnostics = Engine.Diagnostics.FindOrAdd(Result.VirtualPath);
	SnippetDiagnostics.Filename = Result.VirtualPath;
	SnippetDiagnostics.Diagnostics.Reset();
	SnippetDiagnostics.bHasEmittedAny = false;
	SnippetDiagnostics.bIsCompiling = true;

	// Enter engine scope BEFORE Preprocess() so #if EDITOR resolves deterministically
	TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile;
	{
		FAngelscriptEngineScope EngineScope(Engine, Request.WorldContextObject);

		const double PreprocessStart = FPlatformTime::Seconds();
		FAngelscriptRawModuleBuildInput SnippetInput{ &Source, false };
		FString ShellError;
		const bool bPrepared = FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
			MakeArrayView(&SnippetInput, 1), nullptr, ModulesToCompile, ShellError);
		Result.PreprocessMs = FMath::Max(0.0, (FPlatformTime::Seconds() - PreprocessStart) * 1000.0);
		if (!bPrepared || ModulesToCompile.IsEmpty())
		{
			Result.ResultCode = EAngelscriptSnippetResultCode::PreprocessFailed;
			Result.ErrorMessage = !ShellError.IsEmpty() ? ShellError : TEXT("Snippet preparation produced no module.");
			CollectDiagnostics(Engine, Result.VirtualPath, Request.SourceMode, AutoImportLineOffset, Result.Diagnostics);
			return Result;
		}

		const double CompileStart = FPlatformTime::Seconds();
		bool bCompileSucceeded = false;
		if (Request.bDisallowTypeDeclarations && ModulesToCompile.Num() == 1)
		{
			FString FastPathError;
			bCompileSucceeded = Engine.CompileTransientSnippetModule(ModulesToCompile[0], FastPathError);
		}
		else
		{
			TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
			const ECompileResult CompileResult = Engine.CompileModules(ECompileType::SoftReloadOnly, ModulesToCompile, CompiledModules);
			bCompileSucceeded = (CompileResult == ECompileResult::FullyHandled || CompileResult == ECompileResult::PartiallyHandled);
		}
		Result.CompileMs = FMath::Max(0.0, (FPlatformTime::Seconds() - CompileStart) * 1000.0);
		if (!bCompileSucceeded)
		{
			if (Request.bDisallowTypeDeclarations)
			{
				for (const TSharedRef<FAngelscriptModuleDesc>& Desc : ModulesToCompile)
				{
					if (!Desc->Classes.IsEmpty() || !Desc->Enums.IsEmpty() || !Desc->Delegates.IsEmpty())
					{
						Result.ResultCode = EAngelscriptSnippetResultCode::DisallowedDeclaration;
						Result.ErrorMessage = TEXT("Code Mode disallows declaring types (UCLASS/USTRUCT/UENUM/delegate/class) in transient snippets.");
						return Result;
					}
				}
			}
			Result.ResultCode = EAngelscriptSnippetResultCode::CompileFailed;
			Result.ErrorMessage = TEXT("Snippet compilation failed.");
			CollectDiagnostics(Engine, Result.VirtualPath, Request.SourceMode, AutoImportLineOffset, Result.Diagnostics);
			return Result;
		}
	}

	TSharedPtr<FAngelscriptModuleDesc> Module = Engine.GetModule(Result.ModuleName);
	if (!Module.IsValid() || Module->ScriptModule == nullptr)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::CompileFailed;
		Result.ErrorMessage = TEXT("Snippet module was not published after compilation.");
		CollectDiagnostics(Engine, Result.VirtualPath, Request.SourceMode, AutoImportLineOffset, Result.Diagnostics);
		return Result;
	}

	if (Request.bDisallowTypeDeclarations)
	{
		if (Module->ScriptModule->GetObjectTypeCount() > 0
			|| Module->ScriptModule->GetEnumCount() > 0
			|| Module->ScriptModule->GetTypedefCount() > 0)
		{
			Result.ResultCode = EAngelscriptSnippetResultCode::DisallowedDeclaration;
			Result.ErrorMessage = TEXT("Code Mode disallows declaring script classes, interfaces, enums, or funcdefs in transient snippets.");
			return Result;
		}
	}

	if (Request.bDisallowFunctionPointerEscape && HasFunctionPointerEscape(*Module->ScriptModule))
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::DisallowedEscape;
		Result.ErrorMessage = TEXT("Code Mode disallows capturing function pointers (@Func) targeting transient snippet functions.");
		return Result;
	}

	const FString EntryPointName = Request.SourceMode == EAngelscriptSnippetSourceMode::Statements
		? Identity.EntryPointName : FString(TEXT("Main"));
	bool bReturnsString = false;
	asIScriptFunction* EntryFunction = FindEntryPoint(*Module->ScriptModule, EntryPointName, bReturnsString);
	if (EntryFunction == nullptr)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::EntryPointMissing;
		Result.ErrorMessage = FString::Printf(TEXT("Snippet module does not define %s."), *Result.EntryPointDeclaration);
		return Result;
	}

	if (Request.bCompileOnly)
	{
		Result.bSucceeded = true;
		Result.ResultCode = EAngelscriptSnippetResultCode::Succeeded;
		return Result;
	}

	const bool bSuspendEditorLoopTimeout = (Request.TimeoutMs == 0 && Request.MaxSteps == 0);
	UAngelscriptSettings* MutableSettings = bSuspendEditorLoopTimeout
		? GetMutableDefault<UAngelscriptSettings>()
		: nullptr;
	const float PrevEditorMaxExecTime = MutableSettings != nullptr
		? MutableSettings->EditorMaximumScriptExecutionTime
		: 0.0f;
	if (MutableSettings != nullptr && PrevEditorMaxExecTime > 0.0f)
	{
		MutableSettings->EditorMaximumScriptExecutionTime = 0.0f;
	}
	ON_SCOPE_EXIT
	{
		if (MutableSettings != nullptr && PrevEditorMaxExecTime > 0.0f)
		{
			MutableSettings->EditorMaximumScriptExecutionTime = PrevEditorMaxExecTime;
		}
	};

	UObject* const InitialWorldContext = ResolvedWorld != nullptr
		? static_cast<UObject*>(ResolvedWorld)
		: Request.WorldContextObject;
	FAngelscriptContext Context(InitialWorldContext, Engine.GetScriptEngine());
	if (!PrepareAngelscriptContextWithLog(Context, EntryFunction, TEXT("FAngelscriptSnippetRunner::Execute")))
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::ExecutionException;
		Result.ErrorMessage = TEXT("Failed to prepare snippet entry point.");
		return Result;
	}

	const double ExecuteStartSeconds = FPlatformTime::Seconds();
	FExecutionGuardState GuardState;
	GuardState.MaxSteps = Request.MaxSteps;
	GuardState.StartSeconds = ExecuteStartSeconds;
	GuardState.DeadlineSeconds = Request.TimeoutMs > 0 ? (static_cast<double>(Request.TimeoutMs) / 1000.0) : 0.0;
	FExecutionGuardState* const PrevGuardState = GActiveGuardState;
	if (Request.TimeoutMs > 0 || Request.MaxSteps > 0)
	{
		GActiveGuardState = &GuardState;
		Context->SetLineCallback(&CodeModeLineCallback);
	}

	// Pause outer log capture during nested EvalSnippet so child logs are not duplicated into parent
	FThreadScopedLogCapture* const PrevLogCapture = GActiveCodeMode.ActiveLogCapture;
	if (PrevLogCapture != nullptr)
	{
		PrevLogCapture->SetPaused(true);
	}

	FThreadScopedLogCapture LogCapture(Result, Request.MaxLogLines, Request.MaxOutputChars);
	if (GLog != nullptr)
	{
		GLog->AddOutputDevice(&LogCapture);
	}

	const FActiveCodeModeTLS PrevTLS = GActiveCodeMode;
	GActiveCodeMode.Engine = &Engine;
	GActiveCodeMode.Result = &Result;
	GActiveCodeMode.Request = &Request;
	GActiveCodeMode.ResolvedWorld = ResolvedWorld;
	GActiveCodeMode.ActiveLogCapture = &LogCapture;
	GActiveCodeMode.StartSeconds = ExecuteStartSeconds;
	GActiveCodeMode.DeadlineSeconds = GuardState.DeadlineSeconds;
	GActiveCodeMode.NestingDepth = PrevTLS.bActive ? (PrevTLS.NestingDepth + 1) : 0;
	GActiveCodeMode.OutputChars = 0;
	GActiveCodeMode.bActive = true;

	TUniquePtr<IAngelscriptCodeModeScopeGuard> HookGuard;
	{
		FScopeLock Lock(&GHookLock);
		if (GExecutionHook != nullptr)
		{
			HookGuard = GExecutionHook->BeginExecution(Request, ResolvedWorld);
		}
	}

	ON_SCOPE_EXIT
	{
		Result.ExecuteMs = FMath::Max(0.0, (FPlatformTime::Seconds() - ExecuteStartSeconds) * 1000.0);
		if (!Result.bSucceeded && HookGuard.IsValid())
		{
			HookGuard->OnExecutionFailed();
		}
		HookGuard.Reset();
		GActiveCodeMode = PrevTLS;
		if (GLog != nullptr)
		{
			GLog->RemoveOutputDevice(&LogCapture);
		}
		if (PrevLogCapture != nullptr)
		{
			PrevLogCapture->SetPaused(false);
		}
		Context->ClearLineCallback();
		GActiveGuardState = PrevGuardState;
		Result.ExecutedSteps = GuardState.StepCount;
	};

	const int32 ExecuteResult = Context->Execute();
	if (ExecuteResult == asEXECUTION_ABORTED && GuardState.bTimedOut)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::TimedOut;
		Result.ExceptionLine = ToUserRow(Request.SourceMode, GuardState.LastRow, AutoImportLineOffset);
		Result.ErrorMessage = FString::Printf(
			TEXT("Snippet aborted after exceeding timeout/step limit (steps=%d, timeoutMs=%d)."),
			GuardState.StepCount,
			Request.TimeoutMs);
		return Result;
	}
	if (ExecuteResult == asEXECUTION_EXCEPTION)
	{
		FillExceptionResult(*Context, Request.SourceMode, AutoImportLineOffset, Result);
		return Result;
	}
	if (ExecuteResult != asEXECUTION_FINISHED)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::ExecutionException;
		Result.ErrorMessage = FString::Printf(TEXT("Snippet execution ended with result %d."), ExecuteResult);
		return Result;
	}

	if (bReturnsString)
	{
		if (const FString* RetStr = static_cast<const FString*>(Context->GetReturnObject()))
		{
			if (RetStr->Len() > Request.MaxOutputChars)
			{
				Result.ResultPayload = RetStr->Left(Request.MaxOutputChars);
				Result.bTruncated = true;
			}
			else
			{
				Result.ResultPayload = *RetStr;
			}
		}
	}

	if (Result.FailedCheckCount > 0)
	{
		Result.bSucceeded = false;
		Result.ResultCode = EAngelscriptSnippetResultCode::AssertionFailed;
		Result.ErrorMessage = FString::Printf(TEXT("Snippet reported %d failed check(s)."), Result.FailedCheckCount);
		return Result;
	}

	Result.bSucceeded = true;
	Result.ResultCode = EAngelscriptSnippetResultCode::Succeeded;
	return Result;
#endif
}
