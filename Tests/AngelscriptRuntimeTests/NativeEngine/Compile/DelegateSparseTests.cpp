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

#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Class.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

namespace DelegateSparseTests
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

	int32 ReadIntProperty(UObject* Object, const TCHAR* PropertyName)
	{
		if (!Object)
		{
			return INDEX_NONE;
		}
		FIntProperty* Property = FindFProperty<FIntProperty>(Object->GetClass(), PropertyName);
		return Property ? Property->GetPropertyValue_InContainer(Object) : INDEX_NONE;
	}

	bool CallWithActorArg(
		asIScriptEngine* ScriptEngine,
		asIScriptFunction* Method,
		UObject* Receiver,
		AActor* ActorArg,
		FString& OutError)
	{
		asIScriptContext* Context = ScriptEngine->CreateContext();
		if (!Context)
		{
			OutError = TEXT("CreateContext failed");
			return false;
		}
		ON_SCOPE_EXIT { Context->Release(); };
		if (Context->Prepare(Method) < 0)
		{
			OutError = TEXT("Prepare failed");
			return false;
		}
		if (Context->SetObject(Receiver) < 0 || Context->SetArgObject(0, ActorArg) < 0)
		{
			OutError = TEXT("SetObject/SetArgObject failed");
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

	bool CallExpectingExceptionWithActorArg(
		asIScriptEngine* ScriptEngine,
		asIScriptFunction* Method,
		UObject* Receiver,
		AActor* ActorArg,
		FString& OutException)
	{
		asIScriptContext* Context = ScriptEngine->CreateContext();
		if (!Context)
		{
			OutException = TEXT("CreateContext failed");
			return false;
		}
		ON_SCOPE_EXIT { Context->Release(); };
		if (Context->Prepare(Method) < 0
			|| Context->SetObject(Receiver) < 0
			|| Context->SetArgObject(0, ActorArg) < 0)
		{
			OutException = TEXT("Prepare/SetArg failed");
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
}

struct FBindFixture_DelegateSparseTests_DelegateSparse_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void SparseBindDispatchUnbindAndClear()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateSparseTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateSparseTests::WriteAndPreprocess(
			TEXT("DelegateSparse/BindDispatchUnbindClear.as"),
			TEXT("UCLASS()\n")
			TEXT("class UDelegateSparseLifecycleListener : UObject\n")
			TEXT("{\n")
			TEXT("\tUPROPERTY()\n")
			TEXT("\tint32 HitsA = 0;\n")
			TEXT("\tUPROPERTY()\n")
			TEXT("\tint32 HitsB = 0;\n")
			TEXT("\tUFUNCTION()\n")
			TEXT("\tvoid OnBeginOverlapA(AActor OverlappedActor, AActor OtherActor)\n")
			TEXT("\t{\n")
			TEXT("\t\tHitsA += 1;\n")
			TEXT("\t}\n")
			TEXT("\tUFUNCTION()\n")
			TEXT("\tvoid OnBeginOverlapB(AActor OverlappedActor, AActor OtherActor)\n")
			TEXT("\t{\n")
			TEXT("\t\tHitsB += 1;\n")
			TEXT("\t}\n")
			TEXT("\tvoid BindBoth(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(this, FName(\"OnBeginOverlapA\"));\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(this, FName(\"OnBeginOverlapB\"));\n")
			TEXT("\t}\n")
			TEXT("\tvoid UnbindA(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.Unbind(this, FName(\"OnBeginOverlapA\"));\n")
			TEXT("\t}\n")
			TEXT("\tvoid ClearAll(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.Clear();\n")
			TEXT("\t}\n")
			TEXT("}\n"),
			Modules,
			Error), *Error));
		ASSERT_THAT(IsTrue(DelegateSparseTests::Compile(*Engine, Modules, Error), *Error));

		UClass* ListenerClass = DelegateSparseTests::FindDescribedClass(Modules, TEXT("UDelegateSparseLifecycleListener"));
		ASSERT_THAT(IsNotNull(ListenerClass));

		TStrongObjectPtr<UObject> Listener(NewObject<UObject>(GetTransientPackage(), ListenerClass));
		TStrongObjectPtr<AActor> SourceActor(NewObject<AActor>(GetTransientPackage()));
		TStrongObjectPtr<AActor> OtherActor(NewObject<AActor>(GetTransientPackage()));
		ASSERT_THAT(IsFalse(SourceActor->OnActorBeginOverlap.IsBound()));

		asIScriptModule* ScriptModule = Modules[0]->ScriptModule;
		asIScriptFunction* BindBoth = DelegateSparseTests::FindMethod(ScriptModule, "UDelegateSparseLifecycleListener", "BindBoth");
		asIScriptFunction* UnbindA = DelegateSparseTests::FindMethod(ScriptModule, "UDelegateSparseLifecycleListener", "UnbindA");
		asIScriptFunction* ClearAll = DelegateSparseTests::FindMethod(ScriptModule, "UDelegateSparseLifecycleListener", "ClearAll");
		ASSERT_THAT(IsNotNull(BindBoth));
		ASSERT_THAT(IsNotNull(UnbindA));
		ASSERT_THAT(IsNotNull(ClearAll));

		ASSERT_THAT(IsTrue(DelegateSparseTests::CallWithActorArg(Engine->GetScriptEngine(), BindBoth, Listener.Get(), SourceActor.Get(), Error), *Error));
		ASSERT_THAT(IsTrue(SourceActor->OnActorBeginOverlap.IsBound()));

		SourceActor->OnActorBeginOverlap.Broadcast(SourceActor.Get(), OtherActor.Get());
		ASSERT_THAT(AreEqual(1, DelegateSparseTests::ReadIntProperty(Listener.Get(), TEXT("HitsA"))));
		ASSERT_THAT(AreEqual(1, DelegateSparseTests::ReadIntProperty(Listener.Get(), TEXT("HitsB"))));

		ASSERT_THAT(IsTrue(DelegateSparseTests::CallWithActorArg(Engine->GetScriptEngine(), UnbindA, Listener.Get(), SourceActor.Get(), Error), *Error));
		ASSERT_THAT(IsTrue(SourceActor->OnActorBeginOverlap.IsBound()));

		SourceActor->OnActorBeginOverlap.Broadcast(SourceActor.Get(), OtherActor.Get());
		ASSERT_THAT(AreEqual(1, DelegateSparseTests::ReadIntProperty(Listener.Get(), TEXT("HitsA"))));
		ASSERT_THAT(AreEqual(2, DelegateSparseTests::ReadIntProperty(Listener.Get(), TEXT("HitsB"))));

		ASSERT_THAT(IsTrue(DelegateSparseTests::CallWithActorArg(Engine->GetScriptEngine(), ClearAll, Listener.Get(), SourceActor.Get(), Error), *Error));
		ASSERT_THAT(IsFalse(SourceActor->OnActorBeginOverlap.IsBound()));

		SourceActor->OnActorBeginOverlap.Broadcast(SourceActor.Get(), OtherActor.Get());
		ASSERT_THAT(AreEqual(1, DelegateSparseTests::ReadIntProperty(Listener.Get(), TEXT("HitsA"))));
		ASSERT_THAT(AreEqual(2, DelegateSparseTests::ReadIntProperty(Listener.Get(), TEXT("HitsB"))));
	}

	void SparseUnbindObjectRemovesOnlyTarget()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateSparseTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateSparseTests::WriteAndPreprocess(
			TEXT("DelegateSparse/UnbindObjectIsolation.as"),
			TEXT("UCLASS()\n")
			TEXT("class UDelegateSparseUnbindTarget : UObject\n")
			TEXT("{\n")
			TEXT("\tUPROPERTY()\n")
			TEXT("\tint32 Hits = 0;\n")
			TEXT("\tUFUNCTION()\n")
			TEXT("\tvoid OnOverlapPrimary(AActor OverlappedActor, AActor OtherActor)\n")
			TEXT("\t{\n")
			TEXT("\t\tHits += 1;\n")
			TEXT("\t}\n")
			TEXT("\tUFUNCTION()\n")
			TEXT("\tvoid OnOverlapSecondary(AActor OverlappedActor, AActor OtherActor)\n")
			TEXT("\t{\n")
			TEXT("\t\tHits += 10;\n")
			TEXT("\t}\n")
			TEXT("\tvoid BindBoth(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(this, FName(\"OnOverlapPrimary\"));\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(this, FName(\"OnOverlapSecondary\"));\n")
			TEXT("\t}\n")
			TEXT("\tvoid BindPrimary(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(this, FName(\"OnOverlapPrimary\"));\n")
			TEXT("\t}\n")
			TEXT("\tvoid UnbindSelf(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.UnbindObject(this);\n")
			TEXT("\t}\n")
			TEXT("}\n"),
			Modules,
			Error), *Error));
		ASSERT_THAT(IsTrue(DelegateSparseTests::Compile(*Engine, Modules, Error), *Error));

		UClass* ListenerClass = DelegateSparseTests::FindDescribedClass(Modules, TEXT("UDelegateSparseUnbindTarget"));
		ASSERT_THAT(IsNotNull(ListenerClass));

		TStrongObjectPtr<UObject> ListenerA(NewObject<UObject>(GetTransientPackage(), ListenerClass));
		TStrongObjectPtr<UObject> ListenerB(NewObject<UObject>(GetTransientPackage(), ListenerClass));
		TStrongObjectPtr<AActor> SourceActor(NewObject<AActor>(GetTransientPackage()));
		TStrongObjectPtr<AActor> OtherActor(NewObject<AActor>(GetTransientPackage()));

		asIScriptModule* ScriptModule = Modules[0]->ScriptModule;
		asIScriptFunction* BindBoth = DelegateSparseTests::FindMethod(ScriptModule, "UDelegateSparseUnbindTarget", "BindBoth");
		asIScriptFunction* BindPrimary = DelegateSparseTests::FindMethod(ScriptModule, "UDelegateSparseUnbindTarget", "BindPrimary");
		asIScriptFunction* UnbindSelf = DelegateSparseTests::FindMethod(ScriptModule, "UDelegateSparseUnbindTarget", "UnbindSelf");
		ASSERT_THAT(IsNotNull(BindBoth));
		ASSERT_THAT(IsNotNull(BindPrimary));
		ASSERT_THAT(IsNotNull(UnbindSelf));

		ASSERT_THAT(IsTrue(DelegateSparseTests::CallWithActorArg(Engine->GetScriptEngine(), BindBoth, ListenerA.Get(), SourceActor.Get(), Error), *Error));
		ASSERT_THAT(IsTrue(DelegateSparseTests::CallWithActorArg(Engine->GetScriptEngine(), BindPrimary, ListenerB.Get(), SourceActor.Get(), Error), *Error));
		ASSERT_THAT(IsTrue(SourceActor->OnActorBeginOverlap.IsBound()));

		// UnbindObject must remove all sparse bindings for ListenerA while preserving ListenerB
		ASSERT_THAT(IsTrue(DelegateSparseTests::CallWithActorArg(Engine->GetScriptEngine(), UnbindSelf, ListenerA.Get(), SourceActor.Get(), Error), *Error));
		ASSERT_THAT(IsTrue(SourceActor->OnActorBeginOverlap.IsBound()));

		SourceActor->OnActorBeginOverlap.Broadcast(SourceActor.Get(), OtherActor.Get());
		ASSERT_THAT(AreEqual(0, DelegateSparseTests::ReadIntProperty(ListenerA.Get(), TEXT("Hits"))));
		ASSERT_THAT(AreEqual(1, DelegateSparseTests::ReadIntProperty(ListenerB.Get(), TEXT("Hits"))));

		ASSERT_THAT(IsTrue(DelegateSparseTests::CallWithActorArg(Engine->GetScriptEngine(), UnbindSelf, ListenerB.Get(), SourceActor.Get(), Error), *Error));
		ASSERT_THAT(IsFalse(SourceActor->OnActorBeginOverlap.IsBound()));
	}

	void SparseNegativeErrorPaths()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateSparseTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateSparseTests::WriteAndPreprocess(
			TEXT("DelegateSparse/NegativeErrorPaths.as"),
			TEXT("UCLASS()\n")
			TEXT("class UDelegateSparseErrorProbe : UObject\n")
			TEXT("{\n")
			TEXT("\tvoid PlainNonUFunction(AActor OverlappedActor, AActor OtherActor) {}\n")
			TEXT("\tUFUNCTION()\n")
			TEXT("\tvoid WrongSignature(int32 Value) {}\n")
			TEXT("\tvoid BindNull(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(nullptr, FName(\"WrongSignature\"));\n")
			TEXT("\t}\n")
			TEXT("\tvoid BindMissing(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(this, FName(\"DoesNotExist\"));\n")
			TEXT("\t}\n")
			TEXT("\tvoid BindNonUFunction(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(this, FName(\"PlainNonUFunction\"));\n")
			TEXT("\t}\n")
			TEXT("\tvoid BindWrongSignature(AActor Source)\n")
			TEXT("\t{\n")
			TEXT("\t\tSource.OnActorBeginOverlap.AddUFunction(this, FName(\"WrongSignature\"));\n")
			TEXT("\t}\n")
			TEXT("}\n"),
			Modules,
			Error), *Error));
		ASSERT_THAT(IsTrue(DelegateSparseTests::Compile(*Engine, Modules, Error), *Error));

		UClass* ProbeClass = DelegateSparseTests::FindDescribedClass(Modules, TEXT("UDelegateSparseErrorProbe"));
		ASSERT_THAT(IsNotNull(ProbeClass));

		TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), ProbeClass));
		TStrongObjectPtr<AActor> SourceActor(NewObject<AActor>(GetTransientPackage()));
		asIScriptModule* ScriptModule = Modules[0]->ScriptModule;

		struct FSparseErrorCase
		{
			const char* MethodName;
			const TCHAR* ExpectedSubstring;
		};

		static const FSparseErrorCase Cases[] =
		{
			{ "BindNull", TEXT("Null object") },
			{ "BindMissing", TEXT("Could not find function") },
			{ "BindNonUFunction", TEXT("Could not find function") },
			{ "BindWrongSignature", TEXT("not compatible") },
		};

		for (const FSparseErrorCase& Case : Cases)
		{
			asIScriptFunction* Method = DelegateSparseTests::FindMethod(ScriptModule, "UDelegateSparseErrorProbe", Case.MethodName);
			ASSERT_THAT(IsNotNull(Method));

			FString ExceptionText;
			ASSERT_THAT(IsTrue(
				DelegateSparseTests::CallExpectingExceptionWithActorArg(
					Engine->GetScriptEngine(),
					Method,
					Probe.Get(),
					SourceActor.Get(),
					ExceptionText),
				*ExceptionText));
			ASSERT_THAT(IsTrue(ExceptionText.Contains(Case.ExpectedSubstring), *ExceptionText));
		}

		ASSERT_THAT(IsFalse(SourceActor->OnActorBeginOverlap.IsBound()));
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.DelegateSparse.SparseBindDispatchUnbindAndClear", "[NativeEngine][DelegateSparse]")
{
	FBindFixture_DelegateSparseTests_DelegateSparse_0 FixtureInstance;
	FixtureInstance.SparseBindDispatchUnbindAndClear();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateSparse.SparseUnbindObjectRemovesOnlyTarget", "[NativeEngine][DelegateSparse]")
{
	FBindFixture_DelegateSparseTests_DelegateSparse_0 FixtureInstance;
	FixtureInstance.SparseUnbindObjectRemovesOnlyTarget();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateSparse.SparseNegativeErrorPaths", "[NativeEngine][DelegateSparse]")
{
	FBindFixture_DelegateSparseTests_DelegateSparse_0 FixtureInstance;
	FixtureInstance.SparseNegativeErrorPaths();
}

#endif // WITH_ANGELSCRIPT_TESTS
