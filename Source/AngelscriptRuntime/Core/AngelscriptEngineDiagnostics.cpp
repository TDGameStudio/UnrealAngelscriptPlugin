#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptEngineInternal.h"

#include "AngelscriptBinds.h"
#include "AngelscriptSettings.h"
#include "AngelscriptType.h"
#include "ClassGenerator/ASClass.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "Engine/Engine.h"
#include "HAL/PlatformTime.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "StaticJIT/AngelscriptJITBindingContext.h"
#include "StaticJIT/AngelscriptJITLibraryRegistry.h"
#include "StaticJIT/StaticJITHeader.h"
#include "Testing/AngelscriptScriptTestRunner.h"
#include "UObject/UnrealType.h"

#if WITH_AS_COVERAGE
#include "Extension/CodeCoverage/AngelscriptCodeCoverage.h"
#endif

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_module.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "as_typeinfo.h"
#include "EndAngelscriptHeaders.h"

FAngelscriptEngine::FAngelscriptDebugStack* GAngelscriptStack = nullptr;
// GAngelscriptEngine removed — engine resolution now uses FAngelscriptEngineContextStack
static bool GAngelscriptLineReentry = false;


bool FAngelscriptEngine::HasAnyDebugServerClients()
{
#if WITH_AS_DEBUGSERVER
	if (DebugServer == nullptr)
		return false;
	if (DebugServer->HasAnyClients())
		return true;
#endif
	return false;
}


#if !UE_BUILD_SHIPPING
void FAngelscriptEngine::GetOnScreenMessages(TMultiMap<FCoreDelegates::EOnScreenMessageSeverity, FText>& OutMessages)
{
#if AS_CAN_HOTRELOAD
	// This shouldn't be translated so... :) FromString it is.
	const static FText CompileErrorText = FText::FromString(TEXT("ANGELSCRIPT HOT-RELOAD FAILED -- KEEPING OLD CODE"));

	// If the previous hot-reload failed, display a useful message bejbi
	if (PreviouslyFailedReloadFiles.Num())
		OutMessages.Add(FCoreDelegates::EOnScreenMessageSeverity::Error, CompileErrorText);
#endif
}
#endif


#if WITH_AS_DEBUGSERVER
bool FAngelscriptEngine::IsEvaluatingDebuggerWatch()
{
	if (DebugServer == nullptr)
		return false;
	if (DebugServer->bIsEvaluatingDebuggerWatch)
		return true;
	return false;
}
#endif

FString FAngelscriptEngine::FormatDiagnostics()
{
	FString Str;
	for (auto& FileDiagElem : Diagnostics)
	{
		if (FileDiagElem.Value.Diagnostics.Num() == 0)
			continue;
		Str += TEXT("\n");
		Str += FileDiagElem.Value.Filename;
		Str += TEXT(":\n");
		for (auto& Diag : FileDiagElem.Value.Diagnostics)
		{
			if (Diag.Row || Diag.Column)
				Str += FString::Printf(TEXT("(%d:%d) "), Diag.Row, Diag.Column);
			Str += Diag.Message;
			Str += TEXT("\n");
		}
	}
	return Str;
}

void FAngelscriptEngine::ResetDiagnostics()
{
	Diagnostics.Empty();
}

void FAngelscriptEngine::EmitDiagnostics(class FSocket* Client)
{
	if (bRuntimeContext) return;
	// Output captured diagnostic messages to debugger
	for (auto Iterator = Diagnostics.CreateIterator(); Iterator; ++Iterator)
	{
		if (Iterator->Value.Diagnostics.Num() == 0)
		{
			if (Iterator->Value.bHasEmittedAny || Iterator->Value.bIsCompiling)
				EmitDiagnostics(Iterator->Value, Client);

#if WITH_AS_DEBUGSERVER
			if (Client == nullptr && (DebugServer == nullptr || DebugServer->HasAnyClients()))
				Iterator.RemoveCurrent();
#else
			Iterator.RemoveCurrent();
#endif
		}
		else
		{
			EmitDiagnostics(Iterator->Value, Client);
			Iterator->Value.bHasEmittedAny = true;
		}
	}

	bDiagnosticsDirty = false;
}

void FAngelscriptEngine::EmitDiagnostics(FDiagnostics& Diag, class FSocket* Client)
{
#if WITH_AS_DEBUGSERVER
	if (DebugServer == nullptr)
		return;

	FAngelscriptDiagnostics Message;
	Message.Filename = Diag.Filename;
	for (auto& Ms : Diag.Diagnostics)
	{
		FAngelscriptDiagnostic New;
		New.Message = Ms.Message;
		New.Line = Ms.Row;
		New.Character = Ms.Column;
		New.bIsError = Ms.bIsError;
		New.bIsInfo = Ms.bIsInfo;
		Message.Diagnostics.Add(New);
	}

	if (Client == nullptr)
		DebugServer->SendMessageToAll(EDebugMessageType::Diagnostics, Message);
	else
		DebugServer->SendMessageToClient(Client, EDebugMessageType::Diagnostics, Message);
#endif
}


