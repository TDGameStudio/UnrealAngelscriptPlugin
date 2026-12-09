#pragma once

#include "CoreMinimal.h"
#include "AngelscriptType.h"

struct FAngelscriptEngine;
struct FAngelscriptModuleDesc;
class asCContext;
class asIScriptContext;
class asIScriptFunction;

// Intended to be called from the debugger Immediate window, to exit a softlock due to a spamming data breakpoint.
ANGELSCRIPTRUNTIME_API void ClearAllAngelscriptDataBreakpointsFromHandler();

struct FAngelscriptStoppedInfo
{
	FString Reason = TEXT("pause");
	FString Description;
	FString Text;
	TArray<int32> HitBreakpointIds;
};

struct FAngelscriptDebugDiagnosticEntry
{
	FString Message;
	int32 Line = 0;
	int32 Character = 0;
	bool bIsError = false;
	bool bIsInfo = false;
};

struct FAngelscriptCallFrame
{
	int32 FrameId = 0;
	FString Name;
	FString Source;
	int32 LineNumber = 0;
	int32 Column = 1;
	FString ModuleName;
};

struct FAngelscriptSourceBreakpointRequest
{
	int32 Line = 0;
	FString Condition;
	FString LogMessage;
};

struct FAngelscriptResolvedBreakpoint
{
	int32 Id = -1;
	bool bVerified = false;
	int32 Line = 0;
	FString SourcePath;
	FString Message;
};

enum class EAngelscriptDataBreakpointStatus : int8
{
	Keep,
	Remove_OutOfScope,
	Remove_ReachedHitCount
};

struct FAngelscriptDataBreakpoint
{
	int32 Id = -1;
	uint64 Address = 0;
	uint8 AddressSize = 0;
	int8 HitCount = 0;
	bool bCppBreakpoint = false;

	// Name of the breakpoint, displayed when it triggers.
	FString Name;

	// Context from when the breakpoint was triggered.
	asCContext* Context = nullptr;

	bool bTriggered = false;
	EAngelscriptDataBreakpointStatus Status = EAngelscriptDataBreakpointStatus::Keep;
};

struct FAngelscriptActiveDataBreakpoint
{
	int32 Id = -1;
	uint64 Address = 0;
	uint8 AddressSize = 0;
	bool bCppBreakpoint = false;
	TAtomic<int32> HitCount { 0 };
	TAtomic<bool> bTriggered { false };
	TAtomic<int8> Status { static_cast<int8>(EAngelscriptDataBreakpointStatus::Keep) };
	TAtomic<UPTRINT> ContextPtr { 0 };

	void Reset()
	{
		Id = -1;
		Address = 0;
		AddressSize = 0;
		bCppBreakpoint = false;
		HitCount.Store(0);
		bTriggered.Store(false);
		Status.Store(static_cast<int8>(EAngelscriptDataBreakpointStatus::Keep));
		ContextPtr.Store(0);
	}

	EAngelscriptDataBreakpointStatus GetStatus() const
	{
		return static_cast<EAngelscriptDataBreakpointStatus>(Status.Load());
	}

	void SetStatus(EAngelscriptDataBreakpointStatus InStatus)
	{
		Status.Store(static_cast<int8>(InStatus));
	}

	asCContext* GetContext() const
	{
		return reinterpret_cast<asCContext*>(ContextPtr.Load());
	}

	void SetContext(asCContext* InContext)
	{
		ContextPtr.Store(reinterpret_cast<UPTRINT>(InContext));
	}

	void CopyFrom(const FAngelscriptDataBreakpoint& Source)
	{
		Id = Source.Id;
		Address = Source.Address;
		AddressSize = Source.AddressSize;
		bCppBreakpoint = Source.bCppBreakpoint;
		HitCount.Store(Source.HitCount);
		bTriggered.Store(Source.bTriggered);
		SetStatus(Source.Status);
		SetContext(Source.Context);
	}

	void CopyTo(FAngelscriptDataBreakpoint& Destination) const
	{
		Destination.Id = Id;
		Destination.Address = Address;
		Destination.AddressSize = AddressSize;
		Destination.bCppBreakpoint = bCppBreakpoint;
		Destination.HitCount = static_cast<int8>(HitCount.Load());
		Destination.bTriggered = bTriggered.Load();
		Destination.Status = GetStatus();
		Destination.Context = GetContext();
	}
};

struct FAngelscriptDataBreakpointInfo
{
	bool bSupported = false;
	FString DataId;
	FString Description;
	TArray<FString> AccessTypes;
	bool bCanPersist = false;
};

struct FAngelscriptEvaluatedValue
{
	FString Name;
	FString Value;
	FString Type;
	uint64 ValueAddress = 0;
	uint8 ValueSize = 0;
	bool bHasMembers = false;
};

struct FAngelscriptFileBreakpoints
{
	TSharedPtr<FAngelscriptModuleDesc> Module;
	TSet<int32> Lines;
	TMap<int32, int32> LineToBreakpointId;
	TMap<int32, FString> Conditions;
	TMap<int32, FString> LogMessages;
};

