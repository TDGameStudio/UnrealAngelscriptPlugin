#pragma once

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"

struct FAngelscriptEngine;
class UWorld;

enum class EAngelscriptCodeModeSourceMode : uint8
{
	Statements,
	FullSource,
};

enum class EAngelscriptCodeModeAccess : uint8
{
	ReadOnly,
	Mutate,
};

enum class EAngelscriptCodeModeResultCode : uint8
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
	AssertionFailed,
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptCodeModeRequest
{
	FString SourceText;
	EAngelscriptCodeModeSourceMode SourceMode = EAngelscriptCodeModeSourceMode::Statements;
	FString Label;
	UObject* WorldContextObject = nullptr;
	FString TargetWorldSelector;

	EAngelscriptCodeModeAccess AccessMode = EAngelscriptCodeModeAccess::ReadOnly;
	FString TransactionDescription;
	bool bCompileOnly = false;
	bool bDisallowTypeDeclarations = true;
	bool bDisallowFunctionPointerEscape = true;
	bool bSuppressInteractiveBreakpoints = true;
	bool bDisableRuntimeJIT = true;
	int32 TimeoutMs = 3000;
	int32 MaxSteps = 500000;
	int32 MaxLogLines = 200;
	int32 MaxOutputChars = 16384;
	FString SessionId;
	FString InputJson;
	FString ArtifactRootDir;

	static FAngelscriptCodeModeRequest ForCodeMode(
		FString InSourceText,
		EAngelscriptCodeModeSourceMode InMode = EAngelscriptCodeModeSourceMode::Statements,
		EAngelscriptCodeModeAccess InAccess = EAngelscriptCodeModeAccess::ReadOnly)
	{
		FAngelscriptCodeModeRequest Req;
		Req.SourceText = MoveTemp(InSourceText);
		Req.SourceMode = InMode;
		Req.AccessMode = InAccess;
		return Req;
	}
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptCodeModeDiagnostic
{
	FString Section;
	int32 Row = 0;
	int32 Column = 0;
	bool bIsError = false;
	bool bIsInfo = false;
	FString Message;
	int32 UserRow = 0;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptCodeModeCheckRecord
{
	FString Name;
	bool bPassed = false;
	FString DetailJson;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptCodeModeResult
{
	bool bSucceeded = false;
	EAngelscriptCodeModeResultCode ResultCode = EAngelscriptCodeModeResultCode::InvalidRequest;
	FString VirtualPath;
	FString ModuleName;
	FString EntryPointDeclaration = TEXT("void Main()");
	FString ErrorMessage;
	FString ExceptionMessage;
	FString ExceptionSection;
	int32 ExceptionLine = 0;
	TArray<FAngelscriptCodeModeDiagnostic> Diagnostics;

	// Code Mode structured output, telemetry & evidence
	FString ResultPayload;
	TArray<FString> CapturedLogs;
	bool bTruncated = false;
	int32 ExecutedSteps = 0;
	FString WorldName;
	FString WorldType;
	int32 LingeringExternalRefCount = 0;

	double PreprocessMs = 0.0;
	double CompileMs = 0.0;
	double ExecuteMs = 0.0;
	double TotalMs = 0.0;

	int32 SessionCallCount = 0;
	double SessionTotalMs = 0.0;
	TArray<FString> SessionKeys;

	TArray<FAngelscriptCodeModeCheckRecord> Checks;
	int32 FailedCheckCount = 0;
	TArray<FString> WrittenArtifacts;
};

/** Optional execution scope guard (eg. Editor FScopedTransaction for Mutate mode) */
struct ANGELSCRIPTRUNTIME_API IAngelscriptCodeModeScopeGuard
{
	virtual ~IAngelscriptCodeModeScopeGuard() = default;
	virtual void OnExecutionFailed() {}
};

struct ANGELSCRIPTRUNTIME_API IAngelscriptCodeModeExecutionHook
{
	virtual ~IAngelscriptCodeModeExecutionHook() = default;
	virtual TUniquePtr<IAngelscriptCodeModeScopeGuard> BeginExecution(
		const FAngelscriptCodeModeRequest& Request,
		UWorld* ResolvedWorld) = 0;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptCodeModeRunner
{
	static FAngelscriptCodeModeResult Execute(FAngelscriptEngine& Engine, const FAngelscriptCodeModeRequest& Request);

	static void RegisterExecutionHook(IAngelscriptCodeModeExecutionHook* Hook);
	static void UnregisterExecutionHook(IAngelscriptCodeModeExecutionHook* Hook);

	static void ClearSession(const FString& SessionId);
	static void ClearAllSessions();

	/** Compiles all .as library files under DirectoryPath into Engine so transient Code Mode scripts can call them */
	static bool LoadLibraryRoot(
		FAngelscriptEngine& Engine,
		const FString& DirectoryPath,
		TArray<FString>* OutLoadedModules = nullptr,
		FString* OutError = nullptr);

	/** Resolves RelativePath strictly within ArtifactRootDir; rejects traversal, drive letters, UNC, and absolute paths */
	static bool TryResolveSafeArtifactPath(
		const FString& ArtifactRootDir,
		const FString& RelativePath,
		FString& OutFullPath,
		FString* OutError = nullptr);

	/** Returns the active request's ArtifactRootDir on the current Code Mode thread */
	static FString GetActiveArtifactRootDir();

	/** Records an artifact path written by an Editor/Runtime Code Mode primitive on the active thread */
	static void RecordWrittenArtifact(const FString& FullPath);

	/** Updates the active thread's resolved world (eg. after CodeMode::Editor::NewTransientLevel replaces the world) */
	static void SetActiveWorld(UWorld* NewWorld);

	/** Returns the canonical corpus root (<PluginDir>/Tests/TestCode) unless overridden for tests */
	static FString GetCorpusRootDir();
	static void SetCorpusRootDirOverride(const FString& DirectoryPath);

	/** Serializes FAngelscriptCodeModeResult into deterministic JSON */
	static FString ResultToJson(const FAngelscriptCodeModeResult& Result);
};
