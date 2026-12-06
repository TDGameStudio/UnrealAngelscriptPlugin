#include "AngelscriptSnippet.h"

#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "AngelscriptSource.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/CriticalSection.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformAtomics.h"
#include "HAL/PlatformTLS.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"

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

	static FCriticalSection GHookLock;
	static IAngelscriptCodeModeExecutionHook* GExecutionHook = nullptr;

	static FCriticalSection GSessionLock;
	static TMap<FString, TMap<FString, FString>> GCodeModeSessions;

	struct FActiveCodeModeTLS
	{
		FAngelscriptSnippetResult* Result = nullptr;
		const FAngelscriptSnippetRequest* Request = nullptr;
		int32 OutputChars = 0;
		bool bActive = false;
	};

	static thread_local FActiveCodeModeTLS GActiveCodeMode;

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

	static void CodeModeSessionSetImpl(const FString& Key, const FString& Value)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Request->SessionId.IsEmpty())
		{
			return;
		}
		FScopeLock Lock(&GSessionLock);
		GCodeModeSessions.FindOrAdd(GActiveCodeMode.Request->SessionId).Add(Key, Value);
	}

	static FString CodeModeSessionGetImpl(const FString& Key)
	{
		if (!GActiveCodeMode.bActive || GActiveCodeMode.Request == nullptr || GActiveCodeMode.Request->SessionId.IsEmpty())
		{
			return FString();
		}
		FScopeLock Lock(&GSessionLock);
		if (const TMap<FString, FString>* Map = GCodeModeSessions.Find(GActiveCodeMode.Request->SessionId))
		{
			if (const FString* Found = Map->Find(Key))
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
		if (const TMap<FString, FString>* Map = GCodeModeSessions.Find(GActiveCodeMode.Request->SessionId))
		{
			return Map->Contains(Key);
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

	static const FAngelscriptBind GCodeModeNamespaceBind(
		TEXT("CodeMode.Namespace"),
		EAngelscriptBindPhase::PostReflectionBindings,
		[](FAngelscriptBinds& Binds)
		{
			FAngelscriptBinds::FNamespace Ns(Binds, "CodeMode");
			Binds.BindGlobalFunctionForTarget("void Emit(const FString& Value)", FUNC(CodeModeEmitImpl));
			Binds.BindGlobalFunctionForTarget("void SetResultJson(const FString& Json)", FUNC(CodeModeSetResultJsonImpl));
			Binds.BindGlobalFunctionForTarget("void SessionSet(const FString& Key, const FString& Value)", FUNC(CodeModeSessionSetImpl));
			Binds.BindGlobalFunctionForTarget("FString SessionGet(const FString& Key)", FUNC(CodeModeSessionGetImpl));
			Binds.BindGlobalFunctionForTarget("bool SessionHas(const FString& Key)", FUNC(CodeModeSessionHasImpl));
			Binds.BindGlobalFunctionForTarget("void SessionClear()", FUNC(CodeModeSessionClearImpl));
			Binds.BindGlobalFunctionForTarget("bool Modify(UObject Object)", FUNC(CodeModeModifyImpl));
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

		virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			if (FPlatformTLS::GetCurrentThreadId() != OwnerThreadId)
			{
				return;
			}
			if (Category != TEXT("Angelscript") && Category != TEXT("LogTemp"))
			{
				return;
			}
			if (Result.CapturedLogs.Num() >= MaxLines)
			{
				Result.bTruncated = true;
				return;
			}
			FString Line(V);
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
			if (Match != nullptr) return nullptr;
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

	FString MakeSourceText(const FAngelscriptSnippetRequest& Request, const FSnippetIdentity& Identity)
	{
		if (Request.SourceMode == EAngelscriptSnippetSourceMode::FullSource)
		{
			return Request.SourceText;
		}

		return FString::Printf(TEXT("void %s()\n{\n%s\n}\n"), *Identity.EntryPointName, *Request.SourceText);
	}

	int32 ToUserRow(EAngelscriptSnippetSourceMode SourceMode, int32 Row)
	{
		if (Row <= 0)
		{
			return Row;
		}

		if (SourceMode == EAngelscriptSnippetSourceMode::Statements)
		{
			return FMath::Max(1, Row - StatementModeLineOffset);
		}

		return Row;
	}

	void CollectDiagnostics(
		const FAngelscriptEngine& Engine,
		const FString& VirtualPath,
		EAngelscriptSnippetSourceMode SourceMode,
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
			OutDiagnostic.UserRow = ToUserRow(SourceMode, Diagnostic.Row);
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
		FAngelscriptSnippetResult& Result)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::ExecutionException;
		Result.ExceptionMessage = Context.GetExceptionString() != nullptr
			? UTF8_TO_TCHAR(Context.GetExceptionString())
			: TEXT("");

		const char* SectionName = nullptr;
		const int32 ExceptionLine = Context.GetExceptionLineNumber(nullptr, &SectionName);
		Result.ExceptionSection = SectionName != nullptr ? UTF8_TO_TCHAR(SectionName) : TEXT("");
		Result.ExceptionLine = ToUserRow(SourceMode, ExceptionLine);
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
				TEXT("Angelscript snippet succeeded: %s (%s)"),
				*Result.VirtualPath,
				*Result.ModuleName);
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

FAngelscriptSnippetResult FAngelscriptSnippetRunner::Execute(FAngelscriptEngine& Engine, const FAngelscriptSnippetRequest& Request)
{
	using namespace AngelscriptSnippet_Private;

	FAngelscriptSnippetResult Result;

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
	FAngelscriptSource Source;
	FString SourceError;
	if (!FAngelscriptSource::TryFromMemorySource(Result.VirtualPath, MakeSourceText(Request, Identity), Source, &SourceError))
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

	FAngelscriptPreprocessor Preprocessor;
	Preprocessor.AddSource(Source);
	if (!Preprocessor.Preprocess())
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::PreprocessFailed;
		Result.ErrorMessage = TEXT("Snippet preprocessing failed.");
		CollectDiagnostics(Engine, Result.VirtualPath, Request.SourceMode, Result.Diagnostics);
		return Result;
	}

	TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile = Preprocessor.GetModulesToCompile();
	if (ModulesToCompile.Num() == 0)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::PreprocessFailed;
		Result.ErrorMessage = TEXT("Snippet preprocessing produced no module.");
		CollectDiagnostics(Engine, Result.VirtualPath, Request.SourceMode, Result.Diagnostics);
		return Result;
	}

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

	TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
	{
		FAngelscriptEngineScope EngineScope(Engine, Request.WorldContextObject);
		const ECompileResult CompileResult = Engine.CompileModules(ECompileType::SoftReloadOnly, ModulesToCompile, CompiledModules);
		if (CompileResult != ECompileResult::FullyHandled && CompileResult != ECompileResult::PartiallyHandled)
		{
			Result.ResultCode = EAngelscriptSnippetResultCode::CompileFailed;
			Result.ErrorMessage = TEXT("Snippet compilation failed.");
			CollectDiagnostics(Engine, Result.VirtualPath, Request.SourceMode, Result.Diagnostics);
			return Result;
		}
	}

	TSharedPtr<FAngelscriptModuleDesc> Module = Engine.GetModule(Result.ModuleName);
	if (!Module.IsValid() || Module->ScriptModule == nullptr)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::CompileFailed;
		Result.ErrorMessage = TEXT("Snippet module was not published after compilation.");
		CollectDiagnostics(Engine, Result.VirtualPath, Request.SourceMode, Result.Diagnostics);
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

	FAngelscriptContext Context(Request.WorldContextObject, Engine.GetScriptEngine());
	if (!PrepareAngelscriptContextWithLog(Context, EntryFunction, TEXT("FAngelscriptSnippetRunner::Execute")))
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::ExecutionException;
		Result.ErrorMessage = TEXT("Failed to prepare snippet entry point.");
		return Result;
	}

	FExecutionGuardState GuardState;
	GuardState.MaxSteps = Request.MaxSteps;
	GuardState.StartSeconds = FPlatformTime::Seconds();
	GuardState.DeadlineSeconds = Request.TimeoutMs > 0 ? (static_cast<double>(Request.TimeoutMs) / 1000.0) : 0.0;
	FExecutionGuardState* const PrevGuardState = GActiveGuardState;
	if (Request.TimeoutMs > 0 || Request.MaxSteps > 0)
	{
		GActiveGuardState = &GuardState;
		Context->SetLineCallback(&CodeModeLineCallback);
	}

	FThreadScopedLogCapture LogCapture(Result, Request.MaxLogLines, Request.MaxOutputChars);
	if (GLog != nullptr)
	{
		GLog->AddOutputDevice(&LogCapture);
	}

	const FActiveCodeModeTLS PrevTLS = GActiveCodeMode;
	GActiveCodeMode.Result = &Result;
	GActiveCodeMode.Request = &Request;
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
		HookGuard.Reset();
		GActiveCodeMode = PrevTLS;
		if (GLog != nullptr)
		{
			GLog->RemoveOutputDevice(&LogCapture);
		}
		Context->ClearLineCallback();
		GActiveGuardState = PrevGuardState;
		Result.ExecutedSteps = GuardState.StepCount;
	};

	const int32 ExecuteResult = Context->Execute();
	if (ExecuteResult == asEXECUTION_ABORTED && GuardState.bTimedOut)
	{
		Result.ResultCode = EAngelscriptSnippetResultCode::TimedOut;
		Result.ExceptionLine = ToUserRow(Request.SourceMode, GuardState.LastRow);
		Result.ErrorMessage = FString::Printf(
			TEXT("Snippet aborted after exceeding timeout/step limit (steps=%d, timeoutMs=%d)."),
			GuardState.StepCount,
			Request.TimeoutMs);
		return Result;
	}
	if (ExecuteResult == asEXECUTION_EXCEPTION)
	{
		FillExceptionResult(*Context, Request.SourceMode, Result);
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

	Result.bSucceeded = true;
	Result.ResultCode = EAngelscriptSnippetResultCode::Succeeded;
	return Result;
#endif
}
