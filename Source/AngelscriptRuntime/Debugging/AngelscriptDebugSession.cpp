#include "AngelscriptDebugSession.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "as_scriptfunction.h"
#include "as_objecttype.h"
#include "as_module.h"
#include "as_context.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"

#if PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER
THIRD_PARTY_INCLUDES_START
#include "Windows/AllowWindowsPlatformTypes.h"
#include "Windows/MinWindows.h"
#include "Windows/HideWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_END
#endif

namespace
{
	constexpr int32 FLAG_BlueprintFrame = 0x10000000;

	struct FExprElem
	{
		FString Name;
		bool bIsSubscript = false;
	};

	static void ParseExpression(TArray<FExprElem>& Arr, const FString& Expr)
	{
		int32 Pos = 0;
		const int32 Len = Expr.Len();
		int32 TermStart = 0;
		int32 Depth = 0;

		while (Pos < Len)
		{
			const TCHAR Char = Expr[Pos];
			if (Char == '.')
			{
				if (Depth == 0)
				{
					if (TermStart != Pos)
					{
						FExprElem Elem;
						Elem.Name = Expr.Mid(TermStart, Pos - TermStart);
						Elem.bIsSubscript = false;
						Arr.Add(MoveTemp(Elem));
					}
					TermStart = Pos + 1;
				}
			}
			else if (Char == '[')
			{
				if (Depth == 0)
				{
					if (TermStart != Pos)
					{
						FExprElem Elem;
						Elem.Name = Expr.Mid(TermStart, Pos - TermStart);
						Elem.bIsSubscript = false;
						Arr.Add(MoveTemp(Elem));
					}
					TermStart = Pos + 1;
				}
				Depth += 1;
			}
			else if (Char == ']')
			{
				Depth -= 1;
				if (Depth == 0 && TermStart != Pos)
				{
					FExprElem Elem;
					Elem.Name = Expr.Mid(TermStart, Pos - TermStart);
					Elem.bIsSubscript = true;
					Arr.Add(MoveTemp(Elem));
					TermStart = Pos + 1;
				}
			}
			++Pos;
		}

		if (TermStart != Pos)
		{
			FExprElem Elem;
			Elem.Name = Expr.Mid(TermStart, Pos - TermStart);
			Elem.bIsSubscript = false;
			Arr.Add(MoveTemp(Elem));
		}
	}

	enum class EConditionalBreakpointValueKind : uint8
	{
		Invalid,
		Integer,
		Boolean,
		String,
	};

	struct FConditionalBreakpointValue
	{
		EConditionalBreakpointValueKind Kind = EConditionalBreakpointValueKind::Invalid;
		int64 IntegerValue = 0;
		bool BoolValue = false;
		FString StringValue;
	};

	bool ParseConditionalBreakpointOperator(const FString& Condition, FString& OutLeftOperand, FString& OutOperator, FString& OutRightOperand)
	{
		static const TCHAR* Operators[] = { TEXT("=="), TEXT("!="), TEXT(">="), TEXT("<="), TEXT(">"), TEXT("<") };
		for (const TCHAR* CandidateOperator : Operators)
		{
			const int32 OperatorIndex = Condition.Find(CandidateOperator);
			if (OperatorIndex == INDEX_NONE)
			{
				continue;
			}

			OutLeftOperand = Condition.Left(OperatorIndex).TrimStartAndEnd();
			OutOperator = CandidateOperator;
			OutRightOperand = Condition.RightChop(OperatorIndex + FCString::Strlen(CandidateOperator)).TrimStartAndEnd();
			return true;
		}

		return false;
	}

	bool TryParseConditionalBreakpointLiteral(const FString& Token, FConditionalBreakpointValue& OutValue)
	{
		const FString TrimmedToken = Token.TrimStartAndEnd();
		if (TrimmedToken.IsEmpty())
		{
			return false;
		}

		if (TrimmedToken.Equals(TEXT("true"), ESearchCase::IgnoreCase))
		{
			OutValue.Kind = EConditionalBreakpointValueKind::Boolean;
			OutValue.BoolValue = true;
			OutValue.StringValue = TEXT("true");
			return true;
		}

		if (TrimmedToken.Equals(TEXT("false"), ESearchCase::IgnoreCase))
		{
			OutValue.Kind = EConditionalBreakpointValueKind::Boolean;
			OutValue.BoolValue = false;
			OutValue.StringValue = TEXT("false");
			return true;
		}

		int64 IntegerValue = 0;
		if (LexTryParseString(IntegerValue, *TrimmedToken))
		{
			OutValue.Kind = EConditionalBreakpointValueKind::Integer;
			OutValue.IntegerValue = IntegerValue;
			OutValue.StringValue = TrimmedToken;
			return true;
		}

		return false;
	}

	FString NormalizeConditionalBreakpointPath(const FString& Operand)
	{
		const FString TrimmedOperand = Operand.TrimStartAndEnd();
		if (TrimmedOperand.IsEmpty() || TrimmedOperand.Contains(TEXT(":")))
		{
			return TrimmedOperand;
		}

		return FString::Printf(TEXT("0:%s"), *TrimmedOperand);
	}

	bool TryResolveConditionalBreakpointValue(FAngelscriptDebugSession& Session, asCContext* Context, const FString& Operand, FConditionalBreakpointValue& OutValue)
	{
		if (TryParseConditionalBreakpointLiteral(Operand, OutValue))
		{
			return true;
		}

		if (Context == nullptr)
		{
			return false;
		}

		FDebuggerValue DebuggerValue;
		int32 Frame = 0;
		if (!Session.GetDebuggerValue(NormalizeConditionalBreakpointPath(Operand), DebuggerValue, &Frame))
		{
			return false;
		}

		OutValue.StringValue = DebuggerValue.Value;
		if (DebuggerValue.Value.Equals(TEXT("true"), ESearchCase::IgnoreCase))
		{
			OutValue.Kind = EConditionalBreakpointValueKind::Boolean;
			OutValue.BoolValue = true;
			return true;
		}

		if (DebuggerValue.Value.Equals(TEXT("false"), ESearchCase::IgnoreCase))
		{
			OutValue.Kind = EConditionalBreakpointValueKind::Boolean;
			OutValue.BoolValue = false;
			return true;
		}

		int64 IntegerValue = 0;
		if (LexTryParseString(IntegerValue, *DebuggerValue.Value))
		{
			OutValue.Kind = EConditionalBreakpointValueKind::Integer;
			OutValue.IntegerValue = IntegerValue;
			return true;
		}

		OutValue.Kind = EConditionalBreakpointValueKind::String;
		return true;
	}

	TOptional<bool> EvaluateConditionalBreakpoint(FAngelscriptDebugSession& Session, asCContext* Context, const FString& Condition, FString* OutFailureReason)
	{
		const FString TrimmedCondition = Condition.TrimStartAndEnd();
		if (TrimmedCondition.IsEmpty())
		{
			return true;
		}

		auto SetFailureReason = [OutFailureReason](const FString& Message)
		{
			if (OutFailureReason != nullptr)
			{
				*OutFailureReason = Message;
			}
		};

		FString LeftOperand;
		FString Operator;
		FString RightOperand;
		if (!ParseConditionalBreakpointOperator(TrimmedCondition, LeftOperand, Operator, RightOperand))
		{
			FConditionalBreakpointValue Value;
			if (!TryResolveConditionalBreakpointValue(Session, Context, TrimmedCondition, Value))
			{
				SetFailureReason(FString::Printf(TEXT("Could not resolve breakpoint condition operand '%s'."), *TrimmedCondition));
				return {};
			}

			switch (Value.Kind)
			{
			case EConditionalBreakpointValueKind::Boolean:
				return Value.BoolValue;

			case EConditionalBreakpointValueKind::Integer:
				return Value.IntegerValue != 0;

			case EConditionalBreakpointValueKind::String:
				return !Value.StringValue.IsEmpty();

			default:
				SetFailureReason(FString::Printf(TEXT("Breakpoint condition '%s' evaluated to an unsupported value kind."), *TrimmedCondition));
				return {};
			}
		}

		FConditionalBreakpointValue LeftValue;
		FConditionalBreakpointValue RightValue;
		if (!TryResolveConditionalBreakpointValue(Session, Context, LeftOperand, LeftValue))
		{
			SetFailureReason(FString::Printf(TEXT("Could not resolve left operand '%s' for conditional breakpoint '%s'."), *LeftOperand, *TrimmedCondition));
			return {};
		}

		if (!TryResolveConditionalBreakpointValue(Session, Context, RightOperand, RightValue))
		{
			SetFailureReason(FString::Printf(TEXT("Could not resolve right operand '%s' for conditional breakpoint '%s'."), *RightOperand, *TrimmedCondition));
			return {};
		}

		const bool bLeftIsNumeric = LeftValue.Kind == EConditionalBreakpointValueKind::Integer || LeftValue.Kind == EConditionalBreakpointValueKind::Boolean;
		const bool bRightIsNumeric = RightValue.Kind == EConditionalBreakpointValueKind::Integer || RightValue.Kind == EConditionalBreakpointValueKind::Boolean;
		if (bLeftIsNumeric && bRightIsNumeric)
		{
			const int64 LeftNumericValue = LeftValue.Kind == EConditionalBreakpointValueKind::Boolean ? (LeftValue.BoolValue ? 1 : 0) : LeftValue.IntegerValue;
			const int64 RightNumericValue = RightValue.Kind == EConditionalBreakpointValueKind::Boolean ? (RightValue.BoolValue ? 1 : 0) : RightValue.IntegerValue;

			if (Operator == TEXT("==")) return LeftNumericValue == RightNumericValue;
			if (Operator == TEXT("!=")) return LeftNumericValue != RightNumericValue;
			if (Operator == TEXT(">"))  return LeftNumericValue > RightNumericValue;
			if (Operator == TEXT(">=")) return LeftNumericValue >= RightNumericValue;
			if (Operator == TEXT("<"))  return LeftNumericValue < RightNumericValue;
			if (Operator == TEXT("<=")) return LeftNumericValue <= RightNumericValue;
		}

		if (Operator == TEXT("==")) return LeftValue.StringValue == RightValue.StringValue;
		if (Operator == TEXT("!=")) return LeftValue.StringValue != RightValue.StringValue;

		SetFailureReason(FString::Printf(TEXT("Conditional breakpoint '%s' uses unsupported operator '%s' for non-numeric values."), *TrimmedCondition, *Operator));
		return {};
	}
}

