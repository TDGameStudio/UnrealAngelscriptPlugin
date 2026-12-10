#include "Framework/RuntimeCompilationTestOwner.h"
#include "BindTestHarness.h"
#include "AngelscriptEngine.h"
#include "NativeEngine/Compile/DelegateNativeFixtures.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"

#include "Misc/ScopeExit.h"
#include "UObject/Class.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

#if WITH_ANGELSCRIPT_TESTS

struct FBindFixture_DelegateNativeInteropTests_DelegateNativeInterop_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void NativeRetainedCallback()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateNativeFixtures::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TSharedPtr<FAngelscriptModuleDesc> Module;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateNativeFixtures::Compile(*Engine, TEXT("Retain"),
			TEXT("int AddOffset(int Value, int Offset) { return Value + Offset; }\n"),
			Module, Error), *Error));
		asIScriptFunction* AddOffset = DelegateNativeFixtures::FindGlobal(Engine->GetScriptEngine(), "AddOffset");
		ASSERT_THAT(IsNotNull(AddOffset, TEXT("AddOffset")));

		TDelegate<int32(int32)> Native;
		FString BindError;
		ASSERT_THAT(IsTrue(DelegateNativeFixtures::BindIntTransform(Native, Engine->GetScriptEngine(), AddOffset, 40, BindError), *BindError));
		ASSERT_THAT(IsTrue(Native.IsBound(), TEXT("native unbound")));
		ASSERT_THAT(AreEqual(42, Native.Execute(2)));
	}

	void SignatureMismatch()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateNativeFixtures::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TSharedPtr<FAngelscriptModuleDesc> Module;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateNativeFixtures::Compile(*Engine, TEXT("Mismatch"),
			TEXT("void Wrong(int Value) {}\n"),
			Module, Error), *Error));
		asIScriptFunction* Wrong = DelegateNativeFixtures::FindGlobal(Engine->GetScriptEngine(), "Wrong");
		ASSERT_THAT(IsNotNull(Wrong, TEXT("Wrong")));

		TDelegate<int32(int32)> Native;
		FString BindError;
		ASSERT_THAT(IsFalse(DelegateNativeFixtures::BindIntTransform(Native, Engine->GetScriptEngine(), Wrong, 40, BindError), TEXT("mismatch accepted")));
		ASSERT_THAT(IsFalse(Native.IsBound(), TEXT("native bound after mismatch")));
		ASSERT_THAT(IsTrue(BindError.Contains(TEXT("signature-mismatch")), *BindError));
	}

	void NativeMulticastRemove()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateNativeFixtures::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TSharedPtr<FAngelscriptModuleDesc> Module;
		FString Error;
		FDelegateNativeOwner Owner;
		ASSERT_THAT(IsTrue(DelegateNativeFixtures::Compile(*Engine, TEXT("Multicast"),
			TEXT("void Listen(int Value) {}\n"),
			Module, Error), *Error));
		asIScriptFunction* Listen = DelegateNativeFixtures::FindGlobal(Engine->GetScriptEngine(), "Listen");
		ASSERT_THAT(IsNotNull(Listen, TEXT("Listen")));

		FDelegateHandle Handle;
		FString BindError;
		ASSERT_THAT(IsTrue(DelegateNativeFixtures::AddIntListener(
			Owner.Event, Engine->GetScriptEngine(), Listen, Handle, BindError, &Owner.Hits), *BindError));
		ASSERT_THAT(IsTrue(Handle.IsValid(), TEXT("handle")));

		Owner.Event.Broadcast(42);
		ASSERT_THAT(AreEqual(42, Owner.Hits, TEXT("first broadcast")));

		Owner.Event.Remove(Handle);
		Owner.Hits = 0;
		Owner.Event.Broadcast(99);
		ASSERT_THAT(AreEqual(0, Owner.Hits, TEXT("removed subscriber still observed")));
	}

	void NativeDelegateBindingsAcrossIndependentEngines()
	{
		auto VerifyInEngine = [&](const TCHAR* Token, const TCHAR* ClassName)
		{
			FString Diagnostic;
			FAngelscriptRuntimeTestOwner Engine = DelegateNativeFixtures::MakeHostEngine(Diagnostic);
			ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
			FAngelscriptEngineScope Scope(*Engine);

			const FString Code =
				TEXT("int VerifyNativeDelegates(UObject Target)\n")
				TEXT("{\n")
				TEXT("    FWidgetAnimationDynamicEvent Single(Target, FName(\"K2_DestroyActor\"));\n")
				TEXT("    if (!Single.IsBound()) return 1;\n")
				TEXT("    Single.Clear();\n")
				TEXT("    if (Single.IsBound()) return 2;\n")
				TEXT("    Single.BindUFunction(Target, FName(\"K2_DestroyActor\"));\n")
				TEXT("    if (!Single.IsBound()) return 3;\n")
				TEXT("    FOnButtonClickedEvent Multi;\n")
				TEXT("    Multi.AddUFunction(Target, FName(\"K2_DestroyActor\"));\n")
				TEXT("    if (!Multi.IsBound()) return 4;\n")
				TEXT("    Multi.Unbind(Target, FName(\"K2_DestroyActor\"));\n")
				TEXT("    if (Multi.IsBound()) return 5;\n")
				TEXT("    Multi.AddUFunction(Target, FName(\"K2_DestroyActor\"));\n")
				TEXT("    Multi.UnbindObject(Target);\n")
				TEXT("    if (Multi.IsBound()) return 6;\n")
				TEXT("    return 42;\n")
				TEXT("}\n");

			TSharedPtr<FAngelscriptModuleDesc> Module;
			FString Error;
			ASSERT_THAT(IsTrue(DelegateNativeFixtures::Compile(*Engine, Token, Code, Module, Error), *Error));

			TStrongObjectPtr<AActor> Target(NewObject<AActor>(GetTransientPackage()));
			ASSERT_THAT(IsNotNull(Target.Get(), TEXT("Target")));

			asIScriptFunction* VerifyFunc = DelegateNativeFixtures::FindGlobal(Engine->GetScriptEngine(), "VerifyNativeDelegates");
			ASSERT_THAT(IsNotNull(VerifyFunc, TEXT("VerifyNativeDelegates")));

			asIScriptContext* Context = Engine->GetScriptEngine()->CreateContext();
			ASSERT_THAT(IsNotNull(Context, TEXT("CreateContext")));
			ON_SCOPE_EXIT { Context->Release(); };
			ASSERT_THAT(IsTrue(Context->Prepare(VerifyFunc) >= 0, TEXT("Prepare")));
			ASSERT_THAT(IsTrue(Context->SetArgObject(0, Target.Get()) >= 0, TEXT("SetArgObject")));
			const int Executed = Context->Execute();
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Executed,
				*FString::Printf(TEXT("execute=%d exception=%s"), Executed, UTF8_TO_TCHAR(Context->GetExceptionString()))));
			ASSERT_THAT(AreEqual(42, static_cast<int32>(Context->GetReturnDWord()), TEXT("VerifyNativeDelegates result")));
		};

		VerifyInEngine(TEXT("MultiEngineA"), TEXT("UNativeDelegateTargetA"));
		VerifyInEngine(TEXT("MultiEngineB"), TEXT("UNativeDelegateTargetB"));
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.DelegateNativeInterop.NativeRetainedCallback", "[NativeEngine][DelegateNativeInterop]")
{
	FBindFixture_DelegateNativeInteropTests_DelegateNativeInterop_0 FixtureInstance;
	FixtureInstance.NativeRetainedCallback();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateNativeInterop.SignatureMismatch", "[NativeEngine][DelegateNativeInterop]")
{
	FBindFixture_DelegateNativeInteropTests_DelegateNativeInterop_0 FixtureInstance;
	FixtureInstance.SignatureMismatch();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateNativeInterop.NativeMulticastRemove", "[NativeEngine][DelegateNativeInterop]")
{
	FBindFixture_DelegateNativeInteropTests_DelegateNativeInterop_0 FixtureInstance;
	FixtureInstance.NativeMulticastRemove();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateNativeInterop.NativeDelegateBindingsAcrossIndependentEngines", "[NativeEngine][DelegateNativeInterop]")
{
	FBindFixture_DelegateNativeInteropTests_DelegateNativeInterop_0 FixtureInstance;
	FixtureInstance.NativeDelegateBindingsAcrossIndependentEngines();
}


#endif