void FAngelscriptEngine::ScriptCompileError(const FString& AbsoluteFilename, const FDiagnostic& Diagnostic)
{
	bDiagnosticsDirty = true;

	auto& FileDiagnostics = Diagnostics.FindOrAdd(AbsoluteFilename);
	FileDiagnostics.Filename = AbsoluteFilename;
	FileDiagnostics.Diagnostics.Add(Diagnostic);
	if (bRuntimeContext) return; // Candidate callers receive structured diagnostics before deciding how to display them.

	if (Diagnostic.bIsError)
	{
		UE_LOG(Angelscript, Error, TEXT("%s"), *Diagnostic.Message);
	}
	else
	{
		UE_LOG(Angelscript, Warning, TEXT("%s"), *Diagnostic.Message);
	}
}

void FAngelscriptEngine::ScriptCompileError(TSharedPtr<FAngelscriptModuleDesc> Module, int32 LineNumber, const FString& Message, bool bIsError)
{
	FAngelscriptEngine::FDiagnostic Diagnostic;
	Diagnostic.Message = Message;
	Diagnostic.Row = LineNumber;
	Diagnostic.Column = 1;
	Diagnostic.bIsError = bIsError;
	Diagnostic.bIsInfo = false;

	if (Module->Code.Num() != 0)
		ScriptCompileError(Module->Code[0].AbsoluteFilename, Diagnostic);
	else
		ScriptCompileError(Module->ModuleName, Diagnostic);
}

void FAngelscriptEngine::ScriptCompileError(UClass* InsideClass, const FString& FunctionName, const FString& Message, bool bIsError)
{
	UASClass* asClass = Cast<UASClass>(InsideClass);
	if (asClass == nullptr)
	{
		//UE_LOG(Angelscript, Warning, TEXT("Failed Cast to UASClass"))
		GLog->Log(TEXT("Failed Cast to UASClass"));
		return;
	}
	//auto* ScriptTypePtr = (asITypeInfo*)InsideClass->ScriptTypePtr;
	auto* ScriptTypePtr = (asITypeInfo*)asClass->ScriptTypePtr;
	if (ScriptTypePtr == nullptr)
	{
		ensureMsgf(false, TEXT("Not a script class."));
		return;
	}

	//auto* ScriptModule = static_cast<asCTypeInfo*>(ScriptTypePtr)->module;
	asIScriptModule* ScriptModule = static_cast<asCTypeInfo*>(ScriptTypePtr)->module;
	TSharedPtr<FAngelscriptModuleDesc> ModuleDesc;
	for (auto Elem : ActiveModules)
	{
		if (Elem.Value->ScriptModule == ScriptModule)
		{
			ModuleDesc = Elem.Value;
			break;
		}
	}
	if (!ModuleDesc.IsValid())
	{
		ensureMsgf(false, TEXT("Could not find compiled module."));
		return;
	}

	int32 LineNumber = 1;
	auto ClassDesc = ModuleDesc->GetClass(ScriptTypePtr);
	if (ClassDesc.IsValid())
	{
		LineNumber = ClassDesc->LineNumber;

		if (FunctionName.Len() != 0)
		{
			auto MethodDesc = ClassDesc->GetMethod(FunctionName);
			if (!MethodDesc.IsValid())
				MethodDesc = ClassDesc->GetMethodByScriptName(FunctionName);
			if (MethodDesc.IsValid())
				LineNumber = MethodDesc->LineNumber;
		}
	}

	ScriptCompileError(ModuleDesc, LineNumber, Message, bIsError);
}

void LogAngelscriptError(asSMessageInfo* Message, void* DataPtr)
{
	static FString PreviousSection;
	static int32 PreviousType;

	auto& Manager = FAngelscriptEngine::Get();
	if (Manager.bIgnoreCompileErrorDiagnostics)
		return;

	// Some compilation steps can happen on different threads, so we need to lock sending messages
	FScopeLock MessageLock(&Manager.CompilationLock);

	const FString Section = ANSI_TO_TCHAR(Message->section);
	const bool bHasSection = !Section.IsEmpty();

	bool bPrintSection = false;
	if (bHasSection)
	{
		if (PreviousSection != Section || PreviousType != Message->type)
		{
			PreviousSection = Section;
			PreviousType = Message->type;

			bPrintSection = true;
		}
	}

	FString ErrorMessage;
	if (Message->col || Message->row)
	{
		ErrorMessage = FString::Printf(TEXT("(%d:%d): %s"),
			Message->row, Message->col,
			ANSI_TO_TCHAR(Message->message)
		);
	}
	else
	{
		ErrorMessage = Message->message;
	}

	if (Message->type == asMSGTYPE_INFORMATION)
	{
		if (bPrintSection)
		{
			UE_LOG(Angelscript, Log, TEXT("%s:"), *Section);
		}
		UE_LOG(Angelscript, Log, TEXT(" %s"), *ErrorMessage);
	}
	else if (Message->type == asMSGTYPE_ERROR)
	{
		if (bPrintSection)
		{
			UE_LOG(Angelscript, Error, TEXT("%s:"), *Section);
		}
		UE_LOG(Angelscript, Error, TEXT(" %s"), *ErrorMessage);
	}
	else
	{
		if (bPrintSection)
		{
			UE_LOG(Angelscript, Warning, TEXT("%s:"), *Section);
		}
		UE_LOG(Angelscript, Warning, TEXT(" %s"), *ErrorMessage);
	}

	// Check if this message should be captured as a diagnostic
	auto* FileDiagnostics = Manager.Diagnostics.Find(Section);
	if (FileDiagnostics != nullptr)
	{
		FileDiagnostics->Diagnostics.Add({ ANSI_TO_TCHAR(Message->message), Message->row, Message->col,
			Message->type == asMSGTYPE_ERROR, Message->type == asMSGTYPE_INFORMATION });
		Manager.bDiagnosticsDirty = true;
	}
}