namespace DataBreakpoint_Windows
{
#if PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER
	static TAtomic<FAngelscriptDebugSession*> GActiveDebugSession { nullptr };
	static PVOID DebugRegisterExceptionHandlerHandle = nullptr;
	static TAtomic<bool> GClearDataBreakpoints { false };

	struct FThreadContextGuard
	{
		HANDLE Thread;
		explicit FThreadContextGuard(HANDLE InThread)
			: Thread(InThread)
		{
			SuspendThread(Thread);
		}

		~FThreadContextGuard()
		{
			ResumeThread(Thread);
		}
	};

	void ApplyBreakpointsToThreadContext(const TArray<FAngelscriptDataBreakpoint>& Breakpoints, CONTEXT& Context)
	{
		Context.Dr7 &= 0xFFFFFFFFFFFFFF00;

		for (uint8 RegisterToModify = 0; RegisterToModify < Breakpoints.Num() && RegisterToModify < FAngelscriptDebugSession::DATA_BREAKPOINT_HARDWARE_LIMIT; RegisterToModify++)
		{
			if (Breakpoints[RegisterToModify].Status != EAngelscriptDataBreakpointStatus::Keep)
			{
				continue;
			}

			switch (RegisterToModify)
			{
			case 0: Context.Dr0 = Breakpoints[RegisterToModify].Address; break;
			case 1: Context.Dr1 = Breakpoints[RegisterToModify].Address; break;
			case 2: Context.Dr2 = Breakpoints[RegisterToModify].Address; break;
			case 3: Context.Dr3 = Breakpoints[RegisterToModify].Address; break;
			}

			Context.Dr7 |= static_cast<DWORD64>(0x1) << (RegisterToModify * 2);

			DWORD64 BreakpointSettings = 0x1; // Writes only
			switch (Breakpoints[RegisterToModify].AddressSize)
			{
			case 1: break;
			case 2: BreakpointSettings |= 0b0100; break;
			case 4: BreakpointSettings |= 0b1100; break;
			case 8: BreakpointSettings |= 0b1000; break;
			}

			Context.Dr7 |= static_cast<DWORD64>(BreakpointSettings) << (16 + RegisterToModify * 4);
		}
	}

	void ApplyBreakpointsToThreadContext(const FAngelscriptActiveDataBreakpoint* Breakpoints, int32 BreakpointCount, CONTEXT& Context)
	{
		Context.Dr7 &= 0xFFFFFFFFFFFFFF00;

		for (uint8 RegisterToModify = 0; RegisterToModify < BreakpointCount; RegisterToModify++)
		{
			if (Breakpoints[RegisterToModify].GetStatus() != EAngelscriptDataBreakpointStatus::Keep)
			{
				continue;
			}

			switch (RegisterToModify)
			{
			case 0: Context.Dr0 = Breakpoints[RegisterToModify].Address; break;
			case 1: Context.Dr1 = Breakpoints[RegisterToModify].Address; break;
			case 2: Context.Dr2 = Breakpoints[RegisterToModify].Address; break;
			case 3: Context.Dr3 = Breakpoints[RegisterToModify].Address; break;
			}

			Context.Dr7 |= static_cast<DWORD64>(0x1) << (RegisterToModify * 2);

			DWORD64 BreakpointSettings = 0x1;
			switch (Breakpoints[RegisterToModify].AddressSize)
			{
			case 1: break;
			case 2: BreakpointSettings |= 0b0100; break;
			case 4: BreakpointSettings |= 0b1100; break;
			case 8: BreakpointSettings |= 0b1000; break;
			}

			Context.Dr7 |= static_cast<DWORD64>(BreakpointSettings) << (16 + RegisterToModify * 4);
		}
	}

	static HANDLE GetThreadAgnosticCurrentThreadHandle()
	{
		HANDLE RealHandle = nullptr;
		if (!DuplicateHandle(GetCurrentProcess(),
			GetCurrentThread(),
			GetCurrentProcess(),
			&RealHandle,
			0,
			1,
			DUPLICATE_SAME_ACCESS))
		{
			return nullptr;
		}
		return RealHandle;
	}

	struct FUpdateDebugRegisterThread : FRunnable
	{
		explicit FUpdateDebugRegisterThread(HANDLE InThreadToDebug, const TArray<FAngelscriptDataBreakpoint>& InBreakpoints)
			: ThreadToDebug(InThreadToDebug)
			, Breakpoints(InBreakpoints)
		{
			if (ThreadToDebug != nullptr)
			{
				Thread.Reset(FRunnableThread::Create(this, TEXT("Angelscript Update Debug Register Thread"), 0, TPri_Highest));
			}
		}

		~FUpdateDebugRegisterThread()
		{
			if (Thread.IsValid())
			{
				Thread->WaitForCompletion();
			}
			if (ThreadToDebug != nullptr)
			{
				CloseHandle(ThreadToDebug);
			}
		}

		virtual uint32 Run() override
		{
			CONTEXT Context;
			memset(&Context, 0, sizeof(Context));
			Context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
			FThreadContextGuard ContextGuard(ThreadToDebug);

			if (!GetThreadContext(ThreadToDebug, &Context))
			{
				UE_LOG(Angelscript, Error, TEXT("FUpdateDebugRegisterThread: Failed to get ThreadContext!"));
				return INDEX_NONE;
			}

			Context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
			Context.Dr7 &= 0x0000000000003F00;
			Context.Dr7 |= 0x001000000000;

			ApplyBreakpointsToThreadContext(Breakpoints, Context);

			if (!SetThreadContext(ThreadToDebug, &Context))
			{
				UE_LOG(Angelscript, Error, TEXT("FUpdateDebugRegisterThread: Failed to set ThreadContext!"));
				return INDEX_NONE;
			}

			return 0;
		}

	private:
		HANDLE ThreadToDebug;
		TArray<FAngelscriptDataBreakpoint> Breakpoints;
		TUniquePtr<FRunnableThread> Thread;
	};

	LONG WINAPI DebugRegisterExceptionHandler(EXCEPTION_POINTERS* ExceptionInfo)
	{
		if (ExceptionInfo->ExceptionRecord->ExceptionCode == EXCEPTION_SINGLE_STEP && (ExceptionInfo->ContextRecord->Dr6 & 0xF) > 0)
		{
			FAngelscriptDebugSession* Session = GActiveDebugSession.Load();
			if (Session == nullptr)
			{
				return EXCEPTION_CONTINUE_SEARCH;
			}
			const int32 ActiveBreakpointCount = FMath::Min(Session->ActiveDataBreakpointCount.Load(), FAngelscriptDebugSession::DATA_BREAKPOINT_HARDWARE_LIMIT);

			bool bCppBreakpointTriggered = false;
			bool bBreakpointTriggered = false;
			for (uint8 i = 0; i < FAngelscriptDebugSession::DATA_BREAKPOINT_HARDWARE_LIMIT; i++)
			{
				if (i >= ActiveBreakpointCount)
				{
					continue;
				}

				if ((ExceptionInfo->ContextRecord->Dr6 & (static_cast<DWORD64>(0x1) << i)) == 0)
				{
					continue;
				}

				auto& Breakpoint = Session->ActiveDataBreakpoints[i];
				if (Breakpoint.GetStatus() != EAngelscriptDataBreakpointStatus::Keep)
				{
					continue;
				}

				const int32 PreviousHitCount = Breakpoint.HitCount.Load();
				bool bTriggeredThisIteration = false;
				if (PreviousHitCount > 0)
				{
					const int32 NewHitCount = PreviousHitCount - 1;
					Breakpoint.HitCount.Store(NewHitCount);

					if (NewHitCount == 0)
					{
						Breakpoint.SetStatus(EAngelscriptDataBreakpointStatus::Remove_ReachedHitCount);
						Breakpoint.bTriggered.Store(true);
						bTriggeredThisIteration = true;
					}
				}
				else
				{
					Breakpoint.bTriggered.Store(true);
					bTriggeredThisIteration = true;
				}

				asCContext* Context = (asCContext*)asGetActiveContext();
				Breakpoint.SetContext(Context);
				bCppBreakpointTriggered |= (bTriggeredThisIteration && Breakpoint.bCppBreakpoint);
				bBreakpointTriggered |= bTriggeredThisIteration || Breakpoint.bTriggered.Load();
			}

			if (bBreakpointTriggered)
			{
				Session->bBreakNextScriptLine.Store(true);
				ApplyBreakpointsToThreadContext(Session->ActiveDataBreakpoints, ActiveBreakpointCount, *ExceptionInfo->ContextRecord);
			}

			ExceptionInfo->ContextRecord->Dr6 &= (~static_cast<DWORD>(0)) & 0x0;
			ExceptionInfo->ContextRecord->ContextFlags |= CONTEXT_DEBUG_REGISTERS;

			if (bCppBreakpointTriggered && FPlatformMisc::IsDebuggerPresent())
			{
				UE_DEBUG_BREAK();
			}

			if (GClearDataBreakpoints.Load())
			{
				for (int32 i = 0; i < ActiveBreakpointCount; i++)
				{
					Session->ActiveDataBreakpoints[i].bTriggered.Store(false);
					Session->ActiveDataBreakpoints[i].SetStatus(EAngelscriptDataBreakpointStatus::Remove_ReachedHitCount);
				}

				GClearDataBreakpoints.Store(false);
				Session->bBreakNextScriptLine.Store(false);
			}
			else if (bBreakpointTriggered)
			{
				Session->bBreakNextScriptLine.Store(true);
			}

			if (FAngelscriptEngine* OwnerEngine = Session->GetOwnerEngine())
			{
				OwnerEngine->UpdateLineCallbackState();
			}

			return EXCEPTION_CONTINUE_EXECUTION;
		}

		return EXCEPTION_CONTINUE_SEARCH;
	}
#endif
}

void ClearAllAngelscriptDataBreakpointsFromHandler()
{
#if PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER
	DataBreakpoint_Windows::GClearDataBreakpoints = true;
#endif
}

