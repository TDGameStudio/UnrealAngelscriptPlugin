#pragma once

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"

struct FAngelscriptEngine;
class UWorld;

enum class EAngelscriptSnippetSourceMode : uint8
{
	Statements,
	FullSource,
};

enum class EAngelscriptCodeModeAccess : uint8
{
	ReadOnly,
	Mutate,
};

enum class EAngelscriptSnippetResultCode : uint8
{
	Succeeded,
	DisabledInShipping,
	DisabledByCVar,
	InvalidRequest,
	PreprocessFailed,
	CompileFailed,
	EntryPointMissing,
	DisallowedDeclaration,
	DisallowedEscape,
	TimedOut,
	EngineBusy,
	ExecutionException,
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptSnippetRequest
{
	FString SourceText;
	EAngelscriptSnippetSourceMode SourceMode = EAngelscriptSnippetSourceMode::Statements;
	FString Label;
	UObject* WorldContextObject = nullptr;
	FString TargetWorldSelector;
	bool bDiscardModuleAfterExecute = true;
	bool bKeepModuleForDebugging = false;

	// Code Mode extensions (backward-compatible defaults for legacy snippet callers)
	bool bUseCodeModeGate = false;
	EAngelscriptCodeModeAccess AccessMode = EAngelscriptCodeModeAccess::ReadOnly;
	FString TransactionDescription;
	bool bCompileOnly = false;
	bool bDisallowTypeDeclarations = false;
	bool bDisallowFunctionPointerEscape = false;
	bool bSuppressInteractiveBreakpoints = true;
	bool bDisableRuntimeJIT = true;
	int32 TimeoutMs = 3000;
	int32 MaxSteps = 500000;
	int32 MaxLogLines = 200;
	int32 MaxOutputChars = 16384;
	FString SessionId;

	static FAngelscriptSnippetRequest ForCodeMode(
		FString InSourceText,
		EAngelscriptSnippetSourceMode InMode = EAngelscriptSnippetSourceMode::Statements,
		EAngelscriptCodeModeAccess InAccess = EAngelscriptCodeModeAccess::ReadOnly)
	{
		FAngelscriptSnippetRequest Req;
		Req.SourceText = MoveTemp(InSourceText);
		Req.SourceMode = InMode;
		Req.bUseCodeModeGate = true;
		Req.AccessMode = InAccess;
		Req.bDisallowTypeDeclarations = true;
		Req.bDisallowFunctionPointerEscape = true;
		Req.bSuppressInteractiveBreakpoints = true;
		Req.bDisableRuntimeJIT = true;
		return Req;
	}
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptSnippetDiagnostic
{
	FString Section;
	int32 Row = 0;
	int32 Column = 0;
	bool bIsError = false;
	bool bIsInfo = false;
	FString Message;
	int32 UserRow = 0;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptSnippetResult
{
	bool bSucceeded = false;
	EAngelscriptSnippetResultCode ResultCode = EAngelscriptSnippetResultCode::InvalidRequest;
	FString VirtualPath;
	FString ModuleName;
	FString EntryPointDeclaration = TEXT("void Main()");
	FString ErrorMessage;
	FString ExceptionMessage;
	FString ExceptionSection;
	int32 ExceptionLine = 0;
	TArray<FAngelscriptSnippetDiagnostic> Diagnostics;

	// Code Mode structured output & diagnostics
	FString ResultPayload;
	TArray<FString> CapturedLogs;
	bool bTruncated = false;
	int32 ExecutedSteps = 0;
	FString WorldName;
	FString WorldType;
	int32 LingeringExternalRefCount = 0;
};

/** Optional execution scope guard (e.g. Editor FScopedTransaction for Mutate mode). */
struct ANGELSCRIPTRUNTIME_API IAngelscriptCodeModeScopeGuard
{
	virtual ~IAngelscriptCodeModeScopeGuard() = default;
};

struct ANGELSCRIPTRUNTIME_API IAngelscriptCodeModeExecutionHook
{
	virtual ~IAngelscriptCodeModeExecutionHook() = default;
	virtual TUniquePtr<IAngelscriptCodeModeScopeGuard> BeginExecution(
		const FAngelscriptSnippetRequest& Request,
		UWorld* ResolvedWorld) = 0;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptSnippetRunner
{
	static FAngelscriptSnippetResult Execute(FAngelscriptEngine& Engine, const FAngelscriptSnippetRequest& Request);

	static void RegisterExecutionHook(IAngelscriptCodeModeExecutionHook* Hook);
	static void UnregisterExecutionHook(IAngelscriptCodeModeExecutionHook* Hook);

	static void ClearSession(const FString& SessionId);
	static void ClearAllSessions();
};