void GetStackTrace(
	TArray<FString>& OutTrace,
	const asSJITFailureRecord* CapturedFailureOverride = nullptr)
{
	auto* tld = asCThreadManager::GetLocalData();

	// A temporary nested VM/JIT context can unwind before the public caller
	// invokes its one-shot exception callback.  When the live active function
	// no longer matches the first throwing function, use the pointer-free stack
	// snapshot captured with that first failure instead of reporting only the
	// surviving outer frame.
	const asSJITFailureRecord* CapturedFailure =
		CapturedFailureOverride != nullptr
		&& CapturedFailureOverride->bHasFailure
		&& CapturedFailureOverride->CapturedStackFrames.GetLength() != 0
			? CapturedFailureOverride : nullptr;
	if (CapturedFailure == nullptr
		&& tld->activeExecution != nullptr
		&& tld->activeExecution->FailureRecord != nullptr)
	{
		const asSJITFailureRecord* const Candidate =
			tld->activeExecution->FailureRecord;
		// FunctionId < 0 means the first-failure record did not capture a
		// real engine-owned function. Do not call GetId() on TLD sentinels.
		const bool bLiveFunctionMatchesFailure =
			Candidate->FunctionId >= 0
			&& tld->activeFunction != nullptr
			&& tld->activeFunction->GetId() == Candidate->FunctionId;
		if (Candidate->bHasFailure
			&& Candidate->CapturedStackFrames.GetLength() != 0
			&& !bLiveFunctionMatchesFailure)
		{
			CapturedFailure = Candidate;
		}
	}
	if (CapturedFailure != nullptr)
	{
		if (CapturedFailure->CapturedStackModule.GetLength() != 0)
		{
			OutTrace.Add(ANSI_TO_TCHAR(
				CapturedFailure->CapturedStackModule.AddressOf()));
		}
		for (asUINT FrameIndex = 0;
			FrameIndex < CapturedFailure->CapturedStackFrames.GetLength();
			++FrameIndex)
		{
			OutTrace.Add(ANSI_TO_TCHAR(
				CapturedFailure->CapturedStackFrames[FrameIndex].AddressOf()));
		}
		return;
	}

	struct FStackFrameDescription
	{
		FString Frame;
		FString Module;
		UObject* ThisObject;
	};

	TArray<FStackFrameDescription, TInlineAllocator<16>> Stack;

	auto AppendExecution = [&Stack](FScriptExecution* Execution)
	{
		if (Execution == nullptr)
		{
			return;
		}

#if AS_JIT_DEBUG_CALLSTACKS
		auto* DebugStack = (FScopeJITDebugCallstack*)Execution->debugCallStack;
		while (DebugStack != nullptr)
		{
			auto* ThisObject = (UObject*)DebugStack->ThisObject;

			Stack.Add({
				FString::Printf(TEXT("  %s | Line %d"),
								ANSI_TO_TCHAR(DebugStack->FunctionName),
								DebugStack->LineNumber),
				ANSI_TO_TCHAR(DebugStack->Filename),
				ThisObject
			});

			DebugStack = DebugStack->PrevFrame;
		}
#endif
	};

	auto AppendContext = [&Stack](asCContext* Context)
	{
		if (Context == nullptr)
		{
			return;
		}

		int32 FrameCount = FMath::Min((int32)Context->GetCallstackSize(), 64);
		for (int32 i = 0; i < FrameCount; ++i)
		{
			asIScriptFunction* ScriptFunction = Context->GetFunction(i);
			if (ScriptFunction != nullptr)
			{
				int32 Line, Column;
				Line = Context->GetLineNumber(i, &Column, nullptr);

				FStackFrameDescription& Desc = Stack.Emplace_GetRef();
				Desc.Frame = FString::Printf(TEXT("  %s | Line %d | Col %d"),
					ANSI_TO_TCHAR(ScriptFunction->GetDeclaration(true, false, false, true)),
					Line, Column);
				Desc.Module = ANSI_TO_TCHAR((static_cast<asCScriptFunction*>(ScriptFunction)->module ? static_cast<asCScriptFunction*>(ScriptFunction)->module->GetName() : ""));
				Desc.ThisObject = nullptr;

				int ThisTypeId = Context->GetThisTypeId(i);
				if (ThisTypeId != 0)
				{
					auto* ThisType = Context->GetEngine()->GetTypeInfoById(ThisTypeId);
					if (ThisType != nullptr && (ThisType->GetFlags() & asOBJ_REF) != 0)
					{
						// All ref objects are UObjects
						UObject* ThisPtr = (UObject*)Context->GetThisPointer(i);
						Desc.ThisObject = ThisPtr;
					};
				}
			}
		}
	};

	if (tld->activeActivation != nullptr)
	{
		for (FScriptActivation* Activation = tld->activeActivation;
			Activation != nullptr;
			Activation = Activation->Previous)
		{
			if (Activation->Execution != nullptr)
			{
				AppendExecution(Activation->Execution);
			}
			else
			{
				AppendContext(Activation->Context);
			}
		}
	}
	else if (tld->activeExecution != nullptr)
	{
		asCContext* PreviousContext = nullptr;
		for (FScriptExecution* Execution = tld->activeExecution;
			Execution != nullptr;
			Execution = Execution->prevExecution)
		{
			AppendExecution(Execution);
			PreviousContext = Execution->prevContext;
		}
		AppendContext(PreviousContext);
	}
	else if (tld->activeContext != nullptr)
	{
		AppendContext(tld->activeContext);
	}
	else
	{
		OutTrace.Add(TEXT("No Angelscript Context"));
		return;
	}

	AActor* PreviousThisActor = nullptr;
	OutTrace.Reserve(Stack.Num());

	for (int32 i = Stack.Num() - 1; i >= 0; --i)
	{
		// All ref objects are UObjects
		UObject* ThisPtr = Stack[i].ThisObject;
		AActor* ThisActor = nullptr;

		// Find the actor that contains the object we're in
		while (ThisPtr != nullptr)
		{
			if (Cast<UPackage>(ThisPtr) != nullptr)
			{
				break;
			}
			if (Cast<AActor>(ThisPtr) != nullptr)
			{
				ThisActor = CastChecked<AActor>(ThisPtr);
				break;
			}

			ThisPtr = ThisPtr->GetOuter();
		}

		// Display the found actor unless we already displayed it earlier
		if (ThisActor != nullptr && ThisActor != PreviousThisActor)
		{
			FString OuterStr;
			if (auto* InLevel = ThisActor->GetLevel())
			{
				if (auto* LevelWorld = InLevel->GetOuter())
				{
					OuterStr = FString::Printf(TEXT(" in %s"), *LevelWorld->GetName());
				}
			}

#if WITH_EDITOR
			OutTrace.Insert(FString::Printf(TEXT("    (Actor: %s (Label: %s)%s)"),
				*ThisActor->GetName(), *ThisActor->GetActorLabel(), *OuterStr), 0);
#else
			OutTrace.Insert(FString::Printf(TEXT("    (Actor: %s%s)"),
				*ThisActor->GetName(), *OuterStr), 0);
#endif
			PreviousThisActor = ThisActor;
		}

		OutTrace.Insert(MoveTemp(Stack[i].Frame), 0);

		// Show the module name on top of the stack
		if (i == 0)
			OutTrace.Insert(MoveTemp(Stack[i].Module), 0);
	}
}