FAngelscriptDebugSession::FAngelscriptDebugSession(FAngelscriptEngine* InOwnerEngine)
	: OwnerEngine(InOwnerEngine)
{
#if PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER
	DataBreakpoint_Windows::GActiveDebugSession.Store(this);
	if (DataBreakpoint_Windows::DebugRegisterExceptionHandlerHandle)
	{
		::RemoveVectoredExceptionHandler(DataBreakpoint_Windows::DebugRegisterExceptionHandlerHandle);
	}
	DataBreakpoint_Windows::DebugRegisterExceptionHandlerHandle = ::AddVectoredExceptionHandler(0, DataBreakpoint_Windows::DebugRegisterExceptionHandler);
#endif
}

FAngelscriptDebugSession::~FAngelscriptDebugSession()
{
	// Disarm hardware debug registers BEFORE removing the VEH handler so no
	// lingering DR0-DR3 write can trigger an unhandled EXCEPTION_SINGLE_STEP.
	ClearAllDataBreakpoints();

#if PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER
	FAngelscriptDebugSession* ExpectedSession = this;
	if (DataBreakpoint_Windows::GActiveDebugSession.CompareExchange(ExpectedSession, nullptr))
	{
		if (DataBreakpoint_Windows::DebugRegisterExceptionHandlerHandle)
		{
			::RemoveVectoredExceptionHandler(DataBreakpoint_Windows::DebugRegisterExceptionHandlerHandle);
			DataBreakpoint_Windows::DebugRegisterExceptionHandlerHandle = nullptr;
		}
	}
#endif

	ResetState();

	if (OwnerEngine != nullptr)
	{
		OwnerEngine->UpdateLineCallbackState();
	}
}

FAngelscriptEngine& FAngelscriptDebugSession::GetEngine() const
{
	return OwnerEngine != nullptr ? *OwnerEngine : FAngelscriptEngine::Get();
}

FString FAngelscriptDebugSession::CanonizeFilename(const FString& Filename)
{
	return Filename.Replace(TEXT("\\"), TEXT("/"));
}

void FAngelscriptDebugSession::BeginSession()
{
	bIsDebugging = true;
	bPauseRequested = false;
	bBreakNextScriptLine.Store(false);
	BreakOptions.Empty();
	GetEngine().UpdateLineCallbackState();
}

void FAngelscriptDebugSession::EndSession()
{
	bIsDebugging = false;
	bPauseRequested = false;
	bIsPaused = false;
	bBreakNextScriptLine.Store(false);
	ConditionBreakFrame = -1;
	ConditionBreakFunction = nullptr;
	ClearAllBreakpoints();

	if (OwnerEngine != nullptr)
	{
		OwnerEngine->UpdateLineCallbackState();
	}
	else if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		CurrentEngine->UpdateLineCallbackState();
	}
}

void FAngelscriptDebugSession::ResetState()
{
	bIsDebugging = false;
	bPauseRequested = false;
	bIsPaused = false;
	bIsEvaluatingDebuggerWatch = false;
	bBreakNextScriptLine.Store(false);

	for (auto& Elem : Breakpoints)
	{
		if (Elem.Value.IsValid() && Elem.Value->Module.IsValid())
		{
			auto* Module = static_cast<asCModule*>(Elem.Value->Module->ScriptModule);
			if (Module != nullptr)
			{
				Module->hasBreakPoints = false;
			}
		}
	}

	Breakpoints.Empty();
	SectionBreakpoints.Empty();
	BreakpointCount = 0;

	if (DataBreakpoints.Num() > 0)
	{
		DataBreakpoints.Reset();
		RebuildActiveDataBreakpoints();
	}
	else
	{
		RebuildActiveDataBreakpoints();
	}

	IgnoreBreakSection = nullptr;
	IgnoreBreakLine = -1;
	ConditionBreakFunction = nullptr;
	ConditionBreakFrame = -1;
	StackFrameThis.Empty();
}

void FAngelscriptDebugSession::RequestPause()
{
	bBreakNextScriptLine.Store(true);
	bPauseRequested = true;
	ConditionBreakFrame = -1;
	ConditionBreakFunction = nullptr;
	GetEngine().UpdateLineCallbackState();
}

void FAngelscriptDebugSession::RequestContinue()
{
	bIsPaused = false;
	bBreakNextScriptLine.Store(false);
	bPauseRequested = false;
	ConditionBreakFrame = -1;
	ConditionBreakFunction = nullptr;
	GetEngine().UpdateLineCallbackState();
}

void FAngelscriptDebugSession::RequestStepIn()
{
	bBreakNextScriptLine.Store(true);
	bPauseRequested = false;
	bIsPaused = false;
	ConditionBreakFrame = -1;
	ConditionBreakFunction = nullptr;
	GetEngine().UpdateLineCallbackState();
}

void FAngelscriptDebugSession::RequestStepOver()
{
	bBreakNextScriptLine.Store(true);
	bPauseRequested = false;
	bIsPaused = false;

	auto* Context = asGetActiveContext();
	if (Context != nullptr)
	{
		const int32 CallstackSize = Context->GetCallstackSize();
		ConditionBreakFrame = CallstackSize - 1;
		ConditionBreakFunction = Context->GetFunction(0);
	}
	else
	{
		ConditionBreakFrame = -1;
		ConditionBreakFunction = nullptr;
	}

	GetEngine().UpdateLineCallbackState();
}

void FAngelscriptDebugSession::RequestStepOut()
{
	bBreakNextScriptLine.Store(true);
	bPauseRequested = false;
	bIsPaused = false;

	auto* Context = asGetActiveContext();
	if (Context != nullptr && Context->GetCallstackSize() >= 2)
	{
		const int32 CallstackSize = Context->GetCallstackSize();
		ConditionBreakFrame = CallstackSize - 2;
		ConditionBreakFunction = Context->GetFunction(1);
	}
	else
	{
		bBreakNextScriptLine.Store(false);
		ConditionBreakFrame = -1;
		ConditionBreakFunction = nullptr;
	}

	GetEngine().UpdateLineCallbackState();
}

void FAngelscriptDebugSession::SetSourceBreakpoints(
	const FString& Filename,
	const FString& ModuleName,
	const TArray<FAngelscriptSourceBreakpointRequest>& Requests,
	TArray<FAngelscriptResolvedBreakpoint>& OutResolved)
{
	OutResolved.Reset();

	const FString CanonizedFilename = CanonizeFilename(Filename);
	FAngelscriptEngine& Manager = GetEngine();
	TSharedPtr<FAngelscriptModuleDesc> ModuleDesc = Manager.GetModuleByFilenameOrModuleName(CanonizedFilename, ModuleName);

	const FString Key = ModuleDesc.IsValid() ? ModuleDesc->ModuleName : CanonizedFilename;
	TSharedPtr<FAngelscriptFileBreakpoints>& Active = Breakpoints.FindOrAdd(Key);
	if (!Active.IsValid())
	{
		Active = MakeShared<FAngelscriptFileBreakpoints>();
	}

	// Clear existing breakpoints for this source file first (DAP setBreakpoints replaces all breakpoints in a source).
	BreakpointCount -= Active->Lines.Num();
	if (BreakpointCount < 0)
	{
		BreakpointCount = 0;
	}
	Active->Lines.Empty();
	Active->LineToBreakpointId.Empty();
	Active->Conditions.Empty();
	Active->LogMessages.Empty();
	Active->Module = ModuleDesc;

	if (ModuleDesc.IsValid())
	{
		if (asCModule* ExistingModule = static_cast<asCModule*>(ModuleDesc->ScriptModule))
		{
			ExistingModule->hasBreakPoints = false;
		}
	}

	for (const FAngelscriptSourceBreakpointRequest& Req : Requests)
	{
		FAngelscriptResolvedBreakpoint Resolved;
		Resolved.Id = NextBreakpointId++;
		Resolved.SourcePath = Filename;
		Resolved.Line = Req.Line;

		const int32 WantedLine = Req.Line;
		int32 CodeLine = -1;

		if (!ModuleDesc.IsValid())
		{
			// Module not yet loaded; store pending breakpoint at requested line so HotReload/ReapplyBreakpoints binds it later.
			CodeLine = WantedLine;
			Resolved.bVerified = false;
			Resolved.Message = TEXT("Module not loaded yet; breakpoint pending.");
		}
		else
		{
			asCModule* FoundModule = static_cast<asCModule*>(ModuleDesc->ScriptModule);
			if (FoundModule != nullptr)
			{
				int32 BestLine = -1;
				auto ConsiderFunction = [&](asCScriptFunction* Func)
				{
					if (Func == nullptr || Func->GetFuncType() != asFUNC_SCRIPT)
					{
						return;
					}
					const int32 LineInFunc = Func->FindNextLineWithCode(WantedLine);
					if (LineInFunc == -1 || LineInFunc < WantedLine)
					{
						return;
					}
					if (BestLine == -1 || (LineInFunc - WantedLine) < (BestLine - WantedLine))
					{
						BestLine = LineInFunc;
					}
				};

				for (int32 i = 0, Count = FoundModule->scriptFunctions.GetLength(); i < Count; ++i)
				{
					ConsiderFunction(FoundModule->scriptFunctions[i]);
				}

				const asUINT ObjectTypeCount = FoundModule->GetObjectTypeCount();
				for (asUINT TypeIdx = 0; TypeIdx < ObjectTypeCount; ++TypeIdx)
				{
					asITypeInfo* TypeInfo = FoundModule->GetObjectTypeByIndex(TypeIdx);
					if (TypeInfo == nullptr)
					{
						continue;
					}
					const asUINT MethodCount = TypeInfo->GetMethodCount();
					for (asUINT MethodIdx = 0; MethodIdx < MethodCount; ++MethodIdx)
					{
						ConsiderFunction(static_cast<asCScriptFunction*>(TypeInfo->GetMethodByIndex(MethodIdx)));
					}
				}

				if (BestLine != -1)
				{
					CodeLine = BestLine;
					Resolved.bVerified = true;
					Resolved.Line = CodeLine;
				}
				else
				{
					Resolved.bVerified = false;
					Resolved.Message = TEXT("No executable code found at or after requested line.");
				}
			}
			else
			{
				CodeLine = WantedLine;
				Resolved.bVerified = false;
				Resolved.Message = TEXT("Script module has no compiled bytecode.");
			}
		}

		const bool bDuplicateBreakpoint = CodeLine != -1 && Active->Lines.Contains(CodeLine);
		if (CodeLine != -1 && !bDuplicateBreakpoint)
		{
			Active->Lines.Add(CodeLine);
			Active->LineToBreakpointId.Add(CodeLine, Resolved.Id);
			BreakpointCount += 1;

			if (!Req.Condition.IsEmpty())
			{
				Active->Conditions.Add(CodeLine, Req.Condition);
			}
			if (!Req.LogMessage.IsEmpty())
			{
				Active->LogMessages.Add(CodeLine, Req.LogMessage);
			}

			if (ModuleDesc.IsValid())
			{
				if (asCModule* FoundModule = static_cast<asCModule*>(ModuleDesc->ScriptModule))
				{
					FoundModule->hasBreakPoints = true;
				}
			}
		}
		else if (bDuplicateBreakpoint)
		{
			Resolved.bVerified = false;
			Resolved.Message = TEXT("Duplicate breakpoint on resolved executable line.");
		}

		OutResolved.Add(MoveTemp(Resolved));
	}

	SectionBreakpoints.Empty();
	Manager.UpdateLineCallbackState();
}

