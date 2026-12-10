#include "Testing/AngelscriptTestSuite_Functions.h"

#include "AngelscriptInclude.h"
#include "as_context.h"
#include "ClassGenerator/ASClass.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "Testing/AngelscriptScriptTestRunner.h"
#include "Testing/AngelscriptTestSuite.h"

#include "Math/Quat.h"
#include "Math/Transform.h"

namespace
{
	TSharedPtr<FAngelscriptScriptTestExecutionContext> RequireContext(
		UAngelscriptTestSuite* Suite)
	{
		TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
			FAngelscriptScriptTestRunner::FindContext(Suite);
		if (!Context.IsValid())
		{
			const FString MisuseMessage =
				TEXT("UAngelscriptTestSuite helper called outside an active method leaf.");
			if (FAngelscriptScriptTestRunner::ReportSuiteLifecycleMisuse(
				Suite,
				MisuseMessage))
			{
				return nullptr;
			}
			if (FAutomationTestBase* Current =
				FAutomationTestFramework::Get().GetCurrentTest())
			{
				Current->AddError(MisuseMessage);
			}
			FAngelscriptEngine::Throw(
				"UAngelscriptTestSuite helper called outside an active method leaf.");
		}
		return Context;
	}
}

FString FAngelscriptScriptTestSuiteBinds::ValueToString(
	const FString& Value)
{
	return Value;
}

FString FAngelscriptScriptTestSuiteBinds::ValueToString(
	const FVector& Value)
{
	return Value.ToString();
}

FString FAngelscriptScriptTestSuiteBinds::ValueToString(
	const FRotator& Value)
{
	return Value.ToString();
}

FString FAngelscriptScriptTestSuiteBinds::ValueToString(
	const FQuat& Value)
{
	return Value.ToString();
}

FString FAngelscriptScriptTestSuiteBinds::ValueToString(
	const FTransform& Value)
{
	return Value.ToString();
}

void FAngelscriptScriptTestSuiteBinds::ReportComparison(
	UAngelscriptTestSuite* Suite,
	bool bPassed,
	const TCHAR* Expression,
	const FString& Expected,
	const FString& Actual,
	const FString& Message)
{
	TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite);
	if (!Context.IsValid() || bPassed)
	{
		return;
	}
	Context->Fail(FString::Printf(
		TEXT("Assertion failed (%s). Expected `%s`, actual `%s`.%s%s"),
		Expression,
		*Expected,
		*Actual,
		Message.IsEmpty() ? TEXT("") : TEXT(" "),
		*Message));
}

void FAngelscriptScriptTestSuiteBinds::AssertPredicate(
	UAngelscriptTestSuite* Suite,
	bool bPassed,
	const TCHAR* Expression,
	const FString& Message)
{
	TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite);
	if (!Context.IsValid() || bPassed)
	{
		return;
	}
	Context->Fail(FString::Printf(
		TEXT("Assertion failed (%s).%s%s"),
		Expression,
		Message.IsEmpty() ? TEXT("") : TEXT(" "),
		*Message));
}

void FAngelscriptScriptTestSuiteBinds::Fail(
	UAngelscriptTestSuite* Suite,
	const FString& Message)
{
	if (TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite))
	{
		Context->Fail(
			Message.IsEmpty()
				? TEXT("Explicit test failure.")
				: Message);
	}
}