void LogScriptStack()
{
	TArray<FString> Trace;
	GetStackTrace(Trace);

	for (FString& Line : Trace)
		UE_LOG(Angelscript, Warning, TEXT("%s"),*Line);
}

FString GetScriptStack()
{
	TArray<FString> Trace;
	GetStackTrace(Trace);
	return FString::Join(Trace, TEXT("\n"));
}

void LogAngelscriptExceptionWithCapturedStack(
	const ANSICHAR* ExceptionString,
	const asSJITFailureRecord* CapturedFailure)
{
	if (FAngelscriptScriptTestRunner::IsControlledException(ExceptionString)
		|| FAngelscriptScriptTestRunner::
			ShouldSuppressScriptExceptionLogging())
	{
		return;
	}

#if WITH_AS_DEBUGSERVER
	if (FAngelscriptEngine::Get().IsEvaluatingDebuggerWatch())
		return;
#endif

	TGuardValue<bool> LineReentry(GAngelscriptLineReentry, true);

	if (ExceptionString == nullptr)
		ExceptionString = "NO EXCEPTION";

	UE_LOG(Angelscript, Error, TEXT("%s"), ANSI_TO_TCHAR(ExceptionString));

	TArray<FString> Trace;
	GetStackTrace(Trace, CapturedFailure);

	for (FString& Line : Trace)
		UE_LOG(Angelscript, Error, TEXT("%s"),*Line);

	// Print angelscript exceptions on screen
	if (GEngine != nullptr)
	{
		UKismetSystemLibrary::PrintString(
			GAmbientWorldContext,
			FString::Printf(
				TEXT("Angelscript Exception: %s\n%s"),
				ANSI_TO_TCHAR(ExceptionString),
				Trace.Num() >= 2 ? *Trace[1] : TEXT("")),
			true, false,
			FLinearColor::Red, 30.f);
	}

}

void LogAngelscriptException(const ANSICHAR* ExceptionString)
{
	LogAngelscriptExceptionWithCapturedStack(ExceptionString, nullptr);
}

void LogAngelscriptException(asIScriptContext* Context)
{
	const ANSICHAR* ExceptionString = Context->GetExceptionString();
	if (FAngelscriptScriptTestRunner::IsControlledException(ExceptionString)
		|| FAngelscriptScriptTestRunner::
			ShouldSuppressScriptExceptionLogging())
	{
		return;
	}
	const asSJITFailureRecord& JITFailure =
		static_cast<asCContext*>(Context)->m_jitFailureRecord;
	LogAngelscriptExceptionWithCapturedStack(
		ExceptionString,
		JITFailure.bHasFailure ? &JITFailure : nullptr);

#if WITH_AS_DEBUGSERVER
	if (IsInGameThread())
	{
		if (FAngelscriptEngine* AngelscriptManager = FAngelscriptEngine::TryGetByScriptEngine(Context->GetEngine()))
		{
			if (auto* DebugServer = AngelscriptManager->DebugServer)
				DebugServer->ProcessException(Context);
		}
	}
#endif
}