void FAngelscriptDebugSession::SetExceptionFilters(const TArray<FString>& Filters)
{
	bBreakOnAllExceptions = false;
	bBreakOnUncaughtExceptions = false;

	for (const FString& Filter : Filters)
	{
		if (Filter.Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			bBreakOnAllExceptions = true;
		}
		else if (Filter.Equals(TEXT("uncaught"), ESearchCase::IgnoreCase))
		{
			bBreakOnUncaughtExceptions = true;
		}
	}
}

void FAngelscriptDebugSession::ClearAllBreakpoints()
{
	for (auto& Elem : Breakpoints)
	{
		if (Elem.Value.IsValid() && Elem.Value->Module.IsValid())
		{
			auto* Module = static_cast<asCModule*>(Elem.Value->Module->ScriptModule);
			if (Module != nullptr)
			{
				Module->hasBreakPoints = false;
			}
		}
	}
	Breakpoints.Empty();
	SectionBreakpoints.Empty();
	BreakpointCount = 0;

	ClearAllDataBreakpoints();
}

void FAngelscriptDebugSession::ReapplyBreakpoints()
{
	FAngelscriptEngine& Manager = GetEngine();
	SectionBreakpoints.Empty();

	TArray<TPair<FString, FString>> KeysToMigrate;
	for (auto& BreakpointElem : Breakpoints)
	{
		TSharedPtr<FAngelscriptFileBreakpoints> FileBreakpoints = BreakpointElem.Value;
		if (!FileBreakpoints.IsValid() || FileBreakpoints->Lines.Num() == 0)
		{
			if (FileBreakpoints.IsValid())
			{
				FileBreakpoints->Module = nullptr;
			}
			continue;
		}

		TSharedPtr<FAngelscriptModuleDesc> ModuleDesc = Manager.GetModuleByFilenameOrModuleName(BreakpointElem.Key, BreakpointElem.Key);
		FileBreakpoints->Module = ModuleDesc;

		if (ModuleDesc.IsValid())
		{
			if (asCModule* ScriptModule = static_cast<asCModule*>(ModuleDesc->ScriptModule))
			{
				ScriptModule->hasBreakPoints = true;
			}
			if (BreakpointElem.Key != ModuleDesc->ModuleName)
			{
				KeysToMigrate.Emplace(BreakpointElem.Key, ModuleDesc->ModuleName);
			}
		}
	}

	for (const TPair<FString, FString>& Migration : KeysToMigrate)
	{
		TSharedPtr<FAngelscriptFileBreakpoints> Pending = Breakpoints.FindAndRemoveChecked(Migration.Key);
		TSharedPtr<FAngelscriptFileBreakpoints>& Dest = Breakpoints.FindOrAdd(Migration.Value);
		if (!Dest.IsValid())
		{
			Dest = Pending;
		}
		else
		{
			// Merge pending lines into the already-registered module entry without duplicating BreakpointCount.
			for (int32 Line : Pending->Lines)
			{
				if (!Dest->Lines.Contains(Line))
				{
					Dest->Lines.Add(Line);
					if (const int32* Id = Pending->LineToBreakpointId.Find(Line))
					{
						Dest->LineToBreakpointId.Add(Line, *Id);
					}
					if (const FString* Cond = Pending->Conditions.Find(Line))
					{
						Dest->Conditions.Add(Line, *Cond);
					}
					if (const FString* LogMsg = Pending->LogMessages.Find(Line))
					{
						Dest->LogMessages.Add(Line, *LogMsg);
					}
				}
				else
				{
					BreakpointCount = FMath::Max(0, BreakpointCount - 1);
				}
			}
			Dest->Module = Pending->Module;
		}
	}

	Manager.UpdateLineCallbackState();
}

void FAngelscriptDebugSession::SetDataBreakpoints(const TArray<FAngelscriptDataBreakpoint>& InBreakpoints)
{
	DataBreakpoints = InBreakpoints;
	if (DataBreakpoints.Num() > DATA_BREAKPOINT_HARDWARE_LIMIT)
	{
		DataBreakpoints.SetNum(DATA_BREAKPOINT_HARDWARE_LIMIT);
	}
	UpdateDataBreakpoints();
}

void FAngelscriptDebugSession::ClearAllDataBreakpoints()
{
	const bool bHadAny = DataBreakpoints.Num() > 0;
	DataBreakpoints.Reset();
	RebuildActiveDataBreakpoints();
	if (bHadAny)
	{
		UpdateDataBreakpoints();
	}
}

void FAngelscriptDebugSession::RebuildActiveDataBreakpoints()
{
	ActiveDataBreakpointCount.Store(0);

	const int32 BreakpointCountToCopy = FMath::Min(DataBreakpoints.Num(), DATA_BREAKPOINT_HARDWARE_LIMIT);
	for (int32 BreakpointIndex = 0; BreakpointIndex < BreakpointCountToCopy; ++BreakpointIndex)
	{
		ActiveDataBreakpoints[BreakpointIndex].CopyFrom(DataBreakpoints[BreakpointIndex]);
	}

	for (int32 BreakpointIndex = BreakpointCountToCopy; BreakpointIndex < DATA_BREAKPOINT_HARDWARE_LIMIT; ++BreakpointIndex)
	{
		ActiveDataBreakpoints[BreakpointIndex].Reset();
	}

	ActiveDataBreakpointCount.Store(BreakpointCountToCopy);
}

void FAngelscriptDebugSession::SyncActiveDataBreakpointsToAuthoritativeState()
{
	const int32 BreakpointCountToSync = FMath::Min(DataBreakpoints.Num(), ActiveDataBreakpointCount.Load());
	for (int32 BreakpointIndex = 0; BreakpointIndex < BreakpointCountToSync; ++BreakpointIndex)
	{
		ActiveDataBreakpoints[BreakpointIndex].CopyTo(DataBreakpoints[BreakpointIndex]);
	}
}

void FAngelscriptDebugSession::UpdateDataBreakpoints()
{
	RebuildActiveDataBreakpoints();

#if PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER
	{
		DataBreakpoint_Windows::FUpdateDebugRegisterThread UpdateDebugRegisters(
			DataBreakpoint_Windows::GetThreadAgnosticCurrentThreadHandle(),
			DataBreakpoints);
	}
#endif

	GetEngine().UpdateLineCallbackState();
}

bool FAngelscriptDebugSession::QueryDataBreakpointInfo(const FString& Path, int32 FrameId, FAngelscriptDataBreakpointInfo& OutInfo)
{
	OutInfo = FAngelscriptDataBreakpointInfo();

#if !(PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER)
	OutInfo.bSupported = false;
	OutInfo.Description = TEXT("Hardware data breakpoints are only supported on Windows.");
	return true;
#else
	FDebuggerValue Value;
	int32 Frame = FrameId;
	if (!GetDebuggerValue(Path, Value, &Frame))
	{
		return false;
	}

	const uint64 Address = reinterpret_cast<uint64>(Value.GetAddressToMonitor());
	const uint8 Size = Value.GetAddressToMonitorValueSize();
	if (Address == 0 || (Size != 1 && Size != 2 && Size != 4 && Size != 8))
	{
		OutInfo.bSupported = false;
		OutInfo.Description = FString::Printf(TEXT("Variable '%s' does not have a monitorable 1/2/4/8-byte memory address."), *Path);
		return true;
	}

	const FString DisplayName = Value.Name.IsEmpty() ? Path : Value.Name;
	OutInfo.bSupported = true;
	OutInfo.DataId = FString::Printf(TEXT("addr:0x%llx:%u:%s"), Address, static_cast<uint32>(Size), *DisplayName);
	OutInfo.Description = FString::Printf(TEXT("%s (0x%llx, %u bytes)"), *DisplayName, Address, static_cast<uint32>(Size));
	OutInfo.AccessTypes.Add(TEXT("write"));
	OutInfo.bCanPersist = false;
	return true;
#endif
}

bool FAngelscriptDebugSession::TryParseDataBreakpointId(const FString& DataId, uint64& OutAddress, uint8& OutSize, FString& OutName)
{
	OutAddress = 0;
	OutSize = 0;
	OutName.Reset();

	if (!DataId.StartsWith(TEXT("addr:")))
	{
		return false;
	}

	const FString Remainder = DataId.RightChop(5);
	FString AddrStr;
	FString Rest;
	if (!Remainder.Split(TEXT(":"), &AddrStr, &Rest))
	{
		return false;
	}

	FString SizeStr;
	if (!Rest.Split(TEXT(":"), &SizeStr, &OutName))
	{
		SizeStr = Rest;
		OutName = AddrStr;
	}

	if (AddrStr.StartsWith(TEXT("0x")) || AddrStr.StartsWith(TEXT("0X")))
	{
		AddrStr = AddrStr.RightChop(2);
	}
	if (AddrStr.IsEmpty())
	{
		return false;
	}

	uint64 ParsedAddr = 0;
	for (const TCHAR Ch : AddrStr)
	{
		uint64 Digit = 0;
		if (Ch >= TEXT('0') && Ch <= TEXT('9')) Digit = static_cast<uint64>(Ch - TEXT('0'));
		else if (Ch >= TEXT('a') && Ch <= TEXT('f')) Digit = static_cast<uint64>(10 + (Ch - TEXT('a')));
		else if (Ch >= TEXT('A') && Ch <= TEXT('F')) Digit = static_cast<uint64>(10 + (Ch - TEXT('A')));
		else return false;
		ParsedAddr = (ParsedAddr << 4) | Digit;
	}

	int32 ParsedSize = 0;
	if (!LexTryParseString(ParsedSize, *SizeStr))
	{
		return false;
	}
	if (ParsedAddr == 0 || (ParsedSize != 1 && ParsedSize != 2 && ParsedSize != 4 && ParsedSize != 8))
	{
		return false;
	}

	OutAddress = ParsedAddr;
	OutSize = static_cast<uint8>(ParsedSize);
	return true;
}

