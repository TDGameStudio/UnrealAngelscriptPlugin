#include "Framework/RuntimeCompilationTestOwner.h"
#include "BindTestHarness.h"
#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "AngelscriptDescriptors.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_module.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Class.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

namespace DelegateRuntimeErrorsTests
{
	FAngelscriptRuntimeTestOwner MakeHostEngine(FString& OutDiagnostic)
	{
		return FAngelscriptRuntimeTestOwner::Create(OutDiagnostic);
	}

	bool WriteAndPreprocess(
		const TCHAR* RelativeFilename,
		const FString& Script,
		TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules,
		FString& OutError)
	{
		const FString AbsoluteFilename = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation"), RelativeFilename);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(AbsoluteFilename), true);
		if (!FFileHelper::SaveStringToFile(Script, *AbsoluteFilename))
		{
			OutError = FString::Printf(TEXT("could not write %s"), *AbsoluteFilename);
			return false;
		}
		const FAngelscriptSource Source = FAngelscriptSource::FromGameFile(RelativeFilename, AbsoluteFilename);
		const FAngelscriptRawModuleBuildInput Inputs[] = { {&Source, false} };
		if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(Inputs, nullptr, OutModules, OutError))
		{
			if (OutError.IsEmpty())
			{
				OutError = TEXT("raw module shell build failed");
			}
			return false;
		}
		if (OutModules.Num() != 1)
		{
			OutError = FString::Printf(TEXT("expected 1 module, got %d"), OutModules.Num());
			return false;
		}
		return true;
	}

	bool Compile(
		FAngelscriptEngine& Engine,
		TArray<TSharedRef<FAngelscriptModuleDesc>>& InModules,
		FString& OutError)
	{
		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		const ECompileResult Result = Engine.CompileModules(ECompileType::Initial, InModules, OutModules);
		if (Result != ECompileResult::FullyHandled && Result != ECompileResult::PartiallyHandled)
		{
			OutError = FString::Printf(TEXT("CompileModules=%d diagnostics=%s"), int32(Result), *Engine.FormatDiagnostics());
			return false;
		}
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : InModules)
		{
			if (Module->bCompileError || Module->ScriptModule == nullptr)
			{
				OutError = FString::Printf(
					TEXT("compileError=%d scriptModule=%d diagnostics=%s"),
					Module->bCompileError ? 1 : 0,
					Module->ScriptModule ? 1 : 0,
					*Engine.FormatDiagnostics());
				return false;
			}
		}
		return true;
	}

	UClass* FindDescribedClass(const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules, const TCHAR* ClassName)
	{
		const FString Wanted = ClassName;
		const FString WantedNoPrefix = Wanted.StartsWith(TEXT("U")) ? Wanted.Mid(1) : Wanted;
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
		{
			for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Module->Classes)
			{
				if (ClassDesc->ClassName == Wanted
					|| ClassDesc->ClassName == WantedNoPrefix
					|| ClassDesc->ClassName == TEXT("U") + WantedNoPrefix)
				{
					return ClassDesc->Class;
				}
			}
		}
		return nullptr;
	}

	asIScriptFunction* FindMethod(asIScriptModule* ScriptModule, const char* TypeName, const char* MethodName)
	{
		if (!ScriptModule || !TypeName || !MethodName)
		{
			return nullptr;
		}
		asITypeInfo* Type = ScriptModule->GetTypeInfoByName(TypeName);
		return Type ? Type->GetMethodByName(MethodName) : nullptr;
	}

	asIScriptFunction* FindGlobal(asIScriptEngine* Engine, const char* Name)
	{
		if (!Engine || !Name)
		{
			return nullptr;
		}
		const asUINT Count = Engine->GetGlobalFunctionCount();
		for (asUINT Index = 0; Index < Count; ++Index)
		{
			asIScriptFunction* Function = Engine->GetGlobalFunctionByIndex(Index);
			if (Function && FCStringAnsi::Strcmp(Function->GetName(), Name) == 0)
			{
				return Function;
			}
		}
		return nullptr;
	}

	bool CallMethod(asIScriptEngine* ScriptEngine, asIScriptFunction* Method, UObject* Receiver, FString& OutError)
	{
		asIScriptContext* Context = ScriptEngine->CreateContext();
		if (!Context)
		{
			OutError = TEXT("CreateContext failed");
			return false;
		}
		ON_SCOPE_EXIT { Context->Release(); };
		if (Context->Prepare(Method) < 0 || Context->SetObject(Receiver) < 0)
		{
			OutError = TEXT("Prepare/SetObject failed");
			return false;
		}
		const int Executed = Context->Execute();
		if (Executed != asEXECUTION_FINISHED)
		{
			OutError = FString::Printf(TEXT("execute=%d exception=%s"), Executed, UTF8_TO_TCHAR(Context->GetExceptionString()));
			return false;
		}
		return true;
	}

	bool CallMethodWithObjectArg(
		asIScriptEngine* ScriptEngine,
		asIScriptFunction* Method,
		UObject* Receiver,
		UObject* ArgObject,
		FString& OutError)
	{
		asIScriptContext* Context = ScriptEngine->CreateContext();
		if (!Context)
		{
			OutError = TEXT("CreateContext failed");
			return false;
		}
		ON_SCOPE_EXIT { Context->Release(); };
		if (Context->Prepare(Method) < 0
			|| Context->SetObject(Receiver) < 0
			|| Context->SetArgObject(0, ArgObject) < 0)
		{
			OutError = TEXT("Prepare/SetArg failed");
			return false;
		}
		const int Executed = Context->Execute();
		if (Executed != asEXECUTION_FINISHED)
		{
			OutError = FString::Printf(TEXT("execute=%d exception=%s"), Executed, UTF8_TO_TCHAR(Context->GetExceptionString()));
			return false;
		}
		return true;
	}

	bool CallMethodExpectingException(
		asIScriptEngine* ScriptEngine,
		asIScriptFunction* Method,
		UObject* Receiver,
		FString& OutException)
	{
		asIScriptContext* Context = ScriptEngine->CreateContext();
		if (!Context)
		{
			OutException = TEXT("CreateContext failed");
			return false;
		}
		ON_SCOPE_EXIT { Context->Release(); };
		if (Context->Prepare(Method) < 0 || Context->SetObject(Receiver) < 0)
		{
			OutException = TEXT("Prepare/SetObject failed");
			return false;
		}
		const int Executed = Context->Execute();
		if (Executed != asEXECUTION_EXCEPTION)
		{
			OutException = FString::Printf(TEXT("expected exception, got execute=%d"), Executed);
			return false;
		}
		OutException = UTF8_TO_TCHAR(Context->GetExceptionString());
		return true;
	}

	int32 ExecuteGlobalInt(asIScriptEngine* ScriptEngine, asIScriptFunction* Function, FString& OutError)
	{
		asIScriptContext* Context = ScriptEngine->CreateContext();
		if (!Context)
		{
			OutError = TEXT("CreateContext failed");
			return INDEX_NONE;
		}
		ON_SCOPE_EXIT { Context->Release(); };
		if (Context->Prepare(Function) < 0)
		{
			OutError = TEXT("Prepare failed");
			return INDEX_NONE;
		}
		const int Executed = Context->Execute();
		if (Executed != asEXECUTION_FINISHED)
		{
			OutError = FString::Printf(TEXT("execute=%d exception=%s"), Executed, UTF8_TO_TCHAR(Context->GetExceptionString()));
			return INDEX_NONE;
		}
		return static_cast<int32>(Context->GetReturnDWord());
	}
}