void FAngelscriptEngine::HandleExceptionFromJIT(const ANSICHAR* ExceptionString)
{
	LogAngelscriptException(ExceptionString);
}

void FAngelscriptEngine::TraceError(const ANSICHAR* Error)
{
	UE_LOG(Angelscript, Error, TEXT("%s"), ANSI_TO_TCHAR(Error));

	TArray<FString> Trace;
	GetStackTrace(Trace);

	for (FString& Line : Trace)
		UE_LOG(Angelscript, Error, TEXT("%s"),*Line);
}

FAngelscriptEngine::FAngelscriptDebugStack& GetStack(asIScriptContext* Context)
{
	asCContext* Ctx = (asCContext*)Context;
	if (Ctx->DebugFramePtr == nullptr)
	{
		Ctx->DebugFramePtr = new FAngelscriptEngine::FAngelscriptDebugStack;
	}
	return *(FAngelscriptEngine::FAngelscriptDebugStack*)Ctx->DebugFramePtr;
}

FDebugValuePrototype* GetDebugPrototype(asIScriptFunction* Function)
{
	asCScriptFunction* Func = (asCScriptFunction*)Function;
	if (Func->DebugPrototypePtr != nullptr)
		return (FDebugValuePrototype*)Func->DebugPrototypePtr;
	if (Func->scriptData == nullptr)
		return nullptr;

	FDebugValuePrototype* Proto = new FDebugValuePrototype;

	int32 VarCount = Function->GetVarCount();
	for (int32 i = 0; i < VarCount; ++i)
	{
		const char* VarName;
		int VarTypeId;

		Function->GetVar(i, &VarName, &VarTypeId);

		FAngelscriptTypeUsage Type = FAngelscriptTypeUsage::FromTypeId(VarTypeId);
		if (!Type.IsValid())
			continue;

		int32 Offset = Func->scriptData->variables[i]->stackOffset;
		if( (Func->scriptData->variables[i]->type.IsObject() && !Func->scriptData->variables[i]->type.IsObjectHandle()) || (Offset <= 0) )
		{
			// Determine if the object is really on the heap
			bool onHeap = false;
			if( Func->scriptData->variables[i]->type.IsObject() &&
				!Func->scriptData->variables[i]->type.IsObjectHandle() )
			{
				onHeap = true;
				if( Func->scriptData->variables[i]->type.GetTypeInfo()->GetFlags() & asOBJ_VALUE )
				{
					for( asUINT n = 0; n < Func->scriptData->objVariablePos.GetLength(); n++ )
					{
						if( Func->scriptData->objVariablePos[n] == Offset )
						{
							onHeap = n < Func->scriptData->objVariablesOnHeap;
							break;
						}
					}
				}
			}

			// If it wasn't an object on the heap, then check if it is a reference parameter
			if( !onHeap && Offset <= 0 )
			{
				// Determine what function argument this position matches
				int stackPos = 0;
				if( Func->objectType )
					stackPos -= AS_PTR_SIZE;

				if( Func->DoesReturnOnStack() )
					stackPos -= AS_PTR_SIZE;

				for( asUINT n = 0; n < Func->parameterTypes.GetLength(); n++ )
				{
					if( stackPos == Offset )
					{
						// The right argument was found. Is this a reference parameter?
						if( Func->inOutFlags[n] != asTM_NONE )
							onHeap = true;
						break;
					}

					stackPos -= Func->parameterTypes[n].GetSizeOnStackDWords();
				}
			}

			// Heap variables are references on the stack
			if (onHeap)
				Type.bIsReference = true;
		}

		FASDebugValue* DebugValue = Type.CreateDebugValue(*Proto, -Offset * 4);
		if (DebugValue != nullptr)
			DebugValue->Name = FName(ANSI_TO_TCHAR(VarName));
	}

	Func->DebugPrototypePtr = Proto;
	return Proto;
}

FAngelscriptEngine::FAngelscriptDebugFrame::~FAngelscriptDebugFrame()
{
#if WITH_AS_DEBUGVALUES
	if (Variables != nullptr)
		Prototype->Free(Variables);
#endif
}

void FAngelscriptEngine::UpdateLineCallbackState()
{
	bool bEverRunLineCallback = false;
	bool bAlwaysRunLineCallback = false;

#if WITH_AS_DEBUGSERVER
	if (DebugServer != nullptr)
	{
		if (DebugServer->bIsDebugging)
			bEverRunLineCallback = true;
		if (DebugServer->DataBreakpoints.Num() != 0)
			bEverRunLineCallback = true;
		if (DebugServer->bBreakNextScriptLine)
			bAlwaysRunLineCallback = true;
	}
#endif

#if WITH_AS_COVERAGE
	if (const FAngelscriptCodeCoverage* const Coverage =
		FAngelscriptCodeCoverageExtension::GetForEngine(*this);
		Coverage != nullptr && Coverage->IsRecording())
	{
		bEverRunLineCallback = true;
		bAlwaysRunLineCallback = true;
	}
#endif

#if WITH_AS_DEBUGVALUES
	bEverRunLineCallback = true;
	bAlwaysRunLineCallback = true;
#endif

	asCContext::CanEverRunLineCallback = bEverRunLineCallback;
	asCContext::ShouldAlwaysRunLineCallback = bAlwaysRunLineCallback;
}