void FAngelscriptDebugSession::ProcessException(asIScriptContext* Context)
{
	if (bIsPaused)
	{
		return;
	}

	if (OnPollTransport)
	{
		OnPollTransport();
	}

	if (!bIsDebugging || !ShouldBreakOnException())
	{
		return;
	}

	FAngelscriptStoppedInfo StopInfo;
	StopInfo.Reason = TEXT("exception");
	StopInfo.Description = TEXT("Paused on exception");

	if (Context != nullptr)
	{
		if (const ANSICHAR* ExceptionString = Context->GetExceptionString())
		{
			StopInfo.Text = ANSI_TO_TCHAR(ExceptionString);
		}
	}

	LastExceptionId = TEXT("AngelscriptException");
	LastExceptionDescription = StopInfo.Text.IsEmpty() ? StopInfo.Description : StopInfo.Text;

	PauseExecution(&StopInfo);
}

FString FAngelscriptDebugSession::FormatLogMessage(asCContext* Context, const FString& Template)
{
	FString Result;
	Result.Reserve(Template.Len() + 32);

	const int32 Len = Template.Len();
	for (int32 i = 0; i < Len; ++i)
	{
		const TCHAR Ch = Template[i];
		if (Ch == TEXT('{'))
		{
			if (i + 1 < Len && Template[i + 1] == TEXT('{'))
			{
				Result.AppendChar(TEXT('{'));
				++i;
				continue;
			}

			int32 CloseIndex = INDEX_NONE;
			for (int32 j = i + 1; j < Len; ++j)
			{
				if (Template[j] == TEXT('}'))
				{
					CloseIndex = j;
					break;
				}
			}

			if (CloseIndex != INDEX_NONE)
			{
				const FString Expr = Template.Mid(i + 1, CloseIndex - i - 1).TrimStartAndEnd();
				if (!Expr.IsEmpty() && Context != nullptr)
				{
					FDebuggerValue EvalVal;
					int32 Frame = 0;
					if (GetDebuggerValue(NormalizeConditionalBreakpointPath(Expr), EvalVal, &Frame))
					{
						Result.Append(EvalVal.Value);
					}
					else
					{
						Result.Append(TEXT("<unavailable:"));
						Result.Append(Expr);
						Result.AppendChar(TEXT('>'));
					}
				}
				i = CloseIndex;
				continue;
			}
		}
		else if (Ch == TEXT('}') && i + 1 < Len && Template[i + 1] == TEXT('}'))
		{
			Result.AppendChar(TEXT('}'));
			++i;
			continue;
		}

		Result.AppendChar(Ch);
	}

	return Result;
}

void FAngelscriptDebugSession::ProcessScriptLine(asCContext* Context)
{
	TOptional<FAngelscriptEngineScope> EngineScope;
	if (OwnerEngine != nullptr)
	{
		EngineScope.Emplace(*OwnerEngine);
	}

	if (!bIsDebugging || bIsPaused || IsEngineExitRequested())
	{
		return;
	}

	const bool bHadPendingLineBreakBeforePolling = bBreakNextScriptLine.Load();
	if (OnPollTransport)
	{
		OnPollTransport();
	}

	if (!bIsDebugging || bIsPaused)
	{
		return;
	}

	if (!bHadPendingLineBreakBeforePolling && bPauseRequested && bBreakNextScriptLine.Load())
	{
		return;
	}

	if (DataBreakpoints.Num() > 0 && bBreakNextScriptLine.Load())
	{
		SyncActiveDataBreakpointsToAuthoritativeState();

		TArray<FString> TriggeredBreakpoints;
		bool bAnyRemoved = false;

		for (int32 i = DataBreakpoints.Num() - 1; i >= 0; --i)
		{
			FAngelscriptDataBreakpoint& Breakpoint = DataBreakpoints[i];
			if (Breakpoint.bTriggered)
			{
				if (bBreakNextScriptLine.Load())
				{
					bBreakNextScriptLine.Store(false);
					GetEngine().UpdateLineCallbackState();
				}

				FString InfoText;
				switch (Breakpoint.Status)
				{
				case EAngelscriptDataBreakpointStatus::Keep:
					InfoText = Breakpoint.Context == nullptr
						? FString::Printf(TEXT("Data breakpoint (%s) triggered in C++!"), *Breakpoint.Name)
						: FString::Printf(TEXT("Data breakpoint (%s) triggered!"), *Breakpoint.Name);
					break;
				case EAngelscriptDataBreakpointStatus::Remove_OutOfScope:
					InfoText = FString::Printf(TEXT("Variable Out Of Scope (%s), Data Breakpoint disabled!"), *Breakpoint.Name);
					break;
				case EAngelscriptDataBreakpointStatus::Remove_ReachedHitCount:
					InfoText = Breakpoint.Context == nullptr
						? FString::Printf(TEXT("Data breakpoint (%s) triggered in C++! (HitCount reached, Data Breakpoint disabled!)"), *Breakpoint.Name)
						: FString::Printf(TEXT("Data breakpoint (%s) triggered! (HitCount reached, Data Breakpoint disabled!)"), *Breakpoint.Name);
					break;
				}

				TriggeredBreakpoints.Add(MoveTemp(InfoText));
				Breakpoint.bTriggered = false;
				if (i < DATA_BREAKPOINT_HARDWARE_LIMIT)
				{
					ActiveDataBreakpoints[i].bTriggered.Store(false);
				}
			}

			if (Breakpoint.Status != EAngelscriptDataBreakpointStatus::Keep)
			{
				DataBreakpoints.RemoveAtSwap(i);
				bAnyRemoved = true;
			}
		}

		if (bAnyRemoved)
		{
			UpdateDataBreakpoints();
		}
		else if (TriggeredBreakpoints.Num() > 0)
		{
			RebuildActiveDataBreakpoints();
		}

		for (const FString& InfoText : TriggeredBreakpoints)
		{
			FAngelscriptStoppedInfo StopInfo;
			StopInfo.Reason = TEXT("data breakpoint");
			StopInfo.Description = TEXT("Paused on data breakpoint");
			StopInfo.Text = InfoText;
			PauseExecution(&StopInfo);
		}
	}

	bool bWasPause = false;
	bool bWasStep = false;
	bool bWasIgnored = false;
	int32 HitBreakpointId = -1;

	if (bBreakNextScriptLine.Load())
	{
		bool bShouldBreak = true;

		if (ConditionBreakFrame != -1 && ConditionBreakFunction != nullptr)
		{
			const int32 CallstackSize = Context->GetCallstackSize();
			const int32 CheckFrame = CallstackSize - ConditionBreakFrame - 1;
			if (CheckFrame > 0 && Context->GetFunction(CheckFrame) == ConditionBreakFunction)
			{
				bShouldBreak = false;
			}
		}

		if (bShouldBreak)
		{
			bWasPause = bPauseRequested;
			bWasStep = !bWasPause;
			bIsPaused = true;
			bBreakNextScriptLine.Store(false);
			bPauseRequested = false;

			ConditionBreakFrame = -1;
			ConditionBreakFunction = nullptr;

			GetEngine().UpdateLineCallbackState();
		}
	}
	if (!bIsPaused && BreakpointCount > 0 && Context->m_currentFunction != nullptr)
	{
		asCModule* FunctionModule = Context->m_currentFunction->module;
		if (FunctionModule == nullptr && Context->m_currentFunction->objectType != nullptr)
		{
			FunctionModule = Context->m_currentFunction->objectType->module;
		}

		// Fast path: if we know the module and it has no breakpoints, skip immediately.
		if (FunctionModule == nullptr || FunctionModule->hasBreakPoints)
		{
			const char* Section = nullptr;
			const int32 Line = Context->GetLineNumber(0, nullptr, &Section);

			if (Section != nullptr)
			{
				if (Line == IgnoreBreakLine && Section == IgnoreBreakSection)
				{
					bWasIgnored = true;
				}

				TSharedPtr<FAngelscriptFileBreakpoints>& ActiveBreakpoints = SectionBreakpoints.FindOrAdd(Section);
				if (!ActiveBreakpoints.IsValid())
				{
					FString ModuleKey;
					if (FunctionModule != nullptr)
					{
						const char* RawModuleName = FunctionModule->baseModuleName.GetLength() > 0
							? FunctionModule->baseModuleName.AddressOf()
							: FunctionModule->GetName();
						ModuleKey = ANSI_TO_TCHAR(RawModuleName);
					}
					else
					{
						const FString SectionStr = CanonizeFilename(ANSI_TO_TCHAR(Section));
						if (TSharedPtr<FAngelscriptModuleDesc> ModDesc = GetEngine().GetModuleByFilenameOrModuleName(SectionStr, SectionStr))
						{
							ModuleKey = ModDesc->ModuleName;
						}
						else
						{
							ModuleKey = SectionStr;
						}
					}

					TSharedPtr<FAngelscriptFileBreakpoints>& BreakpointStore = Breakpoints.FindOrAdd(ModuleKey);
					if (!BreakpointStore.IsValid())
					{
						BreakpointStore = MakeShared<FAngelscriptFileBreakpoints>();
					}

					ActiveBreakpoints = BreakpointStore;
				}

				if (ActiveBreakpoints->Lines.Contains(Line) && !bWasIgnored)
				{
					bool bConditionAllowsBreak = true;
					if (const FString* ConditionExpression = ActiveBreakpoints->Conditions.Find(Line))
					{
						FString ConditionFailureReason;
						const TOptional<bool> EvaluatedCondition = EvaluateConditionalBreakpoint(*this, Context, *ConditionExpression, &ConditionFailureReason);
						if (EvaluatedCondition.IsSet())
						{
							bConditionAllowsBreak = EvaluatedCondition.GetValue();
						}
						else
						{
							UE_LOG(Angelscript, Warning, TEXT("Failed to evaluate conditional breakpoint '%s' at %s:%d. %s"),
								**ConditionExpression,
								ANSI_TO_TCHAR(Section),
								Line,
								*ConditionFailureReason);
							bConditionAllowsBreak = true;
						}
					}

					if (bConditionAllowsBreak && ShouldBreakOnActiveSide())
					{
						// Logpoints emit output without pausing execution.
						if (const FString* LogTemplate = ActiveBreakpoints->LogMessages.Find(Line))
						{
							const FString Formatted = FormatLogMessage(Context, *LogTemplate);
							if (OnOutput)
							{
								OnOutput(TEXT("console"), Formatted + TEXT("\n"), ANSI_TO_TCHAR(Section), Line);
							}
							IgnoreBreakLine = Line;
							IgnoreBreakSection = Section;
							bWasIgnored = true;
						}
						else
						{
							bIsPaused = true;
							bBreakNextScriptLine.Store(false);
							bPauseRequested = false;
							ConditionBreakFrame = -1;
							ConditionBreakFunction = nullptr;
							IgnoreBreakLine = Line;
							IgnoreBreakSection = Section;
							if (const int32* FoundId = ActiveBreakpoints->LineToBreakpointId.Find(Line))
							{
								HitBreakpointId = *FoundId;
							}
							GetEngine().UpdateLineCallbackState();
						}
					}
				}
			}
		}
	}

	if (!bWasIgnored && !bIsPaused)
	{
		IgnoreBreakLine = -1;
		IgnoreBreakSection = nullptr;
	}

	if (bIsPaused)
	{
		FAngelscriptStoppedInfo StopInfo;
		StopInfo.Reason = bWasPause ? TEXT("pause") : (bWasStep ? TEXT("step") : TEXT("breakpoint"));
		if (HitBreakpointId != -1)
		{
			StopInfo.HitBreakpointIds.Add(HitBreakpointId);
		}
		PauseExecution(&StopInfo);
	}
}