void FAngelscriptScriptTestSuiteBinds::AssertTrue(
	UAngelscriptTestSuite* Suite,
	bool Expression,
	const FString& Message)
{
	AssertPredicate(
		Suite,
		Expression,
		TEXT("Expected true"),
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertFalse(
	UAngelscriptTestSuite* Suite,
	bool Expression,
	const FString& Message)
{
	AssertPredicate(
		Suite,
		!Expression,
		TEXT("Expected false"),
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertNull(
	UAngelscriptTestSuite* Suite,
	const UObject* Object,
	const FString& Message)
{
	AssertPredicate(
		Suite,
		Object == nullptr,
		TEXT("Expected null"),
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertNotNull(
	UAngelscriptTestSuite* Suite,
	const UObject* Object,
	const FString& Message)
{
	AssertPredicate(
		Suite,
		Object != nullptr,
		TEXT("Expected non-null"),
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertSame(
	UAngelscriptTestSuite* Suite,
	const UObject* Expected,
	const UObject* Actual,
	const FString& Message)
{
	AssertPredicate(
		Suite,
		Expected == Actual,
		TEXT("Expected same object"),
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertNotSame(
	UAngelscriptTestSuite* Suite,
	const UObject* Expected,
	const UObject* Actual,
	const FString& Message)
{
	AssertPredicate(
		Suite,
		Expected != Actual,
		TEXT("Expected different objects"),
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertTransformEquals(
	UAngelscriptTestSuite* Suite,
	const FTransform& Expected,
	const FTransform& Actual,
	const FString& Message)
{
	AssertComparison(
		Suite,
		Expected.Equals(Actual, 0.0),
		TEXT("Expected == Actual"),
		Expected,
		Actual,
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertTransformNotEquals(
	UAngelscriptTestSuite* Suite,
	const FTransform& Expected,
	const FTransform& Actual,
	const FString& Message)
{
	AssertComparison(
		Suite,
		!Expected.Equals(Actual, 0.0),
		TEXT("Expected != Actual"),
		Expected,
		Actual,
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertVectorNear(
	UAngelscriptTestSuite* Suite,
	const FVector& Expected,
	const FVector& Actual,
	double Tolerance,
	const FString& Message)
{
	AssertComparison(
		Suite,
		Tolerance >= 0.0 && Expected.Equals(Actual, Tolerance),
		TEXT("FVector::Equals"),
		Expected,
		Actual,
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertRotatorNear(
	UAngelscriptTestSuite* Suite,
	const FRotator& Expected,
	const FRotator& Actual,
	double Tolerance,
	const FString& Message)
{
	AssertComparison(
		Suite,
		Tolerance >= 0.0 && Expected.Equals(Actual, Tolerance),
		TEXT("FRotator::Equals"),
		Expected,
		Actual,
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertQuatNear(
	UAngelscriptTestSuite* Suite,
	const FQuat& Expected,
	const FQuat& Actual,
	double Tolerance,
	const FString& Message)
{
	AssertComparison(
		Suite,
		Tolerance >= 0.0 && Expected.Equals(Actual, Tolerance),
		TEXT("FQuat::Equals"),
		Expected,
		Actual,
		Message);
}

void FAngelscriptScriptTestSuiteBinds::AssertTransformNear(
	UAngelscriptTestSuite* Suite,
	const FTransform& Expected,
	const FTransform& Actual,
	double Tolerance,
	const FString& Message)
{
	AssertComparison(
		Suite,
		Tolerance >= 0.0 && Expected.Equals(Actual, Tolerance),
		TEXT("FTransform::Equals"),
		Expected,
		Actual,
		Message);
}

void FAngelscriptScriptTestSuiteBinds::ExpectError(
	UAngelscriptTestSuite* Suite,
	const FString& Pattern,
	int32 Occurrences)
{
	if (TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite))
	{
		Context->ExpectError(
			Pattern,
			EAutomationExpectedErrorFlags::MatchType::Contains,
			Occurrences,
			false);
	}
}

void FAngelscriptScriptTestSuiteBinds::ExpectErrorRegex(
	UAngelscriptTestSuite* Suite,
	const FString& Pattern,
	int32 Occurrences)
{
	if (TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite))
	{
		Context->ExpectError(
			Pattern,
			EAutomationExpectedErrorFlags::MatchType::Contains,
			Occurrences,
			true);
	}
}

void FAngelscriptScriptTestSuiteBinds::AssertThrows(
	UAngelscriptTestSuite* Suite,
	const FName& MethodName,
	const FString& ExpectedSubstring,
	const FString& Message)
{
	TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite);
	if (!Context.IsValid())
	{
		return;
	}

	const UASClass* ScriptClass = Suite != nullptr ? Cast<UASClass>(Suite->GetClass()) : nullptr;
	asITypeInfo* TypeInfo = ScriptClass != nullptr
		? static_cast<asITypeInfo*>(ScriptClass->ScriptTypePtr)
		: nullptr;
	if (TypeInfo == nullptr || MethodName.IsNone())
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (AssertThrows). Cannot resolve method '%s'.%s%s"),
			*MethodName.ToString(),
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}

	asIScriptFunction* Match = nullptr;
	const FString MethodStr = MethodName.ToString();
	const asUINT MethodCount = TypeInfo->GetMethodCount();
	for (asUINT Index = 0; Index < MethodCount; ++Index)
	{
		asIScriptFunction* Candidate = TypeInfo->GetMethodByIndex(Index);
		if (Candidate != nullptr
			&& Candidate->GetParamCount() == 0
			&& MethodStr.Equals(ANSI_TO_TCHAR(Candidate->GetName()), ESearchCase::CaseSensitive))
		{
			Match = Candidate;
			break;
		}
	}

	if (Match == nullptr)
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (AssertThrows). Parameterless method '%s' was not found on '%s'.%s%s"),
			*MethodStr,
			*Suite->GetClass()->GetName(),
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}

	FAngelscriptContext ChildContext(Suite, Match->GetEngine());
	if (ChildContext->Prepare(Match) < 0)
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (AssertThrows). Failed to prepare method '%s'.%s%s"),
			*MethodStr,
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}
	ChildContext->SetObject(Suite);
	const int32 SavedContextDepth = Context->GetContextDepth();
	const int ExecResult = ChildContext->Execute();
	Context->TrimContextToDepth(SavedContextDepth);
	if (ExecResult != asEXECUTION_EXCEPTION)
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (AssertThrows). Expected '%s' to throw an exception, but it completed without throwing.%s%s"),
			*MethodStr,
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}

	if (!ExpectedSubstring.IsEmpty())
	{
		const char* RawException = ChildContext->GetExceptionString();
		const FString ExceptionStr = RawException != nullptr ? ANSI_TO_TCHAR(RawException) : FString();
		if (!ExceptionStr.Contains(ExpectedSubstring, ESearchCase::IgnoreCase))
		{
			Context->Fail(FString::Printf(
				TEXT("Assertion failed (AssertThrows). Expected exception containing `%s`, actual `%s`.%s%s"),
				*ExpectedSubstring,
				*ExceptionStr,
				Message.IsEmpty() ? TEXT("") : TEXT(" "),
				*Message));
		}
	}
}

void FAngelscriptScriptTestSuiteBinds::PushContext(
	UAngelscriptTestSuite* Suite,
	const FString& Label)
{
	if (TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite))
	{
		Context->PushContext(Label);
	}
}

void FAngelscriptScriptTestSuiteBinds::PopContext(
	UAngelscriptTestSuite* Suite)
{
	if (TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite))
	{
		Context->PopContext();
	}
}

void FAngelscriptScriptTestSuiteBinds::BeginLogCapture(
	UAngelscriptTestSuite* Suite)
{
	if (TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite))
	{
		Context->BeginLogCapture();
	}
}

void FAngelscriptScriptTestSuiteBinds::AssertLogContains(
	UAngelscriptTestSuite* Suite,
	const FString& Substring,
	const FString& Message)
{
	TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite);
	if (!Context.IsValid())
	{
		return;
	}

	if (Substring.IsEmpty())
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (AssertLogContains). Expected substring must be non-empty.%s%s"),
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}

	if (!Context->IsLogCaptureInitialized())
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (AssertLogContains). Log capture is not active; call BeginLogCapture() first.%s%s"),
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}

	int32 CapturedCount = 0;
	if (!Context->HasCapturedLogContaining(Substring, &CapturedCount))
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (AssertLogContains). Expected captured log containing `%s` (%d line(s) captured).%s%s"),
			*Substring,
			CapturedCount,
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
	}
}

void FAngelscriptScriptTestSuiteBinds::EndLogCapture(
	UAngelscriptTestSuite* Suite)
{
	if (TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite))
	{
		Context->EndLogCapture();
	}
}

void FAngelscriptScriptTestSuiteBinds::TickFrames(
	UAngelscriptTestSuite* Suite,
	int32 NumFrames,
	float DeltaSeconds)
{
	TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite);
	if (!Context.IsValid())
	{
		return;
	}

	if (NumFrames < 0 || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds < 0.0f)
	{
		Context->Fail(FString::Printf(
			TEXT("TickFrames requires non-negative NumFrames (%d) and finite non-negative DeltaSeconds (%.6f)."),
			NumFrames,
			DeltaSeconds));
		return;
	}

	UWorld* World = Context->GetWorld();
	if (World == nullptr)
	{
		return;
	}

	for (int32 Frame = 0; Frame < NumFrames; ++Frame)
	{
		World->Tick(ELevelTick::LEVELTICK_All, DeltaSeconds);
	}
}

void FAngelscriptScriptTestSuiteBinds::WaitUntil(
	UAngelscriptTestSuite* Suite,
	const FName& PredicateMethodName,
	int32 MaxFrames,
	float DeltaSeconds,
	const FString& Message)
{
	TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
		RequireContext(Suite);
	if (!Context.IsValid())
	{
		return;
	}

	if (MaxFrames <= 0 || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds < 0.0f)
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (WaitUntil). MaxFrames (%d) must be positive and DeltaSeconds (%.6f) must be finite and non-negative.%s%s"),
			MaxFrames,
			DeltaSeconds,
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}

	const UASClass* ScriptClass = Suite != nullptr ? Cast<UASClass>(Suite->GetClass()) : nullptr;
	asITypeInfo* TypeInfo = ScriptClass != nullptr
		? static_cast<asITypeInfo*>(ScriptClass->ScriptTypePtr)
		: nullptr;
	if (TypeInfo == nullptr || PredicateMethodName.IsNone())
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (WaitUntil). Cannot resolve predicate method '%s'.%s%s"),
			*PredicateMethodName.ToString(),
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}

	asIScriptFunction* Match = nullptr;
	const FString MethodStr = PredicateMethodName.ToString();
	const asUINT MethodCount = TypeInfo->GetMethodCount();
	for (asUINT Index = 0; Index < MethodCount; ++Index)
	{
		asIScriptFunction* Candidate = TypeInfo->GetMethodByIndex(Index);
		if (Candidate != nullptr
			&& Candidate->GetObjectType() != nullptr
			&& Candidate->GetParamCount() == 0
			&& Candidate->GetReturnTypeId() == asTYPEID_BOOL
			&& MethodStr.Equals(ANSI_TO_TCHAR(Candidate->GetName()), ESearchCase::CaseSensitive))
		{
			Match = Candidate;
			break;
		}
	}

	if (Match == nullptr)
	{
		Context->Fail(FString::Printf(
			TEXT("Assertion failed (WaitUntil). Parameterless bool method '%s' was not found on '%s'.%s%s"),
			*MethodStr,
			*Suite->GetClass()->GetName(),
			Message.IsEmpty() ? TEXT("") : TEXT(" "),
			*Message));
		return;
	}

	UWorld* World = Context->GetWorld();
	for (int32 Frame = 0; Frame < MaxFrames; ++Frame)
	{
		if (World != nullptr)
		{
			World->Tick(ELevelTick::LEVELTICK_All, DeltaSeconds);
		}

		FAngelscriptContext ChildContext(Suite, Match->GetEngine());
		if (ChildContext->Prepare(Match) < 0)
		{
			Context->Fail(FString::Printf(
				TEXT("Assertion failed (WaitUntil). Failed to prepare predicate method '%s'.%s%s"),
				*MethodStr,
				Message.IsEmpty() ? TEXT("") : TEXT(" "),
				*Message));
			return;
		}

		ChildContext->SetObject(Suite);
		const int ExecResult = ChildContext->Execute();
		if (ExecResult != asEXECUTION_FINISHED)
		{
			const ANSICHAR* RawException = ChildContext->GetExceptionString();
			if (FAngelscriptScriptTestRunner::IsControlledException(RawException))
			{
				FAngelscriptScriptTestRunner::ThrowControlledException();
				return;
			}

			const FString ExceptionStr = RawException != nullptr
				? ANSI_TO_TCHAR(RawException)
				: TEXT("<no exception text>");
			Context->Fail(FString::Printf(
				TEXT("Assertion failed (WaitUntil). Predicate '%s' threw an exception on frame %d: %s.%s%s"),
				*MethodStr,
				Frame + 1,
				*ExceptionStr,
				Message.IsEmpty() ? TEXT("") : TEXT(" "),
				*Message));
			return;
		}

		if (Context->HasFailed())
		{
			return;
		}

		if (ChildContext->GetReturnByte() != 0)
		{
			return;
		}
	}

	Context->Fail(FString::Printf(
		TEXT("Assertion failed (WaitUntil). Timed out waiting for '%s' after %d frame(s) (dt=%.4fs).%s%s"),
		*MethodStr,
		MaxFrames,
		DeltaSeconds,
		Message.IsEmpty() ? TEXT("") : TEXT(" "),
		*Message));
}