EAngelscriptJITExecutionCapability
FAngelscriptEngine::CaptureCurrentJITExecutionRequirements()
{
	EAngelscriptJITExecutionCapability Required =
		EAngelscriptJITExecutionCapability::None;
	if (RuntimeConfig.bIsEditor || RuntimeConfig.bDevelopmentMode)
	{
		Required |= EAngelscriptJITExecutionCapability::FramePosition;
	}

#if WITH_AS_DEBUGSERVER
	if (DebugServer != nullptr)
	{
		if (DebugServer->bIsDebugging)
		{
			Required |= EAngelscriptJITExecutionCapability::LineCallback;
			Required |= EAngelscriptJITExecutionCapability::DebuggerStep;
			Required |= EAngelscriptJITExecutionCapability::DebuggerLocals;
		}
		if (DebugServer->bBreakNextScriptLine)
		{
			Required |= EAngelscriptJITExecutionCapability::LineCallback;
			Required |= EAngelscriptJITExecutionCapability::DebuggerStep;
		}
		if (!DebugServer->DataBreakpoints.IsEmpty())
		{
			Required |= EAngelscriptJITExecutionCapability::LineCallback;
			Required |= EAngelscriptJITExecutionCapability::DebuggerLocals;
		}
	}
#endif

#if WITH_AS_COVERAGE
	if (const FAngelscriptCodeCoverage* const Coverage =
		FAngelscriptCodeCoverageExtension::GetForEngine(
			*this);
		Coverage != nullptr && Coverage->IsRecording())
	{
		Required |= EAngelscriptJITExecutionCapability::LineCallback;
		Required |= EAngelscriptJITExecutionCapability::Coverage;
	}
#endif
	return Required;
}

bool FAngelscriptEngine::AllowsJITBindingExecution(
	asIScriptEngine* const ScriptEngine,
	const asSJITFunctionBinding& Binding)
{
	const FAngelscriptJITBindingContext* const BindingContext =
		FAngelscriptJITBindingContext::FromBindingUserData(Binding.UserData);
	if (BindingContext == nullptr
		|| !BindingContext->HasExecutionCapabilityProfile())
	{
		return true;
	}

	FAngelscriptEngine* const CurrentEngine = TryGetCurrentEngine();
	if (CurrentEngine == nullptr
		|| CurrentEngine->GetScriptEngine() != ScriptEngine)
	{
		return false;
	}
	EAngelscriptJITExecutionCapability Required =
		CurrentEngine->CaptureCurrentJITExecutionRequirements();
	const EAngelscriptJITExecutionCapability RuntimeTriggers =
		BindingContext->GetRuntimeExecutionRequirementTriggers();
	if (EnumHasAnyFlags(
			RuntimeTriggers,
			EAngelscriptJITExecutionCapability::LoopTimeout)
		&& UAngelscriptSettings::Get().EditorMaximumScriptExecutionTime > 0.0f)
	{
		Required |= EAngelscriptJITExecutionCapability::LoopTimeout;
	}
	return BindingContext->AllowsExecutionCapabilities(Required);
}