void FAngelscriptDebugSession::ProcessScriptStackPop(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd)
{
	for (FAngelscriptDataBreakpoint& Breakpoint : DataBreakpoints)
	{
		void* BreakpointAddress = reinterpret_cast<void*>(Breakpoint.Address);
		if (BreakpointAddress <= OldStackFrameStart && BreakpointAddress >= OldStackFrameEnd)
		{
			Breakpoint.Status = EAngelscriptDataBreakpointStatus::Remove_OutOfScope;
			Breakpoint.bTriggered = true;
			Breakpoint.Context = Context;

			RebuildActiveDataBreakpoints();
			bBreakNextScriptLine.Store(true);
			if (OwnerEngine != nullptr)
			{
				OwnerEngine->UpdateLineCallbackState();
			}
		}
	}
}

bool FAngelscriptDebugSession::ShouldBreakOnActiveSide()
{
	UObject* WorldContext = OwnerEngine != nullptr ? OwnerEngine->GetCurrentWorldContextObject() : nullptr;
	if (WorldContext == nullptr)
	{
		return true;
	}

	auto& Delegate = GetEngine().GetDebugCheckBreakOptions();
	if (Delegate.IsBound())
	{
		return Delegate.Execute(BreakOptions, WorldContext);
	}

	return true;
}

void FAngelscriptDebugSession::PauseExecution(const FAngelscriptStoppedInfo* StopInfo)
{
	bIsPaused = true;

	if (OnStopped)
	{
		if (StopInfo != nullptr)
		{
			OnStopped(*StopInfo);
		}
		else
		{
			FAngelscriptStoppedInfo DefaultInfo;
			DefaultInfo.Reason = TEXT("pause");
			OnStopped(DefaultInfo);
		}
	}

	auto* Context = static_cast<asCContext*>(asGetActiveContext());
	if (Context != nullptr)
	{
		Context->m_loopDetectionTimer = -1.0;
	}

	const double PauseDeadline = MaxPauseTimeoutSeconds > 0.0f
		? FPlatformTime::Seconds() + MaxPauseTimeoutSeconds
		: 0.0;

	while (bIsPaused)
	{
		if (PauseDeadline > 0.0 && FPlatformTime::Seconds() >= PauseDeadline)
		{
			UE_LOG(Angelscript, Warning,
				TEXT("PauseExecution auto-resuming after %.1f second safety timeout (no Continue received from debugger client)."),
				MaxPauseTimeoutSeconds);
			bIsPaused = false;
			break;
		}

		if (OnPollTransport)
		{
			OnPollTransport();
		}
		FPlatformProcess::Sleep(0);
	}

	if (OnContinued)
	{
		OnContinued();
	}
}

void FAngelscriptDebugSession::BuildCallStack(TArray<FAngelscriptCallFrame>& OutFrames)
{
	OutFrames.Reset();

	auto* Context = static_cast<asCContext*>(asGetActiveContext());
	if (Context != nullptr)
	{
		const int32 StackSize = Context->GetCallstackSize();

#if DO_BLUEPRINT_GUARD
		auto* BPStack = FBlueprintContextTracker::TryGet();
		int32 BPStackIndex = 0;
#endif

		for (int32 i = StackSize - 1; i >= 0; --i)
		{
			auto* ScriptFunction = static_cast<asCScriptFunction*>(Context->GetFunction(i));
			FAngelscriptCallFrame Frame;

#if DO_BLUEPRINT_GUARD
			const int32 BPFrame = Context->GetBlueprintCallstackFrame(i);
			for (; BPStackIndex < BPFrame; ++BPStackIndex)
			{
				if (BPStack == nullptr)
					continue;

				auto StackView = BPStack->GetCurrentScriptStack();
				if (!StackView.IsValidIndex(BPStackIndex))
					continue;

				UFunction* Function = StackView[BPStackIndex]->Node;
				if (Function == nullptr || IsAngelscriptGenerated(Function))
					continue;

				if (Function->HasAnyFunctionFlags(FUNC_UbergraphFunction))
				{
					if (BPStackIndex > 0)
						continue;

					Frame.Name = FString::Printf(TEXT("(BP) %s Graph"), *Function->GetOuter()->GetName());
				}
				else
				{
#if WITH_EDITOR
					Frame.Name = FString::Printf(TEXT("(BP) %s"), *Function->GetDisplayNameText().ToString());
#else
					Frame.Name = FString::Printf(TEXT("(BP) %s"), *Function->GetName());
#endif
				}

				Frame.Source = FString::Printf(TEXT("::%s"), *Function->GetOuter()->GetName());
				Frame.LineNumber = 0;
				Frame.Column = 1;
				Frame.ModuleName.Reset();
				OutFrames.Insert(Frame, 0);
			}
#endif

			if (ScriptFunction != nullptr)
			{
				if (ScriptFunction->traits.GetTrait(asTRAIT_GENERATED_FUNCTION))
				{
					continue;
				}

				if (ScriptFunction->GetFuncType() == asEFuncType::asFUNC_SYSTEM)
				{
					const FString FunctionName = ANSI_TO_TCHAR(ScriptFunction->GetName());
					if (!FunctionName.StartsWith(TEXT("__")))
					{
						Frame.Name = FString::Printf(TEXT("(C++) %s"), *FunctionName);
						if (ScriptFunction->GetObjectType() != nullptr)
							Frame.Source = FString::Printf(TEXT("::%s"), ANSI_TO_TCHAR(ScriptFunction->GetObjectType()->GetName()));
						else
							Frame.Source = FString::Printf(TEXT("::%s"), ANSI_TO_TCHAR(ScriptFunction->GetNamespace()));
						Frame.LineNumber = 0;
						Frame.Column = 1;
						Frame.ModuleName.Reset();

						OutFrames.Insert(Frame, 0);
					}
				}
				else
				{
					Frame.Name = ANSI_TO_TCHAR(ScriptFunction->GetName());

					const char* SectionName = nullptr;
					int32 Column = 1;
					Frame.LineNumber = Context->GetLineNumber(i, &Column, &SectionName);
					Frame.Column = Column > 0 ? Column : 1;
					Frame.Source = SectionName ? ANSI_TO_TCHAR(SectionName) : TEXT("");
					Frame.ModuleName = ScriptFunction->GetStableKey().ToHexString();

					OutFrames.Insert(Frame, 0);
				}
			}
		}
	}

	for (int32 Idx = 0; Idx < OutFrames.Num(); ++Idx)
	{
		OutFrames[Idx].FrameId = Idx;
	}
}

int32 FAngelscriptDebugSession::ResolveDebuggerFrame(int32 DebuggerFrame)
{
	TArray<int32, TInlineAllocator<32>> ResolvedFrames;

	auto* Context = static_cast<asCContext*>(asGetActiveContext());
	if (Context != nullptr)
	{
		const int32 StackSize = Context->GetCallstackSize();

#if DO_BLUEPRINT_GUARD
		auto* BPStack = FBlueprintContextTracker::TryGet();
		int32 BPStackIndex = 0;
#endif

		for (int32 i = StackSize - 1; i >= 0; --i)
		{
			auto* ScriptFunction = static_cast<asCScriptFunction*>(Context->GetFunction(i));

#if DO_BLUEPRINT_GUARD
			const int32 BPFrame = Context->GetBlueprintCallstackFrame(i);
			for (; BPStackIndex < BPFrame; ++BPStackIndex)
			{
				if (BPStack == nullptr)
					continue;

				auto StackView = BPStack->GetCurrentScriptStack();
				if (!StackView.IsValidIndex(BPStackIndex))
					continue;

				UFunction* Function = StackView[BPStackIndex]->Node;
				if (Function == nullptr || IsAngelscriptGenerated(Function))
					continue;
				if (Function->HasAnyFunctionFlags(FUNC_UbergraphFunction) && BPStackIndex > 0)
					continue;

				ResolvedFrames.Insert(FLAG_BlueprintFrame | BPStackIndex, 0);
			}
#endif

			if (ScriptFunction != nullptr)
			{
				if (ScriptFunction->GetFuncType() == asEFuncType::asFUNC_SYSTEM)
				{
					const FString FunctionName = ANSI_TO_TCHAR(ScriptFunction->GetName());
					if (FunctionName.StartsWith(TEXT("__")))
						continue;
				}
				if (ScriptFunction->traits.GetTrait(asTRAIT_GENERATED_FUNCTION))
				{
					continue;
				}
				ResolvedFrames.Insert(i, 0);
			}
		}
	}

	return ResolvedFrames.IsValidIndex(DebuggerFrame) ? ResolvedFrames[DebuggerFrame] : 0;
}