struct FBindFixture_DelegateRuntimeErrorsTests_DelegateRuntimeErrors_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void BindAndAddRejectNullMissingAndNonUFunction()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateRuntimeErrorsTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateRuntimeErrorsTests::WriteAndPreprocess(
			TEXT("DelegateRuntimeErrors/NullMissingNonUFunction.as"),
			TEXT("UCLASS()\n")
			TEXT("class UDelegateRtErrNullProbe : UObject\n")
			TEXT("{\n")
			TEXT("\tvoid PlainMethod() {}\n")
			TEXT("\tvoid BindNull() { UObject NullObj = nullptr; FWidgetAnimationDynamicEvent D; D.BindUFunction(NullObj, FName(\"PlainMethod\")); }\n")
			TEXT("\tvoid AddNull() { UObject NullObj = nullptr; FOnButtonClickedEvent M; M.AddUFunction(NullObj, FName(\"PlainMethod\")); }\n")
			TEXT("\tvoid BindMissing() { FWidgetAnimationDynamicEvent D; D.BindUFunction(this, FName(\"NoSuchFunction\")); }\n")
			TEXT("\tvoid AddMissing() { FOnButtonClickedEvent M; M.AddUFunction(this, FName(\"NoSuchFunction\")); }\n")
			TEXT("\tvoid BindNonUFunction() { FWidgetAnimationDynamicEvent D; D.BindUFunction(this, FName(\"PlainMethod\")); }\n")
			TEXT("\tvoid AddNonUFunction() { FOnButtonClickedEvent M; M.AddUFunction(this, FName(\"PlainMethod\")); }\n")
			TEXT("}\n"),
			Modules,
			Error), *Error));
		ASSERT_THAT(IsTrue(DelegateRuntimeErrorsTests::Compile(*Engine, Modules, Error), *Error));

		UClass* ProbeClass = DelegateRuntimeErrorsTests::FindDescribedClass(Modules, TEXT("UDelegateRtErrNullProbe"));
		ASSERT_THAT(IsNotNull(ProbeClass));
		TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), ProbeClass));
		asIScriptModule* ScriptModule = Modules[0]->ScriptModule;

		struct FCase
		{
			const char* MethodName;
			const TCHAR* ExpectedSubstring;
		};

		static const FCase Cases[] =
		{
			{ "BindNull", TEXT("Null object") },
			{ "AddNull", TEXT("Null object") },
			{ "BindMissing", TEXT("Could not find function") },
			{ "AddMissing", TEXT("Could not find function") },
			{ "BindNonUFunction", TEXT("Could not find function") },
			{ "AddNonUFunction", TEXT("Could not find function") },
		};

		for (const FCase& Case : Cases)
		{
			asIScriptFunction* Method = DelegateRuntimeErrorsTests::FindMethod(ScriptModule, "UDelegateRtErrNullProbe", Case.MethodName);
			ASSERT_THAT(IsNotNull(Method));

			FString ExceptionText;
			ASSERT_THAT(IsTrue(
				DelegateRuntimeErrorsTests::CallMethodExpectingException(Engine->GetScriptEngine(), Method, Probe.Get(), ExceptionText),
				*ExceptionText));
			ASSERT_THAT(IsTrue(ExceptionText.Contains(Case.ExpectedSubstring), *ExceptionText));
		}
	}

	void BindRejectsRuntimeSignatureMismatches()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateRuntimeErrorsTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateRuntimeErrorsTests::WriteAndPreprocess(
			TEXT("DelegateRuntimeErrors/SignatureMismatches.as"),
			TEXT("UCLASS()\n")
			TEXT("class UDelegateRtErrSigProbe : UObject\n")
			TEXT("{\n")
			TEXT("\tUFUNCTION() int32 RetIntNoArgs() { return 1; }\n")
			TEXT("\tUFUNCTION() void TwoInts(int32 A, int32 B) {}\n")
			TEXT("\tUFUNCTION() void OneString(FString Text) {}\n")
			TEXT("\tvoid BindWrongReturn() { FWidgetAnimationDynamicEvent D; D.BindUFunction(this, FName(\"RetIntNoArgs\")); }\n")
			TEXT("\tvoid BindWrongArity() { FWidgetAnimationDynamicEvent D; D.BindUFunction(this, FName(\"TwoInts\")); }\n")
			TEXT("\tvoid BindWrongParamType() { FOnButtonClickedEvent M; M.AddUFunction(this, FName(\"OneString\")); }\n")
			TEXT("}\n"),
			Modules,
			Error), *Error));
		ASSERT_THAT(IsTrue(DelegateRuntimeErrorsTests::Compile(*Engine, Modules, Error), *Error));

		UClass* ProbeClass = DelegateRuntimeErrorsTests::FindDescribedClass(Modules, TEXT("UDelegateRtErrSigProbe"));
		ASSERT_THAT(IsNotNull(ProbeClass));
		TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), ProbeClass));
		asIScriptModule* ScriptModule = Modules[0]->ScriptModule;

		static const char* Methods[] =
		{
			"BindWrongReturn",
			"BindWrongArity",
			"BindWrongParamType",
		};

		for (const char* MethodName : Methods)
		{
			asIScriptFunction* Method = DelegateRuntimeErrorsTests::FindMethod(ScriptModule, "UDelegateRtErrSigProbe", MethodName);
			ASSERT_THAT(IsNotNull(Method));

			FString ExceptionText;
			ASSERT_THAT(IsTrue(
				DelegateRuntimeErrorsTests::CallMethodExpectingException(Engine->GetScriptEngine(), Method, Probe.Get(), ExceptionText),
				*ExceptionText));
			ASSERT_THAT(IsTrue(ExceptionText.Contains(TEXT("not compatible")), *ExceptionText));
		}
	}

	void UnboundAndGarbageCollectedDynamicExecuteThrows()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateRuntimeErrorsTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateRuntimeErrorsTests::WriteAndPreprocess(
			TEXT("DelegateRuntimeErrors/UnboundAndGCExecute.as"),
			TEXT("DECLARE_DYNAMIC_DELEGATE_OneParam(FRtErrExecDel, int32, Value);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegateRtErrTarget : UObject\n")
			TEXT("{\n")
			TEXT("\tUPROPERTY() int32 Sum = 0;\n")
			TEXT("\tUFUNCTION() void OnValue(int32 Value) { Sum += Value; }\n")
			TEXT("}\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegateRtErrOwner : UObject\n")
			TEXT("{\n")
			TEXT("\tUPROPERTY() FRtErrExecDel Stored;\n")
			TEXT("\tvoid BindTarget(UDelegateRtErrTarget Target)\n")
			TEXT("\t{\n")
			TEXT("\t\tStored.BindUFunction(Target, FName(\"OnValue\"));\n")
			TEXT("\t}\n")
			TEXT("\tvoid ExecuteStored()\n")
			TEXT("\t{\n")
			TEXT("\t\tStored.Execute(7);\n")
			TEXT("\t}\n")
			TEXT("}\n"),
			Modules,
			Error), *Error));
		ASSERT_THAT(IsTrue(DelegateRuntimeErrorsTests::Compile(*Engine, Modules, Error), *Error));

		UClass* TargetClass = DelegateRuntimeErrorsTests::FindDescribedClass(Modules, TEXT("UDelegateRtErrTarget"));
		UClass* OwnerClass = DelegateRuntimeErrorsTests::FindDescribedClass(Modules, TEXT("UDelegateRtErrOwner"));
		ASSERT_THAT(IsNotNull(TargetClass));
		ASSERT_THAT(IsNotNull(OwnerClass));

		TStrongObjectPtr<UObject> Owner(NewObject<UObject>(GetTransientPackage(), OwnerClass));
		asIScriptModule* ScriptModule = Modules[0]->ScriptModule;
		asIScriptFunction* BindTarget = DelegateRuntimeErrorsTests::FindMethod(ScriptModule, "UDelegateRtErrOwner", "BindTarget");
		asIScriptFunction* ExecuteStored = DelegateRuntimeErrorsTests::FindMethod(ScriptModule, "UDelegateRtErrOwner", "ExecuteStored");
		ASSERT_THAT(IsNotNull(BindTarget));
		ASSERT_THAT(IsNotNull(ExecuteStored));

		// 1. Unbound dynamic Execute() throws
		FString UnboundException;
		ASSERT_THAT(IsTrue(
			DelegateRuntimeErrorsTests::CallMethodExpectingException(Engine->GetScriptEngine(), ExecuteStored, Owner.Get(), UnboundException),
			*UnboundException));
		ASSERT_THAT(IsTrue(UnboundException.Contains(TEXT("unbound")), *UnboundException));

		// 2. Bound target executes normally, then GC invalidates the weak target so Execute() throws
		UObject* RawTarget = NewObject<UObject>(GetTransientPackage(), TargetClass);
		TWeakObjectPtr<UObject> WeakTarget = RawTarget;
		ASSERT_THAT(IsTrue(
			DelegateRuntimeErrorsTests::CallMethodWithObjectArg(Engine->GetScriptEngine(), BindTarget, Owner.Get(), RawTarget, Error),
			*Error));
		ASSERT_THAT(IsTrue(
			DelegateRuntimeErrorsTests::CallMethod(Engine->GetScriptEngine(), ExecuteStored, Owner.Get(), Error),
			*Error));

		RawTarget->MarkAsGarbage();
		CollectGarbage(RF_NoFlags);
		ASSERT_THAT(IsFalse(WeakTarget.IsValid(), TEXT("Target should be collected by GC")));

		FString StaleException;
		ASSERT_THAT(IsTrue(
			DelegateRuntimeErrorsTests::CallMethodExpectingException(Engine->GetScriptEngine(), ExecuteStored, Owner.Get(), StaleException),
			*StaleException));
		ASSERT_THAT(IsTrue(StaleException.Contains(TEXT("unbound")), *StaleException));
	}

	void InvalidHandleRemoveIsSafeNoOp()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateRuntimeErrorsTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateRuntimeErrorsTests::WriteAndPreprocess(
			TEXT("DelegateRuntimeErrors/InvalidHandleRemove.as"),
			TEXT("DECLARE_MULTICAST_DELEGATE_OneParam(FRtErrBus, int32);\n")
			TEXT("int32 GRtErrHits = 0;\n")
			TEXT("void OnHitA(int32 V) { GRtErrHits += V; }\n")
			TEXT("void OnHitB(int32 V) { GRtErrHits += V * 10; }\n")
			TEXT("int32 RunInvalidHandleRemove()\n")
			TEXT("{\n")
			TEXT("\tGRtErrHits = 0;\n")
			TEXT("\tFRtErrBus Bus;\n")
			TEXT("\tFRtErrBus OtherBus;\n")
			TEXT("\tuint64 LiveHandle = Bus.Add(OnHitA);\n")
			TEXT("\tuint64 RemovedHandle = Bus.Add(OnHitB);\n")
			TEXT("\tuint64 InvalidHandle = 999999;\n")
			TEXT("\tuint64 EmptyHandle = 0;\n")
			TEXT("\tBus.Remove(EmptyHandle);\n")
			TEXT("\tBus.Remove(InvalidHandle);\n")
			TEXT("\tBus.Remove(RemovedHandle);\n")
			TEXT("\tBus.Remove(RemovedHandle);\n")
			TEXT("\tBus.Broadcast(4);\n")
			TEXT("\tBus.Remove(LiveHandle);\n")
			TEXT("\tBus.Broadcast(4);\n")
			TEXT("\treturn GRtErrHits;\n")
			TEXT("}\n"),
			Modules,
			Error), *Error));
		ASSERT_THAT(IsTrue(DelegateRuntimeErrorsTests::Compile(*Engine, Modules, Error), *Error));

		asIScriptFunction* RunFn = DelegateRuntimeErrorsTests::FindGlobal(Engine->GetScriptEngine(), "RunInvalidHandleRemove");
		ASSERT_THAT(IsNotNull(RunFn));

		FString ExecError;
		const int32 Got = DelegateRuntimeErrorsTests::ExecuteGlobalInt(Engine->GetScriptEngine(), RunFn, ExecError);
		ASSERT_THAT(AreEqual(4, Got, *ExecError));
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.DelegateRuntimeErrors.BindAndAddRejectNullMissingAndNonUFunction", "[NativeEngine][DelegateRuntimeErrors]")
{
	FBindFixture_DelegateRuntimeErrorsTests_DelegateRuntimeErrors_0 FixtureInstance;
	FixtureInstance.BindAndAddRejectNullMissingAndNonUFunction();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateRuntimeErrors.BindRejectsRuntimeSignatureMismatches", "[NativeEngine][DelegateRuntimeErrors]")
{
	FBindFixture_DelegateRuntimeErrorsTests_DelegateRuntimeErrors_0 FixtureInstance;
	FixtureInstance.BindRejectsRuntimeSignatureMismatches();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateRuntimeErrors.UnboundAndGarbageCollectedDynamicExecuteThrows", "[NativeEngine][DelegateRuntimeErrors]")
{
	FBindFixture_DelegateRuntimeErrorsTests_DelegateRuntimeErrors_0 FixtureInstance;
	FixtureInstance.UnboundAndGarbageCollectedDynamicExecuteThrows();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateRuntimeErrors.InvalidHandleRemoveIsSafeNoOp", "[NativeEngine][DelegateRuntimeErrors]")
{
	FBindFixture_DelegateRuntimeErrorsTests_DelegateRuntimeErrors_0 FixtureInstance;
	FixtureInstance.InvalidHandleRemoveIsSafeNoOp();
}

#endif // WITH_ANGELSCRIPT_TESTS