void AngelscriptLineCallback(asCContext* Context)
{
	// Only do this for things running on the game thread
	if (!IsInGameThread())
		return;

	// Guard for reentry on this function. Script called
	// inside of a line callback is not considered for line callbacks.
	if (GAngelscriptLineReentry)
		return;
	GAngelscriptLineReentry = true;

	FAngelscriptEngine* const AngelscriptManager =
		FAngelscriptEngine::TryGetByScriptEngine(Context->GetEngine());
	if (AngelscriptManager == nullptr)
	{
		GAngelscriptLineReentry = false;
		return;
	}

#if WITH_AS_DEBUGVALUES
	auto& Stack = GetStack(Context);
	GAngelscriptStack = &Stack;

	int32 StackSize = Context->GetCallstackSize();
	if (StackSize != Stack.Frames.Num()
		|| (StackSize != 0 && Stack.Frames[0].ScriptFunction != Context->GetFunction(0)))
	{
		Stack.Frames.SetNum(StackSize, false);

		for (int32 i = 0; i < StackSize; ++i)
		{
			auto& Frame = Stack.Frames[i];
			auto* ScriptFunction = Context->GetFunction(i);
			if (ScriptFunction == Frame.ScriptFunction)
				continue;

			Frame.ScriptFunction = Context->GetFunction(i);
			Frame.LineNumber = Context->GetLineNumber(i, nullptr, &Frame.File);

			if (Frame.Prototype && Frame.Variables)
			{
				Frame.Prototype->Free(Frame.Variables);
				Frame.Variables = nullptr;
			}

			if (Frame.ScriptFunction != nullptr)
			{
				Frame.Function = Frame.ScriptFunction->GetName();
				auto* ScriptClass = Frame.ScriptFunction->GetObjectType();
				Frame.Class = ScriptClass ? ScriptClass->GetName() : nullptr;

				Frame.Prototype = GetDebugPrototype(Frame.ScriptFunction);
				if (Frame.Prototype != nullptr)
				{
					Frame.Variables = (FDebugValues*)Frame.Prototype->Instantiate(
						((asCContext*)Context)->GetStackFrame(i)
					);
				}
			}
			else
			{
				Frame.Function = nullptr;
				Frame.Class = nullptr;
				Frame.Prototype = nullptr;
			}

			Frame.This = (UObject*)Context->GetThisPointer(i);
		}
	}
	else if(StackSize != 0)
	{
		auto& Frame = Stack.Frames[0];
		Frame.LineNumber = Context->GetLineNumber(0, nullptr, nullptr);
	}
#endif

#if WITH_AS_DEBUGSERVER
	if (auto* DebugServer = AngelscriptManager->DebugServer)
		DebugServer->ProcessScriptLine(Context);
#endif

#if WITH_AS_COVERAGE
	if (FAngelscriptCodeCoverage* CodeCoverage =
		FAngelscriptCodeCoverageExtension::GetForEngine(*AngelscriptManager))
	{
		int Column;
		int Line = Context->GetLineNumber(0, &Column, nullptr);
		asIScriptFunction* CurrentFunction = Context->GetFunction(0);
		FString ModuleName = ANSI_TO_TCHAR((static_cast<asCScriptFunction*>(CurrentFunction)->module ? static_cast<asCScriptFunction*>(CurrentFunction)->module->GetName() : ""));
		TSharedPtr<struct FAngelscriptModuleDesc> Module =
			AngelscriptManager->GetModule(ModuleName);
		if (Module != nullptr)
		{
			CodeCoverage->HitLine(*Module, Line);
		}
	}
#endif

	GAngelscriptLineReentry = false;
}

void AngelscriptStackPopCallback(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd)
{
#if WITH_AS_DEBUGSERVER
	FAngelscriptEngine* const AngelscriptManager =
		FAngelscriptEngine::TryGetByScriptEngine(Context->GetEngine());
	if (AngelscriptManager != nullptr)
	{
		if (auto* DebugServer = AngelscriptManager->DebugServer)
		{
			DebugServer->ProcessScriptStackPop(
				Context, OldStackFrameStart, OldStackFrameEnd);
		}
	}
#endif
}

void AngelscriptLoopDetectionCallback(asCContext* Context)
{
	float MaximumScriptExecutionTime = UAngelscriptSettings::Get().EditorMaximumScriptExecutionTime;
	if (MaximumScriptExecutionTime > 0)
	{
		if (Context->m_loopDetectionExclusionCounter != 0)
			return;

		// Loop detection triggers every 100,000 executed lines of script code or so,
		// and should kill script functions that run for too long.
		// Note that loop detection won't happen in release builds.
		double CurrentTime = FPlatformTime::Seconds();
		if (Context->m_loopDetectionTimer == -1.0)
		{
			// No time has been established for this context yet, so set it and see if we time out later
			Context->m_loopDetectionTimer = CurrentTime;
			return;
		}

		if (Context->m_loopDetectionTimer < CurrentTime - MaximumScriptExecutionTime)
		{
			Context->SetException("Script function took too long to execute. Potentially an infinite loop? (timeout controlled by EditorMaximumScriptExecutionTime setting)");
			return;
		}
	}
}

#if WITH_EDITOR
FAngelscriptExcludeScopeFromLoopTimeout::FAngelscriptExcludeScopeFromLoopTimeout()
{
	Context = (asCContext*)asGetActiveContext();
	if (Context != nullptr)
	{
		Context->m_loopDetectionExclusionCounter += 1;
		StartTime = FPlatformTime::Seconds();
	}
}

FAngelscriptExcludeScopeFromLoopTimeout::~FAngelscriptExcludeScopeFromLoopTimeout()
{
	if (Context != nullptr)
	{
		Context->m_loopDetectionExclusionCounter -= 1;

		// If the scope took 1 second we remove 1 second from the timeout
		if (Context->m_loopDetectionExclusionCounter == 0 && Context->m_loopDetectionTimer != -1.0)
		{
			double NowTime = FPlatformTime::Seconds();
			Context->m_loopDetectionTimer = FMath::Min(Context->m_loopDetectionTimer + (NowTime - StartTime), NowTime);
		}
	}
}
#endif

TArray<FString> FAngelscriptEngine::GetAngelscriptCallstack()
{
	TArray<FString> Trace;
	GetStackTrace(Trace);
	return Trace;
}

FString FAngelscriptEngine::FormatAngelscriptCallstack()
{
	return GetScriptStack();
}

FString FAngelscriptEngine::GetAngelscriptExecutionPosition()
{
	auto* tld = asCThreadManager::GetLocalData();
	if (tld->activeExecution != nullptr)
	{
#if AS_JIT_DEBUG_CALLSTACKS
		auto* DebugStack = (FScopeJITDebugCallstack*)tld->activeExecution->debugCallStack;
		if (DebugStack == nullptr)
			return TEXT("");

		return FString::Printf(TEXT("%s::%d"),
			ANSI_TO_TCHAR(DebugStack->Filename),
			DebugStack->LineNumber);
#else
		return TEXT("");
#endif
	}
	else
	{
		auto* Context = asGetActiveContext();
		if (Context == nullptr)
			return TEXT("");

		if (Context->GetCallstackSize() == 0)
			return TEXT("");

		const char* Filename;
		int32 LineNumber = Context->GetLineNumber(0, nullptr, &Filename);

		return FString::Printf(TEXT("%s::%d"), ANSI_TO_TCHAR(Filename), LineNumber);
	}
}