bool FAngelscriptDebugSession::GetDebuggerValue(const FString& Path, FDebuggerValue& CurrentValue, int32* InOutFrame, TArray<FDebuggerValue>* OutInnerValues)
{
	TGuardValue<bool> ScopeEvaluateWatch(bIsEvaluatingDebuggerWatch, true);
	StackFrameThis.Reset();

	int32 Frame = 0;
	if (InOutFrame != nullptr)
	{
		Frame = *InOutFrame;
	}

	FString NamePath = Path;

	int32 ColonIndex;
	if (Path.FindChar(':', ColonIndex))
	{
		if (!Path.IsValidIndex(ColonIndex + 1) || Path[ColonIndex + 1] != ':')
		{
			LexFromString(Frame, *Path.Left(ColonIndex));
			NamePath = Path.RightChop(ColonIndex + 1);
		}
	}

	Frame = ResolveDebuggerFrame(Frame);

	TArray<FExprElem> Expr;
	ParseExpression(Expr, NamePath);

	if (InOutFrame != nullptr)
	{
		*InOutFrame = Frame;
	}

	if (Expr.Num() == 0)
	{
		return false;
	}

	bool bHasPrefix = false;
	bool bPrefixLocal = false;
	bool bPrefixThis = false;
	bool bPrefixModule = false;

	if (Expr[0].Name == TEXT("%local%"))
	{
		bHasPrefix = true;
		bPrefixLocal = true;
	}
	else if (Expr[0].Name == TEXT("%this%"))
	{
		bHasPrefix = true;
		bPrefixThis = true;
	}
	else if (Expr[0].Name == TEXT("%module%"))
	{
		bHasPrefix = true;
		bPrefixModule = true;
	}

	if (bHasPrefix)
	{
		if (Expr.Num() == 1)
		{
			CurrentValue.Name = Expr[0].Name;
			CurrentValue.bHasMembers = true;
			return true;
		}
		Expr.RemoveAt(0);
	}

	auto* Context = static_cast<asCContext*>(asGetActiveContext());
	bool bValidValue = false;

	if ((Frame & FLAG_BlueprintFrame) != 0)
	{
#if DO_BLUEPRINT_GUARD
		const int32 BPFrame = Frame & ~FLAG_BlueprintFrame;
		auto* BPStack = FBlueprintContextTracker::TryGet();

		if ((!bHasPrefix || bPrefixThis) && BPStack != nullptr && BPStack->GetCurrentScriptStack().IsValidIndex(BPFrame))
		{
			UObject* StackFrameObject = BPStack->GetCurrentScriptStack()[BPFrame]->Object;
			if (StackFrameObject != nullptr)
			{
				StackFrameThis.Add(StackFrameObject);
				void* Address = &StackFrameThis.Last();

				auto Usage = FAngelscriptTypeUsage::FromClass(UASClass::GetFirstASOrNativeClass(StackFrameObject->GetClass()));
				if (Expr[0].Name == TEXT("this"))
				{
					if (Usage.GetDebuggerValue(Address, CurrentValue))
						bValidValue = true;
				}
				else
				{
					if (Usage.GetDebuggerMember(Address, Expr[0].Name, CurrentValue))
						bValidValue = true;
				}
			}
		}
#endif
	}
	else
	{
		auto AnsiStartVar = StringCast<ANSICHAR>(*Expr[0].Name);

		if (Context != nullptr && Frame < static_cast<int32>(Context->GetCallstackSize()) && (!bHasPrefix || bPrefixLocal))
		{
			const int32 VarCount = Context->GetVarCount(Frame);
			for (int32 i = 0; i < VarCount; ++i)
			{
				if (!Context->IsVarInScope(i, Frame))
					continue;

				const char* VarName = Context->GetVarName(i, Frame);
				if (FCStringAnsi::Strcmp(VarName, AnsiStartVar.Get()) == 0)
				{
					auto Usage = FAngelscriptTypeUsage::FromTypeId(Context->GetVarTypeId(i, Frame));
					if (void* VarAddress = Context->GetAddressOfVar(i, Frame))
					{
						if (Usage.GetDebuggerValue(VarAddress, CurrentValue))
						{
							bValidValue = true;
							break;
						}
					}
				}
			}
		}

		if (!bValidValue && Context != nullptr && Frame < static_cast<int32>(Context->GetCallstackSize()) && (!bHasPrefix || bPrefixThis))
		{
			const int32 ThisTypeId = Context->GetThisTypeId(Frame);
			StackFrameThis.Add(ThisTypeId != 0 ? Context->GetThisPointer(Frame) : nullptr);
			if (StackFrameThis.Last() != nullptr)
			{
				auto Usage = FAngelscriptTypeUsage::FromTypeId(ThisTypeId);

				bool bIsHandle = true;
				if (Usage.ScriptClass != nullptr && (Usage.ScriptClass->GetFlags() & asOBJ_VALUE) != 0)
					bIsHandle = false;

				void* Address = bIsHandle ? &StackFrameThis.Last() : StackFrameThis.Last();

				if (Expr[0].Name == TEXT("this"))
				{
					if (Usage.GetDebuggerValue(Address, CurrentValue))
						bValidValue = true;
				}
				else
				{
					if (Usage.GetDebuggerMember(Address, Expr[0].Name, CurrentValue))
						bValidValue = true;
				}
			}
		}

		if (!bValidValue && Context != nullptr && Frame < static_cast<int32>(Context->GetCallstackSize()) && (!bHasPrefix || bPrefixModule))
		{
			const auto* Function = static_cast<const asCScriptFunction*>(Context->GetFunction(Frame));
			asCModule* Module = Function != nullptr ? Function->module : nullptr;
			if (Module == nullptr && Function != nullptr && Function->objectType != nullptr)
			{
				Module = Function->objectType->module;
			}
			if (Module != nullptr)
			{
				const int32 VarCount = Module->GetGlobalVarCount();
				for (int32 i = 0; i < VarCount; ++i)
				{
					const char* VarName = nullptr;
					int32 TypeId = 0;
					Module->GetGlobalVar(i, &VarName, nullptr, &TypeId, nullptr);

					if (FCStringAnsi::Strcmp(VarName, AnsiStartVar.Get()) == 0)
					{
						auto Usage = FAngelscriptTypeUsage::FromTypeId(TypeId);
						if (Usage.GetDebuggerValue(Module->GetAddressOfGlobalVar(i), CurrentValue))
						{
							bValidValue = true;
							break;
						}
					}
				}
			}
		}
	}

	if (!bValidValue && Context != nullptr)
	{
		asCScriptEngine* Engine = Context->m_engine;
		asSNameSpace* ns = Engine->defaultNamespace;

		FString VariableName = Expr[0].Name;
		FString NamespaceName;

		int32 SepIndex = -1;
		if (Expr[0].Name.FindLastChar(':', SepIndex))
		{
			if (SepIndex > 0 && Expr[0].Name[SepIndex - 1] == ':')
			{
				VariableName = Expr[0].Name.Mid(SepIndex + 1);
				NamespaceName = Expr[0].Name.Mid(0, SepIndex - 1);
				ns = Engine->FindNameSpace(TCHAR_TO_ANSI(*NamespaceName));
			}
		}

		if (ns != nullptr)
		{
			auto AnsiVariableName = StringCast<ANSICHAR>(*VariableName);

			asCGlobalProperty* GlobalProperty = Engine->registeredGlobalPropTable.FindFirst(AnsiVariableName.Get(), ns);
			if (GlobalProperty == nullptr)
			{
				GlobalProperty = Engine->allScriptGlobalVariables.FindFirst(AnsiVariableName.Get(), ns);
			}
			if (GlobalProperty == nullptr)
			{
				GlobalProperty = Engine->FindGlobalProperty(ns ? ns->name.AddressOf() : "", AnsiVariableName.Get());
			}

			if (GlobalProperty != nullptr)
			{
				auto Usage = FAngelscriptTypeUsage::FromDataType(GlobalProperty->type);
				void* GlobalAddress = GlobalProperty->GetAddressOfValue();
				if (GlobalAddress == nullptr)
				{
					GlobalAddress = Engine->FindGlobalBindingAddress(GlobalProperty->GetStableKey());
				}
				if (GlobalAddress != nullptr)
				{
					if (GlobalProperty->type.IsObject() && !GlobalProperty->type.IsObjectHandle())
					{
						GlobalAddress = *reinterpret_cast<void**>(GlobalAddress);
					}

					if (GlobalAddress != nullptr && Usage.GetDebuggerValue(GlobalAddress, CurrentValue))
					{
						bValidValue = true;
					}
				}
			}

			if (!bValidValue)
			{
				auto AnsiGetterName = StringCast<ANSICHAR>(*(TEXT("Get") + VariableName));
				asCScriptFunction* GlobalFunction = Engine->registeredGlobalFuncTable.FindFirst(AnsiGetterName.Get(), ns);
				if (GlobalFunction == nullptr)
				{
					GlobalFunction = Engine->allScriptGlobalFunctions.FindFirst(AnsiGetterName.Get(), ns);
				}

				if (GlobalFunction != nullptr)
				{
					if (FAngelscriptType::GetDebuggerValueFromFunction(GlobalFunction, nullptr, CurrentValue))
					{
						bValidValue = true;
					}
				}
			}
		}

		if (!bValidValue && !NamespaceName.IsEmpty() && !VariableName.IsEmpty())
		{
			auto* EnumType = CastToEnumType(static_cast<asCTypeInfo*>(Engine->GetTypeInfoByName(TCHAR_TO_ANSI(*NamespaceName))));
			if (EnumType != nullptr)
			{
				for (int32 i = 0, Count = EnumType->enumValues.GetLength(); i < Count; ++i)
				{
					if (EnumType->enumValues[i]->name == TCHAR_TO_ANSI(*VariableName))
					{
						CurrentValue.Name = Expr[0].Name;
						CurrentValue.Type = NamespaceName;
						CurrentValue.Value = FString::Printf(TEXT("%d"), EnumType->enumValues[i]->value);
						bValidValue = true;
						break;
					}
				}
			}
		}
	}

	if (bValidValue && CurrentValue.Name.IsEmpty())
	{
		CurrentValue.Name = Expr[0].Name;
	}

	if (!bValidValue)
	{
		return false;
	}

	TArray<FDebuggerValue> ValueStack;
	ValueStack.Add(MoveTemp(CurrentValue));

	for (int32 i = 1, Count = Expr.Num(); i < Count; ++i)
	{
		const FDebuggerValue& TopValue = ValueStack.Last();
		if (!TopValue.bHasMembers)
		{
			bValidValue = false;
			break;
		}

		FString MemberName = Expr[i].Name;
		if (Expr[i].bIsSubscript)
		{
			FDebuggerValue InnerValue;
			int32 InnerFrame = Frame;
			if (GetDebuggerValue(MemberName, InnerValue, &InnerFrame))
			{
				MemberName = InnerValue.Value;
			}
			MemberName = TEXT("[") + MemberName + TEXT("]");
		}

		FDebuggerValue NewValue;
		if (TopValue.Usage.GetDebuggerMember(TopValue.Address, MemberName, NewValue))
		{
			ValueStack.Add(MoveTemp(NewValue));
		}
		else
		{
			bValidValue = false;
			break;
		}
	}

	CurrentValue = MoveTemp(ValueStack.Last());
	ValueStack.Pop();

	if (OutInnerValues != nullptr)
	{
		*OutInnerValues = MoveTemp(ValueStack);
		return bValidValue;
	}

	if (!CurrentValue.bTemporaryValue
		&& CurrentValue.Address != nullptr
		&& CurrentValue.AddressToMonitor == nullptr)
	{
		CurrentValue.SetAddressToMonitor(CurrentValue.Address, CurrentValue.GetAddressToMonitorValueSize());
	}

	CurrentValue.Address = nullptr;
	CurrentValue.ClearLiteral();
	return bValidValue;
}