/**
 * Protocol-independent debugging state and execution control for Angelscript.
 * Manages source breakpoints (line, conditional, logpoints), exception filters,
 * hardware data breakpoints (DR0..DR3 on Windows), stepping, call stacks, and
 * reflection-backed scope/variable/expression evaluation.
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptDebugSession
{
public:
	static constexpr int32 DATA_BREAKPOINT_HARDWARE_LIMIT = 4;

	explicit FAngelscriptDebugSession(FAngelscriptEngine* InOwnerEngine);
	~FAngelscriptDebugSession();

	FAngelscriptEngine* GetOwnerEngine() const { return OwnerEngine; }
	FAngelscriptEngine& GetEngine() const;

	// Transport callbacks wired by FAngelscriptDebugServer (or unit tests).
	TFunction<void(const FAngelscriptStoppedInfo&)> OnStopped;
	TFunction<void()> OnContinued;
	TFunction<void(const FString& Category, const FString& Output, const FString& SourcePath, int32 Line)> OnOutput;
	TFunction<void()> OnPollTransport;

	// Execution & session state.
	TAtomic<bool> bBreakNextScriptLine { false };
	bool bPauseRequested = false;
	bool bIsPaused = false;
	bool bIsEvaluatingDebuggerWatch = false;
	bool bIsDebugging = false;

	// Exception breakpoint filters (default enabled when debugging).
	bool bBreakOnAllExceptions = true;
	bool bBreakOnUncaughtExceptions = true;
	FString LastExceptionId;
	FString LastExceptionDescription;

	// Maximum seconds PauseExecution will block before auto-resuming.
	// 0 = unlimited (production default). Set by test infrastructure to
	// prevent indefinite hangs in headless automation environments.
	float MaxPauseTimeoutSeconds = 0.0f;

	TArray<FName> BreakOptions;

	// Source breakpoints.
	int32 BreakpointCount = 0;
	TMap<FString, TSharedPtr<FAngelscriptFileBreakpoints>> Breakpoints;
	TMap<const char*, TSharedPtr<FAngelscriptFileBreakpoints>> SectionBreakpoints;

	// Hardware data breakpoints.
	TArray<FAngelscriptDataBreakpoint> DataBreakpoints;
	FAngelscriptActiveDataBreakpoint ActiveDataBreakpoints[DATA_BREAKPOINT_HARDWARE_LIMIT];
	TAtomic<int32> ActiveDataBreakpointCount { 0 };

	// Lifecycle & stepping control.
	void BeginSession();
	void EndSession();
	void ResetState();

	void RequestPause();
	void RequestContinue();
	void RequestStepIn();
	void RequestStepOver();
	void RequestStepOut();

	// Breakpoint management.
	void SetSourceBreakpoints(
		const FString& Filename,
		const FString& ModuleName,
		const TArray<FAngelscriptSourceBreakpointRequest>& Requests,
		TArray<FAngelscriptResolvedBreakpoint>& OutResolved);

	void SetExceptionFilters(const TArray<FString>& Filters);
	bool ShouldBreakOnException() const { return bBreakOnAllExceptions || bBreakOnUncaughtExceptions; }
	const FString& GetLastExceptionId() const { return LastExceptionId; }
	const FString& GetLastExceptionDescription() const { return LastExceptionDescription; }

	void ClearAllBreakpoints();
	void ReapplyBreakpoints();

	// Hardware data breakpoints.
	void SetDataBreakpoints(const TArray<FAngelscriptDataBreakpoint>& InBreakpoints);
	void ClearAllDataBreakpoints();
	void UpdateDataBreakpoints();
	void RebuildActiveDataBreakpoints();
	void SyncActiveDataBreakpointsToAuthoritativeState();

	bool QueryDataBreakpointInfo(const FString& Path, int32 FrameId, FAngelscriptDataBreakpointInfo& OutInfo);
	static bool TryParseDataBreakpointId(const FString& DataId, uint64& OutAddress, uint8& OutSize, FString& OutName);

	// VM runtime hooks.
	void ProcessScriptLine(asCContext* Context);
	void ProcessScriptStackPop(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd);
	void ProcessException(asIScriptContext* Context);
	void PauseExecution(const FAngelscriptStoppedInfo* StopInfo = nullptr);
	bool ShouldBreakOnActiveSide();

	// Inspection & evaluation.
	void BuildCallStack(TArray<FAngelscriptCallFrame>& OutFrames);
	int32 ResolveDebuggerFrame(int32 DebuggerFrame);
	bool GetDebuggerValue(
		const FString& Path,
		FDebuggerValue& Value,
		int32* InOutFrame = nullptr,
		TArray<FDebuggerValue>* OutInnerValues = nullptr);
	bool GetDebuggerScope(const FString& Path, FDebuggerScope& Scope);
	bool EvaluateExpression(const FString& Expression, int32 FrameId, FAngelscriptEvaluatedValue& OutValue);
	FString FormatLogMessage(asCContext* Context, const FString& Template);

	static FString CanonizeFilename(const FString& Filename);

private:
	FAngelscriptEngine* OwnerEngine = nullptr;
	int32 NextBreakpointId = 1;

	const char* IgnoreBreakSection = nullptr;
	int32 IgnoreBreakLine = -1;

	asIScriptFunction* ConditionBreakFunction = nullptr;
	int32 ConditionBreakFrame = -1;

	TArray<void*> StackFrameThis;
};