void FAngelscriptEngine::GetAngelscriptExecutionFileAndLine(FString& OutFilename, int& OutLineNumber)
{
	auto* tld = asCThreadManager::GetLocalData();
	if (tld->activeExecution != nullptr)
	{
#if AS_JIT_DEBUG_CALLSTACKS
		auto* DebugStack = (FScopeJITDebugCallstack*)tld->activeExecution->debugCallStack;
		if (DebugStack != nullptr)
		{
			OutFilename = ANSI_TO_TCHAR(DebugStack->Filename);
			OutLineNumber = DebugStack->LineNumber;
			return;
		}
#endif

		OutFilename = TEXT("");
		OutLineNumber = -1;
	}
	else
	{
		auto* Context = asGetActiveContext();
		if (Context == nullptr)
			return;

		if (Context->GetCallstackSize() == 0)
			return;

		const char* Filename;
		int32 LineNumber = Context->GetLineNumber(0, nullptr, &Filename);

		OutFilename = ANSI_TO_TCHAR(Filename);
		OutLineNumber = LineNumber;
	}
}

UObject* FAngelscriptEngine::GetAngelscriptExecutionThisObject(int32 StackFrame)
{
	if (StackFrame < 0)
		return nullptr;

	auto* tld = asCThreadManager::GetLocalData();
	auto TryResolveExecutionFrame = [&StackFrame](
		FScriptExecution* Execution,
		UObject*& OutThisObject) -> bool
	{
		if (Execution == nullptr)
		{
			return false;
		}

#if AS_JIT_DEBUG_CALLSTACKS
		auto* DebugStack = (FScopeJITDebugCallstack*)Execution->debugCallStack;
		while (DebugStack != nullptr)
		{
			if (StackFrame == 0)
			{
				OutThisObject = (UObject*)DebugStack->ThisObject;
				return true;
			}

			--StackFrame;
			DebugStack = DebugStack->PrevFrame;
		}
#endif
		return false;
	};

	auto TryResolveContextFrame = [&StackFrame](
		asCContext* Context,
		UObject*& OutThisObject) -> bool
	{
		if (Context == nullptr)
		{
			return false;
		}

		const int32 FrameCount = (int32)Context->GetCallstackSize();
		if (StackFrame >= FrameCount)
		{
			StackFrame -= FrameCount;
			return false;
		}

		void* ThisPtr = Context->GetThisPointer(StackFrame);
		if (ThisPtr != nullptr)
		{
			asITypeInfo* ThisType = Context->GetEngine()->GetTypeInfoById(
				Context->GetThisTypeId(StackFrame));
			if (ThisType != nullptr && (ThisType->GetFlags() & asOBJ_REF) != 0)
			{
				OutThisObject = (UObject*)ThisPtr;
			}
		}
		return true;
	};

	UObject* ThisObject = nullptr;
	if (tld->activeActivation != nullptr)
	{
		for (FScriptActivation* Activation = tld->activeActivation;
			Activation != nullptr;
			Activation = Activation->Previous)
		{
			const bool bResolved = Activation->Execution != nullptr
				? TryResolveExecutionFrame(Activation->Execution, ThisObject)
				: TryResolveContextFrame(Activation->Context, ThisObject);
			if (bResolved)
			{
				return ThisObject;
			}
		}
		return nullptr;
	}

	asCContext* PreviousContext = nullptr;
	for (FScriptExecution* Execution = tld->activeExecution;
		Execution != nullptr;
		Execution = Execution->prevExecution)
	{
		if (TryResolveExecutionFrame(Execution, ThisObject))
		{
			return ThisObject;
		}
		PreviousContext = Execution->prevContext;
	}
	if (PreviousContext == nullptr)
	{
		PreviousContext = tld->activeContext;
	}
	if (TryResolveContextFrame(PreviousContext, ThisObject))
	{
		return ThisObject;
	}
	return nullptr;
}

bool FAngelscriptEngine::TryBreakpointAngelscriptDebugging(const TCHAR* Message)
{
#if WITH_AS_DEBUGSERVER
	auto& Manager = FAngelscriptEngine::Get();
	if (Manager.DebugServer == nullptr)
		return false;
	if (!Manager.DebugServer->bIsDebugging)
		return false;
	if (Manager.DebugServer->bIsPaused)
		return false;

	auto* Context = asGetActiveContext();
	if (Context == nullptr)
		return false;

	FStoppedMessage StopMessage;
	if (Message != nullptr)
	{
		StopMessage.Reason = TEXT("exception");
		StopMessage.Text = Message;
	}
	else
	{
		StopMessage.Reason = TEXT("breakpoint");
	}

	Manager.DebugServer->PauseExecution(&StopMessage);
	return true;
#else
	return false;
#endif
}