bool FAngelscriptDebugSession::GetDebuggerScope(const FString& Path, FDebuggerScope& Scope)
{
	TGuardValue<bool> ScopeEvaluateWatch(bIsEvaluatingDebuggerWatch, true);
	StackFrameThis.Reset();

	int32 Frame = 0;
	FDebuggerValue CurrentValue;
	TArray<FDebuggerValue> InnerValues;
	if (!GetDebuggerValue(Path, CurrentValue, &Frame, &InnerValues))
	{
		return false;
	}

	if (!CurrentValue.bHasMembers)
	{
		return false;
	}

	auto* Context = asGetActiveContext();

	if ((Frame & FLAG_BlueprintFrame) != 0)
	{
#if DO_BLUEPRINT_GUARD
		if (CurrentValue.Name == TEXT("%this%"))
		{
			const int32 BPFrame = Frame & ~FLAG_BlueprintFrame;
			auto* BPStack = FBlueprintContextTracker::TryGet();

			if (BPStack != nullptr && BPStack->GetCurrentScriptStack().IsValidIndex(BPFrame))
			{
				UObject* StackFrameObject = BPStack->GetCurrentScriptStack()[BPFrame]->Object;
				if (StackFrameObject != nullptr)
				{
					StackFrameThis.Add(StackFrameObject);
					auto Usage = FAngelscriptTypeUsage::FromClass(UASClass::GetFirstASOrNativeClass(StackFrameObject->GetClass()));
					return Usage.GetDebuggerScope(&StackFrameThis.Last(), Scope);
				}
			}
		}
#endif
	}
	else
	{
		if (CurrentValue.Name == TEXT("%local%"))
		{
			if (Context != nullptr && Frame < static_cast<int32>(Context->GetCallstackSize()))
			{
				const int32 VarCount = Context->GetVarCount(Frame);
				for (int32 i = 0; i < VarCount; ++i)
				{
					if (!Context->IsVarInScope(i, Frame))
						continue;

					const char* VarName = Context->GetVarName(i, Frame);
					auto Usage = FAngelscriptTypeUsage::FromTypeId(Context->GetVarTypeId(i, Frame));

					FDebuggerValue VarValue;
					if (void* VarAddress = Context->GetAddressOfVar(i, Frame))
					{
						if (Usage.GetDebuggerValue(VarAddress, VarValue))
						{
							VarValue.Name = ANSI_TO_TCHAR(VarName);
							Scope.Values.Add(MoveTemp(VarValue));
						}
					}
				}
			}
			return true;
		}

		if (CurrentValue.Name == TEXT("%this%"))
		{
			if (Context != nullptr && Frame < static_cast<int32>(Context->GetCallstackSize()))
			{
				const int32 ThisTypeId = Context->GetThisTypeId(Frame);
				void* ThisPtr = ThisTypeId != 0 ? Context->GetThisPointer(Frame) : nullptr;
				if (ThisPtr != nullptr)
				{
					auto Usage = FAngelscriptTypeUsage::FromTypeId(ThisTypeId);

					bool bIsHandle = true;
					if (Usage.ScriptClass != nullptr && (Usage.ScriptClass->GetFlags() & asOBJ_VALUE) != 0)
						bIsHandle = false;

					void* Address = bIsHandle ? &ThisPtr : ThisPtr;
					return Usage.GetDebuggerScope(Address, Scope);
				}
			}
			return false;
		}

		if (CurrentValue.Name == TEXT("%module%"))
		{
			if (Context != nullptr && Frame < static_cast<int32>(Context->GetCallstackSize()))
			{
				const auto* Function = static_cast<const asCScriptFunction*>(Context->GetFunction(Frame));
				asCModule* Module = Function != nullptr ? Function->module : nullptr;
				if (Module == nullptr && Function != nullptr && Function->objectType != nullptr)
				{
					Module = Function->objectType->module;
				}
				if (Module != nullptr)
				{
					TSet<FString> SeenNames;
					const int32 VarCount = Module->GetGlobalVarCount();
					for (int32 i = 0; i < VarCount; ++i)
					{
						const char* VarName = nullptr;
						int32 TypeId = 0;
						Module->GetGlobalVar(i, &VarName, nullptr, &TypeId, nullptr);
						auto Usage = FAngelscriptTypeUsage::FromTypeId(TypeId);

						FDebuggerValue VarValue;
						if (Usage.GetDebuggerValue(Module->GetAddressOfGlobalVar(i), VarValue))
						{
							VarValue.Name = ANSI_TO_TCHAR(VarName);
							if (!VarValue.Name.StartsWith(TEXT("__")))
							{
								SeenNames.Add(VarValue.Name);
								Scope.Values.Add(MoveTemp(VarValue));
							}
						}
					}

					if (asCScriptEngine* ScriptEngine = static_cast<asCContext*>(Context)->m_engine)
					{
						for (const TPair<asCGlobalProperty*, void*>& Pair : ScriptEngine->GetScriptGlobalProperties())
						{
							asCGlobalProperty* Prop = Pair.Key;
							void* GlobalAddr = Pair.Value;
							if (Prop == nullptr || GlobalAddr == nullptr)
							{
								continue;
							}
							const FString PropName = ANSI_TO_TCHAR(Prop->name.AddressOf());
							if (PropName.StartsWith(TEXT("__")) || SeenNames.Contains(PropName))
							{
								continue;
							}
							if (Prop->type.IsObject() && !Prop->type.IsObjectHandle())
							{
								GlobalAddr = *reinterpret_cast<void**>(GlobalAddr);
							}
							if (GlobalAddr != nullptr)
							{
								auto Usage = FAngelscriptTypeUsage::FromDataType(Prop->type);
								FDebuggerValue VarValue;
								if (Usage.GetDebuggerValue(GlobalAddr, VarValue))
								{
									VarValue.Name = PropName;
									SeenNames.Add(PropName);
									Scope.Values.Add(MoveTemp(VarValue));
								}
							}
						}
					}
				}
			}
			return true;
		}
	}

	const int32 CurrentScopeCount = Scope.Values.Num();
	const bool bSuccess = CurrentValue.Usage.GetDebuggerScope(CurrentValue.Address, Scope);
	const int32 AddedScopeValues = Scope.Values.Num() - CurrentScopeCount;

	if (CurrentValue.bTemporaryValue)
	{
		FDebuggerScope MonitorableScope;
		if (CurrentValue.NonTemporaryAddress != nullptr)
		{
			CurrentValue.Usage.GetDebuggerScope(CurrentValue.NonTemporaryAddress, MonitorableScope);
		}

		for (int32 i = 0; i < AddedScopeValues; ++i)
		{
			auto& Value = Scope.Values[Scope.Values.Num() - AddedScopeValues + i];
			if (i < MonitorableScope.Values.Num())
			{
				Value.NonTemporaryAddress = MonitorableScope.Values[i].GetNonTemporaryAddress();
			}
			Value.bTemporaryValue = CurrentValue.bTemporaryValue;
		}
	}

	return bSuccess;
}

bool FAngelscriptDebugSession::EvaluateExpression(const FString& Expression, int32 FrameId, FAngelscriptEvaluatedValue& OutValue)
{
	OutValue = FAngelscriptEvaluatedValue();

	int32 Frame = FrameId;
	FDebuggerValue Value;
	if (!GetDebuggerValue(Expression, Value, &Frame))
	{
		return false;
	}

	OutValue.Name = Value.Name;
	OutValue.Value = Value.Value;
	OutValue.Type = Value.Type;
	OutValue.ValueAddress = reinterpret_cast<uint64>(Value.GetAddressToMonitor());
	OutValue.ValueSize = Value.GetAddressToMonitorValueSize();
	OutValue.bHasMembers = Value.bHasMembers;
	return true;
}
