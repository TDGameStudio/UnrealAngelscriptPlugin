#include "Framework/RuntimeCompilationTestOwner.h"
#include "BindTestHarness.h"
#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "Binds/Bind_Delegates.h"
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
#include "UObject/Class.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/GarbageCollection.h"

#if WITH_ANGELSCRIPT_TESTS

namespace DelegatePropertyTests
{
	FAngelscriptRuntimeTestOwner MakeHostEngine(FString& OutDiagnostic)
	{
		return FAngelscriptRuntimeTestOwner::Create(OutDiagnostic);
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

	asIScriptFunction* FindOwnerMethod(
		asIScriptModule* ScriptModule,
		const char* PrefixedName,
		const char* BareName,
		const char* MethodName)
	{
		asIScriptFunction* Found = FindMethod(ScriptModule, PrefixedName, MethodName);
		return Found ? Found : FindMethod(ScriptModule, BareName, MethodName);
	}

	bool CallScriptMethod(
		asIScriptEngine* ScriptEngine,
		asIScriptFunction* Method,
		UObject* Object,
		FString& OutError)
	{
		if (!ScriptEngine || !Method || !Object)
		{
			OutError = TEXT("missing script call");
			return false;
		}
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
		if (Context->SetObject(Object) < 0)
		{
			OutError = TEXT("SetObject failed");
			return false;
		}
		const int Executed = Context->Execute();
		const char* Exception = Context->GetExceptionString();
		OutError = FString::Printf(
			TEXT("execute=%d exception=%s"),
			Executed,
			Exception ? UTF8_TO_TCHAR(Exception) : TEXT("none"));
		if (Executed != asEXECUTION_FINISHED)
		{
			return false;
		}
		OutError.Reset();
		return true;
	}

	int32 ReadIntProperty(UObject* Object, const TCHAR* Name)
	{
		if (!Object)
		{
			return 0;
		}
		if (const FIntProperty* Property = FindFProperty<FIntProperty>(Object->GetClass(), Name))
		{
			return Property->GetPropertyValue_InContainer(Object);
		}
		return 0;
	}

	bool WriteIntProperty(UObject* Object, const TCHAR* Name, int32 Value, FString& OutError)
	{
		if (!Object)
		{
			OutError = TEXT("missing object");
			return false;
		}
		FIntProperty* Property = FindFProperty<FIntProperty>(Object->GetClass(), Name);
		if (!Property)
		{
			OutError = FString::Printf(TEXT("missing int %s"), Name);
			return false;
		}
		Property->SetPropertyValue_InContainer(Object, Value);
		OutError.Reset();
		return true;
	}

	bool WriteListenerTarget(
		UObject* Owner,
		UClass* OwnerClass,
		UObject* Listener,
		FString& OutError)
	{
		FObjectProperty* TargetProp = FindFProperty<FObjectProperty>(OwnerClass, TEXT("Target"));
		if (!TargetProp)
		{
			OutError = TEXT("missing Target");
			return false;
		}
		TargetProp->SetObjectPropertyValue_InContainer(Owner, Listener);
		FNameProperty* NameProp = FindFProperty<FNameProperty>(OwnerClass, TEXT("FunctionName"));
		if (!NameProp)
		{
			OutError = TEXT("missing FunctionName");
			return false;
		}
		NameProp->SetPropertyValue_InContainer(Owner, FName(TEXT("OnHealth")));
		OutError.Reset();
		return true;
	}

	FName ReadNameProperty(UObject* Object, const TCHAR* Name)
	{
		if (!Object)
		{
			return NAME_None;
		}
		if (const FNameProperty* Property = FindFProperty<FNameProperty>(Object->GetClass(), Name))
		{
			return Property->GetPropertyValue_InContainer(Object);
		}
		return NAME_None;
	}

	bool WriteFunctionName(UObject* Owner, UClass* OwnerClass, const TCHAR* FunctionName, FString& OutError)
	{
		FNameProperty* NameProp = FindFProperty<FNameProperty>(OwnerClass, TEXT("FunctionName"));
		if (!NameProp)
		{
			OutError = TEXT("missing FunctionName");
			return false;
		}
		NameProp->SetPropertyValue_InContainer(Owner, FName(FunctionName));
		OutError.Reset();
		return true;
	}

	FString MakeHealthScript(const TCHAR* DelegateName, const TCHAR* ListenerName, const TCHAR* OwnerName)
	{
		return FString::Printf(
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(%s, int, Current, int, Max);\n")
			TEXT("UCLASS()\n")
			TEXT("class %s : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Current;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Max;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void OnHealth(int NewCurrent, int NewMax)\n")
			TEXT("    {\n")
			TEXT("        Current = NewCurrent;\n")
			TEXT("        Max = NewMax;\n")
			TEXT("    }\n")
			TEXT("}\n")
			TEXT("UCLASS()\n")
			TEXT("class %s : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    %s Ev;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    %s@ Target;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    void Bind()\n")
			TEXT("    {\n")
			TEXT("        Ev.AddDynamic(Target, FunctionName);\n")
			TEXT("    }\n")
			TEXT("    void Fire()\n")
			TEXT("    {\n")
			TEXT("        Ev.Broadcast(100, 75);\n")
			TEXT("    }\n")
			TEXT("    void BindAndFire()\n")
			TEXT("    {\n")
			TEXT("        Bind();\n")
			TEXT("        Fire();\n")
			TEXT("    }\n")
			TEXT("}\n"),
			DelegateName,
			ListenerName,
			OwnerName,
			DelegateName,
			ListenerName);
	}
}

struct FBindFixture_DelegatePropertyTests_DelegateProperty_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void ReflectedDynamicStorageMatchesNativeLayout()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/NativeStorageLayout.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNativeStorageEvent);\n")
			TEXT("DECLARE_DYNAMIC_DELEGATE(FNativeStorageCallback);\n")
			TEXT("UCLASS()\nclass UDelegateNativeStorageOwner : UObject {\n")
			TEXT(" UPROPERTY() FNativeStorageEvent Event;\n")
			TEXT(" UPROPERTY() FNativeStorageCallback Callback;\n")
			TEXT(" UPROPERTY() int Sentinel = 19;\n}\n"), Modules, Error), *Error));
		const bool bCompiled = DelegatePropertyTests::Compile(*Engine, Modules, Error);
        ASSERT_THAT(IsTrue(bCompiled, *Error));
		UClass* Class = DelegatePropertyTests::FindDescribedClass(Modules, TEXT("UDelegateNativeStorageOwner"));
		ASSERT_THAT(IsNotNull(Class));
		auto* EventProperty = FindFProperty<FMulticastInlineDelegateProperty>(Class, TEXT("Event"));
		auto* CallbackProperty = FindFProperty<FDelegateProperty>(Class, TEXT("Callback"));
		ASSERT_THAT(IsNotNull(EventProperty));
		ASSERT_THAT(IsNotNull(CallbackProperty));
		asITypeInfo* EventType = Modules[0]->ScriptModule->GetTypeInfoByName("FNativeStorageEvent");
		asITypeInfo* CallbackType = Modules[0]->ScriptModule->GetTypeInfoByName("FNativeStorageCallback");
		ASSERT_THAT(IsNotNull(EventType));
		ASSERT_THAT(IsNotNull(CallbackType));
		TestRunner->AddInfo(FString::Printf(TEXT("DynamicDelegateStorage MulticastSDK=%d MulticastUE=%d SingleSDK=%d SingleUE=%d"),
			int32(EventType->GetSize()), EventProperty->GetSize(), int32(CallbackType->GetSize()), CallbackProperty->GetSize()));
		ASSERT_THAT(AreEqual(int32(sizeof(FMulticastScriptDelegate)), int32(EventType->GetSize()),
			TEXT("An inline multicast property must own native-compatible storage")));
		ASSERT_THAT(AreEqual(int32(sizeof(FScriptDelegate)), int32(CallbackType->GetSize()),
			TEXT("An inline single-cast property must own native-compatible storage")));
		ASSERT_THAT(AreEqual(EventProperty->GetSize(), int32(EventType->GetSize())));
		ASSERT_THAT(AreEqual(CallbackProperty->GetSize(), int32(CallbackType->GetSize())));
        auto* Sentinel = FindFProperty<FIntProperty>(Class, TEXT("Sentinel"));
        ASSERT_THAT(IsNotNull(Sentinel));
        TestRunner->AddInfo(FString::Printf(TEXT("DynamicDelegateExtents Event=%d+%d Callback=%d+%d Sentinel=%d Class=%d"),
            EventProperty->GetOffset_ForUFunction(), EventProperty->GetSize(),
            CallbackProperty->GetOffset_ForUFunction(), CallbackProperty->GetSize(),
            Sentinel->GetOffset_ForUFunction(), Class->GetPropertiesSize()));
        ASSERT_THAT(IsTrue(CallbackProperty->GetOffset_ForUFunction() >= EventProperty->GetOffset_ForUFunction() + EventProperty->GetSize(),
            TEXT("native delegate members must not overlap")));
        ASSERT_THAT(IsTrue(Sentinel->GetOffset_ForUFunction() >= CallbackProperty->GetOffset_ForUFunction() + CallbackProperty->GetSize(),
            TEXT("the following member must be outside the native delegate value")));
        ASSERT_THAT(IsTrue(Class->GetPropertiesSize() >= Sentinel->GetOffset_ForUFunction() + Sentinel->GetSize()));
	}

    void NativeInlineCopyAndGarbageCollection()
    {
        FString Diagnostic;
        FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
        ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
        FAngelscriptEngineScope Scope(*Engine);
        TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
        FString Error;
        ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
            TEXT("DelegateProperty/NativeInlineCopyAndGarbageCollection.as"),
            DelegatePropertyTests::MakeHealthScript(TEXT("FNativeCopyHealth"),
                TEXT("UDelegateNativeCopyListener"), TEXT("UDelegateNativeCopyOwner")), Modules, Error), *Error));
        const bool bCompiled = DelegatePropertyTests::Compile(*Engine, Modules, Error);
        ASSERT_THAT(IsTrue(bCompiled, *Error));
        UClass* ListenerClass = DelegatePropertyTests::FindDescribedClass(Modules, TEXT("UDelegateNativeCopyListener"));
        UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(Modules, TEXT("UDelegateNativeCopyOwner"));
        ASSERT_THAT(IsNotNull(ListenerClass));
        ASSERT_THAT(IsNotNull(OwnerClass));
        TStrongObjectPtr<UObject> Listener(NewObject<UObject>(GetTransientPackage(), ListenerClass));
        TStrongObjectPtr<UObject> Owner(NewObject<UObject>(GetTransientPackage(), OwnerClass));
        ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteListenerTarget(Owner.Get(), OwnerClass, Listener.Get(), Error), *Error));
        auto* Event = FindFProperty<FMulticastInlineDelegateProperty>(OwnerClass, TEXT("Ev"));
        ASSERT_THAT(IsNotNull(Event));
        auto* Bind = DelegatePropertyTests::FindOwnerMethod(Modules[0]->ScriptModule,
            "UDelegateNativeCopyOwner", "DelegateNativeCopyOwner", "Bind");
        ASSERT_THAT(IsNotNull(Bind));
        ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(Engine->GetScriptEngine(), Bind, Owner.Get(), Error), *Error));
        auto* Inline = Event->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Owner.Get());
        ASSERT_THAT(IsTrue(Inline->IsBound(), TEXT("script binding produces a real native inline value")));
        FMulticastScriptDelegate Copy;
        Event->CopyCompleteValue(&Copy, Inline);
        Inline->Clear();
        ASSERT_THAT(IsTrue(Copy.IsBound(), TEXT("native copy owns an independent invocation list")));
        CollectGarbage(RF_NoFlags);
        struct FHealthParameters { int32 Current; int32 Max; } Parameters{37, 63};
        Copy.ProcessDelegate<UObject>(&Parameters);
        ASSERT_THAT(AreEqual(37, DelegatePropertyTests::ReadIntProperty(Listener.Get(), TEXT("Current"))));
        ASSERT_THAT(AreEqual(63, DelegatePropertyTests::ReadIntProperty(Listener.Get(), TEXT("Max"))));
        Event->CopyCompleteValue(Inline, &Copy);
        Copy.Clear();
        Parameters = {18, 29};
        Inline->ProcessDelegate<UObject>(&Parameters);
        ASSERT_THAT(AreEqual(18, DelegatePropertyTests::ReadIntProperty(Listener.Get(), TEXT("Current"))));
        ASSERT_THAT(AreEqual(29, DelegatePropertyTests::ReadIntProperty(Listener.Get(), TEXT("Max"))));
        TWeakObjectPtr<UObject> WeakOwner = Owner.Get();
        TWeakObjectPtr<UObject> WeakListener = Listener.Get();
        Owner.Reset(); Listener.Reset();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(WeakOwner.IsValid(), TEXT("UE can destroy the inline delegate property")));
        ASSERT_THAT(IsFalse(WeakListener.IsValid(), TEXT("native delegate bindings keep a weak target")));
    }

    void NativeDynamicArgumentsReturnsAndReferences()
    {
        FString Diagnostic;
        FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
        ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
        FAngelscriptEngineScope Scope(*Engine);
        TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
        FString Error;
        ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
            TEXT("DelegateProperty/NativeDynamicArgumentsReturnsAndReferences.as"),
            TEXT("DECLARE_DYNAMIC_DELEGATE_OneParam(FNativeArgumentCallback, int, Value);\nDECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNativeArgumentEvent, int, Value);\nUCLASS()\nclass UDelegateNativeArgumentOwner : UObject {\n UPROPERTY() FNativeArgumentCallback Callback;\n UPROPERTY() UDelegateNativeArgumentOwner@ Target;\n UPROPERTY() FName FunctionName;\n UPROPERTY() int Result;\n UFUNCTION() void Record(int Value) { Result += Value; }\n void Bind() { Callback.BindUFunction(Target, FunctionName); }\n UFUNCTION() void InvokeSingleCopy(FNativeArgumentCallback Value) { Value.ExecuteIfBound(7); Value.Clear(); }\n UFUNCTION() void InvokeMultiCopy(FNativeArgumentEvent Value) { Value.Broadcast(11); Value.Clear(); }\n UFUNCTION() FNativeArgumentCallback ReturnCallback() { return Callback; }\n UFUNCTION() void ClearReference(FNativeArgumentCallback& Value) { Value.Clear(); }\n UFUNCTION() void RebindReference(FNativeArgumentCallback& Value) { Value.BindUFunction(Target, FunctionName); }\n void ClearFieldByReference() { ClearReference(Callback); }\n void RebindFieldByReference() { RebindReference(Callback); }\n}\n"), Modules, Error), *Error));
        const bool bCompiled = DelegatePropertyTests::Compile(*Engine, Modules, Error);
        ASSERT_THAT(IsTrue(bCompiled, *Error));
        UClass* Class = DelegatePropertyTests::FindDescribedClass(Modules, TEXT("UDelegateNativeArgumentOwner"));
        ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Owner(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteListenerTarget(Owner.Get(), Class, Owner.Get(), Error), *Error));
        auto* Name = FindFProperty<FNameProperty>(Class, TEXT("FunctionName"));
        ASSERT_THAT(IsNotNull(Name));
        Name->SetPropertyValue_InContainer(Owner.Get(), FName(TEXT("Record")));
        auto ScriptCall = [&](const char* Method) -> bool
        {
            auto* Function = DelegatePropertyTests::FindOwnerMethod(Modules[0]->ScriptModule,
                "UDelegateNativeArgumentOwner", "DelegateNativeArgumentOwner", Method);
            return Function && DelegatePropertyTests::CallScriptMethod(Engine->GetScriptEngine(), Function, Owner.Get(), Error);
        };
        ASSERT_THAT(IsTrue(ScriptCall("Bind"), *Error));
        UFunction* SingleFunction = Owner->FindFunction(FName(TEXT("InvokeSingleCopy")));
        UFunction* MultiFunction = Owner->FindFunction(FName(TEXT("InvokeMultiCopy")));
        UFunction* ReturnFunction = Owner->FindFunction(FName(TEXT("ReturnCallback")));
        UFunction* ClearFunction = Owner->FindFunction(FName(TEXT("ClearReference")));
        UFunction* RebindFunction = Owner->FindFunction(FName(TEXT("RebindReference")));
        ASSERT_THAT(IsNotNull(SingleFunction)); ASSERT_THAT(IsNotNull(MultiFunction));
        ASSERT_THAT(IsNotNull(ReturnFunction)); ASSERT_THAT(IsNotNull(ClearFunction)); ASSERT_THAT(IsNotNull(RebindFunction));
        struct FSingleParameters { FScriptDelegate Value; } Single;
        Single.Value.BindUFunction(Owner.Get(), FName(TEXT("Record")));
        Owner->ProcessEvent(SingleFunction, &Single);
        ASSERT_THAT(AreEqual(7, DelegatePropertyTests::ReadIntProperty(Owner.Get(), TEXT("Result"))));
        ASSERT_THAT(IsTrue(Single.Value.IsBound(), TEXT("clearing a script value parameter does not mutate its native input")));
        struct FMultiParameters { FMulticastScriptDelegate Value; } Multi;
        Multi.Value.Add(Single.Value);
        Owner->ProcessEvent(MultiFunction, &Multi);
        ASSERT_THAT(AreEqual(18, DelegatePropertyTests::ReadIntProperty(Owner.Get(), TEXT("Result"))));
        ASSERT_THAT(IsTrue(Multi.Value.IsBound(), TEXT("a multicast value parameter owns a separate native invocation list")));
        FSingleParameters Returned;
        Owner->ProcessEvent(ReturnFunction, &Returned);
        ASSERT_THAT(IsTrue(Returned.Value.IsBound(), TEXT("the native caller receives an actual delegate value")));
        struct FValueParameters { int32 Value = 7; } Invocation;
        Returned.Value.ProcessDelegate<UObject>(&Invocation);
        ASSERT_THAT(AreEqual(25, DelegatePropertyTests::ReadIntProperty(Owner.Get(), TEXT("Result"))));
        Owner->ProcessEvent(ClearFunction, &Single);
        ASSERT_THAT(IsFalse(Single.Value.IsBound(), TEXT("script reference changes are copied to the native caller")));
        Owner->ProcessEvent(RebindFunction, &Single);
        ASSERT_THAT(IsTrue(Single.Value.IsBound(), TEXT("a script reference can bind a native caller's delegate")));
        auto* Callback = FindFProperty<FDelegateProperty>(Class, TEXT("Callback"));
        ASSERT_THAT(IsNotNull(Callback));
        ASSERT_THAT(IsTrue(ScriptCall("ClearFieldByReference"), *Error));
        ASSERT_THAT(IsFalse(Callback->ContainerPtrToValuePtr<FScriptDelegate>(Owner.Get())->IsBound()));
        ASSERT_THAT(IsTrue(ScriptCall("RebindFieldByReference"), *Error));
        ASSERT_THAT(IsTrue(Callback->ContainerPtrToValuePtr<FScriptDelegate>(Owner.Get())->IsBound()));
    }

	void DynamicMulticastPropertyFires()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		ASSERT_THAT(IsNotNull(Engine->GetPackageInstance(), TEXT("package")));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/DynamicMulticastPropertyFires.as"),
			DelegatePropertyTests::MakeHealthScript(
				TEXT("FOnPropertyHealth"),
				TEXT("UDelegatePropertyHealthListener"),
				TEXT("UDelegatePropertyHealthOwner")),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* ListenerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyHealthListener"));
		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyHealthOwner"));
		ASSERT_THAT(IsNotNull(ListenerClass, TEXT("listener class")));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));

		FMulticastInlineDelegateProperty* EvProp = FindFProperty<FMulticastInlineDelegateProperty>(OwnerClass, TEXT("Ev"));
		ASSERT_THAT(IsNotNull(EvProp, TEXT("Ev should be FMulticastInlineDelegateProperty")));
		ASSERT_THAT(IsNotNull(EvProp->SignatureFunction, TEXT("Ev signature")));
		ASSERT_THAT(IsTrue(
			EvProp->SignatureFunction->GetName().Contains(TEXT("FOnPropertyHealth")),
			*EvProp->SignatureFunction->GetName()));

		UObject* Listener = NewObject<UObject>(GetTransientPackage(), ListenerClass);
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Listener, TEXT("listener")));
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteListenerTarget(Owner, OwnerClass, Listener, Error), *Error));

		asIScriptFunction* BindAndFire = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyHealthOwner",
			"DelegatePropertyHealthOwner",
			"BindAndFire");
		ASSERT_THAT(IsNotNull(BindAndFire, TEXT("BindAndFire")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), BindAndFire, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(100, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("Current")));
		ASSERT_THAT(AreEqual(75, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Max")), TEXT("Max")));
	}

	void NativeProcessUsingPublishedSignature()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/NativeProcessUsingPublishedSignature.as"),
			DelegatePropertyTests::MakeHealthScript(
				TEXT("FOnPropertyNativeSig"),
				TEXT("UDelegatePropertyNativeSigListener"),
				TEXT("UDelegatePropertyNativeSigOwner")),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* ListenerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyNativeSigListener"));
		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyNativeSigOwner"));
		ASSERT_THAT(IsNotNull(ListenerClass, TEXT("listener class")));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));

		FMulticastInlineDelegateProperty* EvProp = FindFProperty<FMulticastInlineDelegateProperty>(OwnerClass, TEXT("Ev"));
		ASSERT_THAT(IsNotNull(EvProp, TEXT("Ev property")));
		ASSERT_THAT(IsNotNull(EvProp->SignatureFunction, TEXT("published signature")));
		ASSERT_THAT(IsTrue(
			EvProp->SignatureFunction->HasAnyFunctionFlags(FUNC_Delegate | FUNC_MulticastDelegate),
			TEXT("signature flags")));

		UObject* Listener = NewObject<UObject>(GetTransientPackage(), ListenerClass);
		ASSERT_THAT(IsNotNull(Listener, TEXT("listener")));
		ASSERT_THAT(IsNotNull(Listener->FindFunction(FName(TEXT("OnHealth"))), TEXT("listener OnHealth")));

		FScriptDelegate One;
		One.BindUFunction(Listener, FName(TEXT("OnHealth")));
		ASSERT_THAT(IsTrue(One.IsBound(), TEXT("native BindUFunction")));
		FMulticastScriptDelegate Multi;
		Multi.Add(One);
		struct FOnHealthParams
		{
			int32 Current = 0;
			int32 Max = 0;
		};
		FOnHealthParams Params;
		Params.Current = 100;
		Params.Max = 75;
		Multi.ProcessDelegate<UObject>(&Params);
		ASSERT_THAT(AreEqual(100, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("native ProcessDelegate Current")));
		ASSERT_THAT(AreEqual(75, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Max")), TEXT("native ProcessDelegate Max")));
	}

	void DynamicSingleCastPropertyExecute()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/DynamicSingleCastPropertyExecute.as"),
			TEXT("DECLARE_DYNAMIC_DELEGATE_OneParam(FPropertyAdd, int, Value);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyAddOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FPropertyAdd Handler;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    UDelegatePropertyAddOwner@ Target;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Result;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void AddOne(int Value)\n")
			TEXT("    {\n")
			TEXT("        Result = Value + 1;\n")
			TEXT("    }\n")
			TEXT("    void BindAndExecute()\n")
			TEXT("    {\n")
			TEXT("        Handler.BindDynamic(Target, FunctionName);\n")
			TEXT("        Handler.Execute(41);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyAddOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));

		FDelegateProperty* HandlerProp = FindFProperty<FDelegateProperty>(OwnerClass, TEXT("Handler"));
		ASSERT_THAT(IsNotNull(HandlerProp, TEXT("Handler should be FDelegateProperty")));
		ASSERT_THAT(IsNotNull(HandlerProp->SignatureFunction, TEXT("Handler signature")));

		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		FObjectProperty* TargetProp = FindFProperty<FObjectProperty>(OwnerClass, TEXT("Target"));
		ASSERT_THAT(IsNotNull(TargetProp, TEXT("Target")));
		TargetProp->SetObjectPropertyValue_InContainer(Owner, Owner);
		FNameProperty* NameProp = FindFProperty<FNameProperty>(OwnerClass, TEXT("FunctionName"));
		ASSERT_THAT(IsNotNull(NameProp, TEXT("FunctionName")));
		NameProp->SetPropertyValue_InContainer(Owner, FName(TEXT("AddOne")));

		asIScriptFunction* BindAndExecute = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyAddOwner",
			"DelegatePropertyAddOwner",
			"BindAndExecute");
		ASSERT_THAT(IsNotNull(BindAndExecute, TEXT("BindAndExecute")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), BindAndExecute, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(42, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Result")), TEXT("Execute through UPROPERTY")));
	}

	void BlueprintAssignableDynamicAccepted()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/BlueprintAssignableDynamicAccepted.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPropertyAssignable, int, Current, int, Max);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyAssignableOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY(BlueprintAssignable)\n")
			TEXT("    FOnPropertyAssignable Ev;\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyAssignableOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		FMulticastInlineDelegateProperty* EvProp = FindFProperty<FMulticastInlineDelegateProperty>(OwnerClass, TEXT("Ev"));
		ASSERT_THAT(IsNotNull(EvProp, TEXT("Ev should be FMulticastInlineDelegateProperty")));
		ASSERT_THAT(IsTrue(EvProp->HasAnyPropertyFlags(CPF_BlueprintAssignable), TEXT("CPF_BlueprintAssignable")));
		ASSERT_THAT(IsTrue(EvProp->HasAnyPropertyFlags(CPF_BlueprintCallable), TEXT("CPF_BlueprintCallable")));
	}

	void PropertyIsBoundClearRemove()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/PropertyIsBoundClearRemove.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBoundHealth, int, Current, int, Max);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyBoundListener : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Current;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Max;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void OnHealth(int NewCurrent, int NewMax)\n")
			TEXT("    {\n")
			TEXT("        Current = NewCurrent;\n")
			TEXT("        Max = NewMax;\n")
			TEXT("    }\n")
			TEXT("}\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyBoundOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FOnBoundHealth Ev;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    UDelegatePropertyBoundListener@ Target;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    uint64 Handle;\n")
			TEXT("    void BindAndFire()\n")
			TEXT("    {\n")
			TEXT("        Handle = Ev.AddDynamic(Target, FunctionName);\n")
			TEXT("        Ev.Broadcast(100, 75);\n")
			TEXT("    }\n")
			TEXT("    void ClearAndFire()\n")
			TEXT("    {\n")
			TEXT("        Ev.Clear();\n")
			TEXT("        Ev.Broadcast(1, 1);\n")
			TEXT("    }\n")
			TEXT("    void RebindRemoveAndFire()\n")
			TEXT("    {\n")
			TEXT("        Handle = Ev.AddDynamic(Target, FunctionName);\n")
			TEXT("        Ev.Remove(Handle);\n")
			TEXT("        Ev.Broadcast(2, 2);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* ListenerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyBoundListener"));
		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyBoundOwner"));
		ASSERT_THAT(IsNotNull(ListenerClass, TEXT("listener class")));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		ASSERT_THAT(IsNotNull(
			FindFProperty<FMulticastInlineDelegateProperty>(OwnerClass, TEXT("Ev")),
			TEXT("Ev should be FMulticastInlineDelegateProperty")));

		UObject* Listener = NewObject<UObject>(GetTransientPackage(), ListenerClass);
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Listener, TEXT("listener")));
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteListenerTarget(Owner, OwnerClass, Listener, Error), *Error));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("unbound Current")));

		asIScriptModule* ScriptModule = InModules[0]->ScriptModule;
		asIScriptEngine* ScriptEngine = Engine->GetScriptEngine();
		auto CallOwner = [&](const char* MethodName) -> bool
		{
			asIScriptFunction* Method = DelegatePropertyTests::FindOwnerMethod(
				ScriptModule, "UDelegatePropertyBoundOwner", "DelegatePropertyBoundOwner", MethodName);
			if (!Method)
			{
				Error = FString::Printf(TEXT("missing %s"), UTF8_TO_TCHAR(MethodName));
				return false;
			}
			return DelegatePropertyTests::CallScriptMethod(ScriptEngine, Method, Owner, Error);
		};

		ASSERT_THAT(IsTrue(CallOwner("BindAndFire"), *Error));
		ASSERT_THAT(AreEqual(100, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("bound Current")));
		ASSERT_THAT(AreEqual(75, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Max")), TEXT("bound Max")));

		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteIntProperty(Listener, TEXT("Current"), 0, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteIntProperty(Listener, TEXT("Max"), 0, Error), *Error));
		ASSERT_THAT(IsTrue(CallOwner("ClearAndFire"), *Error));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("after Clear Current")));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Max")), TEXT("after Clear Max")));

		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteIntProperty(Listener, TEXT("Current"), 0, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteIntProperty(Listener, TEXT("Max"), 0, Error), *Error));
		ASSERT_THAT(IsTrue(CallOwner("RebindRemoveAndFire"), *Error));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("after Remove Current")));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Max")), TEXT("after Remove Max")));
	}

	void ScriptBindUFunctionFires()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/ScriptBindUFunctionFires.as"),
			TEXT("DECLARE_DYNAMIC_DELEGATE_OneParam(FPropertyBindFn, int, Value);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyBindFnOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FPropertyBindFn Handler;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    UDelegatePropertyBindFnOwner@ Target;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Result;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void AddOne(int Value)\n")
			TEXT("    {\n")
			TEXT("        Result = Value + 1;\n")
			TEXT("    }\n")
			TEXT("    void BindAndExecute()\n")
			TEXT("    {\n")
			TEXT("        Handler.BindUFunction(Target, FunctionName);\n")
			TEXT("        Handler.Execute(41);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyBindFnOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		ASSERT_THAT(IsNotNull(
			FindFProperty<FDelegateProperty>(OwnerClass, TEXT("Handler")),
			TEXT("Handler should be FDelegateProperty")));

		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		FObjectProperty* TargetProp = FindFProperty<FObjectProperty>(OwnerClass, TEXT("Target"));
		ASSERT_THAT(IsNotNull(TargetProp, TEXT("Target")));
		TargetProp->SetObjectPropertyValue_InContainer(Owner, Owner);
		FNameProperty* NameProp = FindFProperty<FNameProperty>(OwnerClass, TEXT("FunctionName"));
		ASSERT_THAT(IsNotNull(NameProp, TEXT("FunctionName")));
		NameProp->SetPropertyValue_InContainer(Owner, FName(TEXT("AddOne")));

		asIScriptFunction* BindAndExecute = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyBindFnOwner",
			"DelegatePropertyBindFnOwner",
			"BindAndExecute");
		ASSERT_THAT(IsNotNull(BindAndExecute, TEXT("BindAndExecute")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), BindAndExecute, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(42, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Result")), TEXT("BindUFunction Execute")));
	}

	void DynamicMulticastOneParamFires()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/DynamicMulticastOneParamFires.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPropertyOne, int, NewHealth);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyOneListener : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Current;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void OnHealth(int NewHealth)\n")
			TEXT("    {\n")
			TEXT("        Current = NewHealth;\n")
			TEXT("    }\n")
			TEXT("}\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyOneOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FOnPropertyOne Ev;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    UDelegatePropertyOneListener@ Target;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    void BindAndFire()\n")
			TEXT("    {\n")
			TEXT("        Ev.AddDynamic(Target, FunctionName);\n")
			TEXT("        Ev.Broadcast(42);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* ListenerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyOneListener"));
		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyOneOwner"));
		ASSERT_THAT(IsNotNull(ListenerClass, TEXT("listener class")));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		ASSERT_THAT(IsNotNull(
			FindFProperty<FMulticastInlineDelegateProperty>(OwnerClass, TEXT("Ev")),
			TEXT("Ev should be FMulticastInlineDelegateProperty")));

		UObject* Listener = NewObject<UObject>(GetTransientPackage(), ListenerClass);
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Listener, TEXT("listener")));
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteListenerTarget(Owner, OwnerClass, Listener, Error), *Error));

		asIScriptFunction* BindAndFire = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyOneOwner",
			"DelegatePropertyOneOwner",
			"BindAndFire");
		ASSERT_THAT(IsNotNull(BindAndFire, TEXT("BindAndFire")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), BindAndFire, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(42, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("OneParam Current")));
	}

	void PropertyIsBoundReports()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/PropertyIsBoundReports.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBoundReport, int, Current, int, Max);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyBoundReportListener : UObject\n")
			TEXT("{\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void OnHealth(int NewCurrent, int NewMax)\n")
			TEXT("    {\n")
			TEXT("    }\n")
			TEXT("}\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyBoundReportOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FOnBoundReport Ev;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    UDelegatePropertyBoundReportListener@ Target;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Before;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int AfterBind;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int AfterClear;\n")
			TEXT("    void Probe()\n")
			TEXT("    {\n")
			TEXT("        if (Ev.IsBound()) { Before = 1; } else { Before = 0; }\n")
			TEXT("        Ev.AddDynamic(Target, FunctionName);\n")
			TEXT("        if (Ev.IsBound()) { AfterBind = 1; } else { AfterBind = 0; }\n")
			TEXT("        Ev.Clear();\n")
			TEXT("        if (Ev.IsBound()) { AfterClear = 1; } else { AfterClear = 0; }\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* ListenerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyBoundReportListener"));
		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyBoundReportOwner"));
		ASSERT_THAT(IsNotNull(ListenerClass, TEXT("listener class")));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));

		UObject* Listener = NewObject<UObject>(GetTransientPackage(), ListenerClass);
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Listener, TEXT("listener")));
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteListenerTarget(Owner, OwnerClass, Listener, Error), *Error));

		asIScriptFunction* Probe = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyBoundReportOwner",
			"DelegatePropertyBoundReportOwner",
			"Probe");
		ASSERT_THAT(IsNotNull(Probe, TEXT("Probe")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), Probe, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Before")), TEXT("IsBound before bind")));
		ASSERT_THAT(AreEqual(1, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("AfterBind")), TEXT("IsBound after AddDynamic")));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("AfterClear")), TEXT("IsBound after Clear")));
	}

	void AddDynamicThisFires()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/AddDynamicThisFires.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnThisHealth, int, Current, int, Max);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyThisOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FOnThisHealth Ev;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Current;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Max;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void OnHealth(int NewCurrent, int NewMax)\n")
			TEXT("    {\n")
			TEXT("        Current = NewCurrent;\n")
			TEXT("        Max = NewMax;\n")
			TEXT("    }\n")
			TEXT("    void BindAndFire()\n")
			TEXT("    {\n")
			TEXT("        Ev.AddDynamic(this, FunctionName);\n")
			TEXT("        Ev.Broadcast(100, 75);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyThisOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteFunctionName(Owner, OwnerClass, TEXT("OnHealth"), Error), *Error));

		asIScriptFunction* BindAndFire = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyThisOwner",
			"DelegatePropertyThisOwner",
			"BindAndFire");
		ASSERT_THAT(IsNotNull(BindAndFire, TEXT("BindAndFire")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), BindAndFire, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(100, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Current")), TEXT("this Current")));
		ASSERT_THAT(AreEqual(75, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Max")), TEXT("this Max")));
	}

	void ExecuteIfBoundUnboundQuiet()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/ExecuteIfBoundUnboundQuiet.as"),
			TEXT("DECLARE_DYNAMIC_DELEGATE_OneParam(FPropertyQuietAdd, int, Value);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyQuietOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FPropertyQuietAdd Handler;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Current;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void AddValue(int Value)\n")
			TEXT("    {\n")
			TEXT("        Current = Value;\n")
			TEXT("    }\n")
			TEXT("    void Probe()\n")
			TEXT("    {\n")
			TEXT("        Handler.ExecuteIfBound(42);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyQuietOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteIntProperty(Owner, TEXT("Current"), 7, Error), *Error));

		asIScriptFunction* Probe = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyQuietOwner",
			"DelegatePropertyQuietOwner",
			"Probe");
		ASSERT_THAT(IsNotNull(Probe, TEXT("Probe")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), Probe, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(7, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Current")), TEXT("unbound ExecuteIfBound Current")));
	}

	void RemoveAllStopsBroadcast()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/RemoveAllStopsBroadcast.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRemoveAllHealth, int, Current, int, Max);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyRemoveAllListener : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Current;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Max;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void OnHealth(int NewCurrent, int NewMax)\n")
			TEXT("    {\n")
			TEXT("        Current = NewCurrent;\n")
			TEXT("        Max = NewMax;\n")
			TEXT("    }\n")
			TEXT("}\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyRemoveAllOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FOnRemoveAllHealth Ev;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    UDelegatePropertyRemoveAllListener@ Target;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    void BindRemoveAllAndFire()\n")
			TEXT("    {\n")
			TEXT("        Ev.AddDynamic(Target, FunctionName);\n")
			TEXT("        Ev.RemoveAll();\n")
			TEXT("        Ev.Broadcast(100, 75);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* ListenerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyRemoveAllListener"));
		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyRemoveAllOwner"));
		ASSERT_THAT(IsNotNull(ListenerClass, TEXT("listener class")));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));

		UObject* Listener = NewObject<UObject>(GetTransientPackage(), ListenerClass);
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Listener, TEXT("listener")));
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteListenerTarget(Owner, OwnerClass, Listener, Error), *Error));

		asIScriptFunction* BindRemoveAllAndFire = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyRemoveAllOwner",
			"DelegatePropertyRemoveAllOwner",
			"BindRemoveAllAndFire");
		ASSERT_THAT(IsNotNull(BindRemoveAllAndFire, TEXT("BindRemoveAllAndFire")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), BindRemoveAllAndFire, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("after RemoveAll Current")));
	}

	void BindMissingUFunctionRejected()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/BindMissingUFunctionRejected.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissingHealth, int, Current, int, Max);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyMissingOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FOnMissingHealth Ev;\n")
			TEXT("    void MissingHealth(int NewCurrent, int NewMax)\n")
			TEXT("    {\n")
			TEXT("    }\n")
			TEXT("    void Bind()\n")
			TEXT("    {\n")
			TEXT("        Ev.AddDynamic(MissingHealth);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));

		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		TestRunner->AddExpectedError(
			TEXT("Hot reload failed due to script compile errors. Keeping all old script code."),
			EAutomationExpectedErrorFlags::Contains,
			1);
		const ECompileResult Result = Engine->CompileModules(ECompileType::Initial, InModules, OutModules);
		const FString Combined = Engine->FormatDiagnostics();
		const bool bFailed = Result == ECompileResult::Error
			|| Result == ECompileResult::ErrorNeedFullReload
			|| InModules[0]->bCompileError;
		ASSERT_THAT(IsTrue(bFailed, *FString::Printf(TEXT("missing bind accepted compile=%d diagnostics=%s"), int32(Result), *Combined)));
		ASSERT_THAT(IsTrue(Combined.Contains(TEXT("bind-requires-ufunction")), *Combined));
	}

	void RetValWriteback()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/RetValWriteback.as"),
			TEXT("DECLARE_DYNAMIC_DELEGATE_RetVal(int, FPropertyGet);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyRetValOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FPropertyGet Handler;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    UDelegatePropertyRetValOwner@ Target;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Result;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    int GetValue()\n")
			TEXT("    {\n")
			TEXT("        return 42;\n")
			TEXT("    }\n")
			TEXT("    void BindAndExecute()\n")
			TEXT("    {\n")
			TEXT("        Handler.BindUFunction(Target, FunctionName);\n")
			TEXT("        Result = Handler.Execute();\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyRetValOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		FObjectProperty* TargetProp = FindFProperty<FObjectProperty>(OwnerClass, TEXT("Target"));
		ASSERT_THAT(IsNotNull(TargetProp, TEXT("Target")));
		TargetProp->SetObjectPropertyValue_InContainer(Owner, Owner);
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteFunctionName(Owner, OwnerClass, TEXT("GetValue"), Error), *Error));

		asIScriptFunction* BindAndExecute = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyRetValOwner",
			"DelegatePropertyRetValOwner",
			"BindAndExecute");
		ASSERT_THAT(IsNotNull(BindAndExecute, TEXT("BindAndExecute")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), BindAndExecute, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(42, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Result")), TEXT("RetVal Result")));
	}

	void FNameParamFires()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/FNameParamFires.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPropertyName, FName, Label);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyNameOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FOnPropertyName Ev;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName Label;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName LastLabel; UPROPERTY() FName LocalAfterMutation;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void OnName(FName NewLabel)\n")
			TEXT("    {\n")
			TEXT("        FName Local = NewLabel; LastLabel = Local;\n")
			TEXT("        Local = FunctionName; LocalAfterMutation = Local;\n")
			TEXT("    }\n")
			TEXT("    void BindAndFire()\n")
			TEXT("    {\n")
			TEXT("        Ev.AddDynamic(this, FunctionName);\n")
			TEXT("        Ev.Broadcast(Label);\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyNameOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteFunctionName(Owner, OwnerClass, TEXT("OnName"), Error), *Error));
		FNameProperty* LabelProp = FindFProperty<FNameProperty>(OwnerClass, TEXT("Label"));
		ASSERT_THAT(IsNotNull(LabelProp, TEXT("Label")));
		LabelProp->SetPropertyValue_InContainer(Owner, FName(TEXT("Health")));

		asIScriptFunction* BindAndFire = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyNameOwner",
			"DelegatePropertyNameOwner",
			"BindAndFire");
		ASSERT_THAT(IsNotNull(BindAndFire, TEXT("BindAndFire")));
        const bool Called=DelegatePropertyTests::CallScriptMethod(Engine->GetScriptEngine(),BindAndFire,Owner,Error);
        ASSERT_THAT(IsTrue(Called,*Error));
		ASSERT_THAT(IsTrue(
			DelegatePropertyTests::ReadNameProperty(Owner, TEXT("LastLabel")) == FName(TEXT("Health")),
			TEXT("LastLabel")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::ReadNameProperty(Owner, TEXT("Label")) == FName(TEXT("Health")), TEXT("by-value name parameter must not mutate its caller")));
        ASSERT_THAT(IsTrue(DelegatePropertyTests::ReadNameProperty(Owner, TEXT("LocalAfterMutation")) == FName(TEXT("OnName")), TEXT("the explicit local copy is independently writable")));
	}

	void ZeroParamFires()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/ZeroParamFires.as"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPropertyZero);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegatePropertyZeroOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FOnPropertyZero Ev;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    FName FunctionName;\n")
			TEXT("    UPROPERTY()\n")
			TEXT("    int Current;\n")
			TEXT("    UFUNCTION()\n")
			TEXT("    void OnZero()\n")
			TEXT("    {\n")
			TEXT("        Current = 1;\n")
			TEXT("    }\n")
			TEXT("    void BindAndFire()\n")
			TEXT("    {\n")
			TEXT("        Ev.AddDynamic(this, FunctionName);\n")
			TEXT("        Ev.Broadcast();\n")
			TEXT("    }\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyZeroOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteFunctionName(Owner, OwnerClass, TEXT("OnZero"), Error), *Error));

		asIScriptFunction* BindAndFire = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyZeroOwner",
			"DelegatePropertyZeroOwner",
			"BindAndFire");
		ASSERT_THAT(IsNotNull(BindAndFire, TEXT("BindAndFire")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), BindAndFire, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(1, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Current")), TEXT("ZeroParam Current")));
	}

	void ConvertCallPtrFires()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/ConvertCallPtrFires.as"),
			DelegatePropertyTests::MakeHealthScript(
				TEXT("FOnPropertyConvert"),
				TEXT("UDelegatePropertyConvertListener"),
				TEXT("UDelegatePropertyConvertOwner")),
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* ListenerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyConvertListener"));
		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertyConvertOwner"));
		ASSERT_THAT(IsNotNull(ListenerClass, TEXT("listener class")));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));

		FMulticastInlineDelegateProperty* EvProp = FindFProperty<FMulticastInlineDelegateProperty>(OwnerClass, TEXT("Ev"));
		ASSERT_THAT(IsNotNull(EvProp, TEXT("Ev property")));
		UDelegateFunction* Signature = Cast<UDelegateFunction>(EvProp->SignatureFunction);
		ASSERT_THAT(IsNotNull(Signature, TEXT("published signature")));

		UObject* Listener = NewObject<UObject>(GetTransientPackage(), ListenerClass);
		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Listener, TEXT("listener")));
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteListenerTarget(Owner, OwnerClass, Listener, Error), *Error));

		asIScriptFunction* Bind = DelegatePropertyTests::FindOwnerMethod(
			InModules[0]->ScriptModule,
			"UDelegatePropertyConvertOwner",
			"DelegatePropertyConvertOwner",
			"Bind");
		ASSERT_THAT(IsNotNull(Bind, TEXT("Bind")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::CallScriptMethod(
			Engine->GetScriptEngine(), Bind, Owner, Error), *Error));
		ASSERT_THAT(AreEqual(0, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("unfired Current")));

        const FMulticastScriptDelegate* Native = EvProp->GetMulticastDelegate(EvProp->ContainerPtrToValuePtr<void>(Owner));
        ASSERT_THAT(IsNotNull(Native, TEXT("native inline delegate")));
		struct FOnHealthParams
		{
			int32 Current = 0;
			int32 Max = 0;
		};
		FOnHealthParams Params;
		Params.Current = 100;
		Params.Max = 75;
		Native->ProcessDelegate<UObject>(&Params);
		ASSERT_THAT(AreEqual(100, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Current")), TEXT("Native ProcessDelegate Current")));
		ASSERT_THAT(AreEqual(75, DelegatePropertyTests::ReadIntProperty(Listener, TEXT("Max")), TEXT("Native ProcessDelegate Max")));
	}

	void SoftReloadCopiesCallPtrSlot()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegatePropertyTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		const FString Script = TEXT(
			"DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPropertySoft, int, NewCurrent, int, NewMax);\n"
			"UCLASS()\n"
			"class UDelegatePropertySoftOwner : UObject\n"
			"{\n"
			"    UPROPERTY()\n"
			"    FOnPropertySoft Ev;\n"
			"    UPROPERTY()\n"
			"    int Current;\n"
			"    UPROPERTY()\n"
			"    FName FunctionName;\n"
			"    UFUNCTION()\n"
			"    void OnHealth(int NewCurrent, int NewMax)\n"
			"    {\n"
			"        Current = NewCurrent;\n"
			"    }\n"
			"    void Bind()\n"
			"    {\n"
			"        Ev.AddDynamic(this, FunctionName);\n"
			"    }\n"
			"    bool Bound()\n"
			"    {\n"
			"        return Ev.IsBound();\n"
			"    }\n"
			"    void Fire()\n"
			"    {\n"
			"        Ev.Broadcast(100, 75);\n"
			"    }\n"
			"}\n");

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/SoftReloadCopiesCallPtrSlot.as"),
			Script,
			InModules, Error), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::Compile(*Engine, InModules, Error), *Error));

		UClass* OwnerClass = DelegatePropertyTests::FindDescribedClass(InModules, TEXT("UDelegatePropertySoftOwner"));
		ASSERT_THAT(IsNotNull(OwnerClass, TEXT("owner class")));
		ASSERT_THAT(IsNotNull(
			FindFProperty<FMulticastInlineDelegateProperty>(OwnerClass, TEXT("Ev")),
			TEXT("Ev should be FMulticastInlineDelegateProperty")));

		UObject* Owner = NewObject<UObject>(GetTransientPackage(), OwnerClass);
		ASSERT_THAT(IsNotNull(Owner, TEXT("owner")));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteFunctionName(Owner, OwnerClass, TEXT("OnHealth"), Error), *Error));

		asIScriptModule* ScriptModule = InModules[0]->ScriptModule;
		asIScriptEngine* ScriptEngine = Engine->GetScriptEngine();
		auto CallOwner = [&](const char* MethodName) -> bool
		{
			asIScriptFunction* Method = DelegatePropertyTests::FindOwnerMethod(
				ScriptModule, "UDelegatePropertySoftOwner", "DelegatePropertySoftOwner", MethodName);
			if (!Method)
			{
				Error = FString::Printf(TEXT("missing %s"), UTF8_TO_TCHAR(MethodName));
				return false;
			}
			return DelegatePropertyTests::CallScriptMethod(ScriptEngine, Method, Owner, Error);
		};

		ASSERT_THAT(IsTrue(CallOwner("Bind"), *Error));
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteIntProperty(Owner, TEXT("Current"), 7, Error), *Error));
		ASSERT_THAT(AreEqual(7, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Current")), TEXT("pre-reload Current")));

		TArray<TSharedRef<FAngelscriptModuleDesc>> ReloadModules;
		ASSERT_THAT(IsTrue(DelegatePropertyTests::WriteAndPreprocess(
			TEXT("DelegateProperty/SoftReloadCopiesCallPtrSlot.as"),
			Script,
			ReloadModules, Error), *Error));
		TArray<TSharedRef<FAngelscriptModuleDesc>> ReloadOut;
		const ECompileResult ReloadResult = Engine->CompileModules(
			ECompileType::SoftReloadOnly,
			ReloadModules,
			ReloadOut);
		ASSERT_THAT(IsTrue(
			ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled,
			*FString::Printf(TEXT("SoftReload failed: %d compileError=%d diagnostics=%s"),
				int32(ReloadResult),
				ReloadModules[0]->bCompileError ? 1 : 0,
				*Engine->FormatDiagnostics())));
		ASSERT_THAT(IsFalse(ReloadModules[0]->bCompileError, TEXT("SoftReload bCompileError")));

		UClass* ClassAfter = DelegatePropertyTests::FindDescribedClass(ReloadModules, TEXT("UDelegatePropertySoftOwner"));
		ASSERT_THAT(IsNotNull(ClassAfter, TEXT("SoftReload UClass")));
		ASSERT_THAT(AreEqual(OwnerClass, ClassAfter, TEXT("SoftReload should keep the same UClass*")));
		ASSERT_THAT(AreEqual(7, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Current")), TEXT("post-reload Current")));

		asIScriptModule* ReloadedModule = ReloadModules[0]->ScriptModule;
		ASSERT_THAT(IsNotNull(ReloadedModule, TEXT("SoftReload ScriptModule")));
		asIScriptFunction* Bound = DelegatePropertyTests::FindOwnerMethod(
			ReloadedModule,
			"UDelegatePropertySoftOwner",
			"DelegatePropertySoftOwner",
			"Bound");
		ASSERT_THAT(IsNotNull(Bound, TEXT("Bound")));
		asIScriptContext* Context = ScriptEngine->CreateContext();
		ASSERT_THAT(IsNotNull(Context, TEXT("Bound context")));
		ON_SCOPE_EXIT { Context->Release(); };
		ASSERT_THAT(IsTrue(Context->Prepare(Bound) >= 0, TEXT("Bound Prepare")));
		ASSERT_THAT(IsTrue(Context->SetObject(Owner) >= 0, TEXT("Bound SetObject")));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute(), TEXT("Bound Execute")));
		ASSERT_THAT(IsTrue(Context->GetReturnDWord() != 0, TEXT("Ev.IsBound after SoftReload")));

		asIScriptFunction* Fire = DelegatePropertyTests::FindOwnerMethod(
			ReloadedModule,
			"UDelegatePropertySoftOwner",
			"DelegatePropertySoftOwner",
			"Fire");
		ASSERT_THAT(IsNotNull(Fire, TEXT("Fire")));
		asIScriptContext* FireContext = ScriptEngine->CreateContext();
		ASSERT_THAT(IsNotNull(FireContext, TEXT("Fire context")));
		ON_SCOPE_EXIT { FireContext->Release(); };
		ASSERT_THAT(IsTrue(FireContext->Prepare(Fire) >= 0, TEXT("Fire Prepare")));
		ASSERT_THAT(IsTrue(FireContext->SetObject(Owner) >= 0, TEXT("Fire SetObject")));
		const int FireExecuted = FireContext->Execute();
		const char* FireException = FireContext->GetExceptionString();
		ASSERT_THAT(AreEqual(
			asEXECUTION_FINISHED,
			FireExecuted,
			*FString::Printf(
				TEXT("Fire Execute=%d exception=%s"),
				FireExecuted,
				FireException && FireException[0] ? UTF8_TO_TCHAR(FireException) : TEXT("none"))));
		ASSERT_THAT(AreEqual(100, DelegatePropertyTests::ReadIntProperty(Owner, TEXT("Current")), TEXT("post-reload Broadcast Current")));
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.ReflectedDynamicStorageMatchesNativeLayout", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.ReflectedDynamicStorageMatchesNativeLayout();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.NativeInlineCopyAndGarbageCollection", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.NativeInlineCopyAndGarbageCollection();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.NativeDynamicArgumentsReturnsAndReferences", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.NativeDynamicArgumentsReturnsAndReferences();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.DynamicMulticastPropertyFires", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.DynamicMulticastPropertyFires();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.NativeProcessUsingPublishedSignature", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.NativeProcessUsingPublishedSignature();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.DynamicSingleCastPropertyExecute", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.DynamicSingleCastPropertyExecute();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.BlueprintAssignableDynamicAccepted", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.BlueprintAssignableDynamicAccepted();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.PropertyIsBoundClearRemove", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.PropertyIsBoundClearRemove();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.ScriptBindUFunctionFires", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.ScriptBindUFunctionFires();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.DynamicMulticastOneParamFires", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.DynamicMulticastOneParamFires();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.PropertyIsBoundReports", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.PropertyIsBoundReports();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.AddDynamicThisFires", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.AddDynamicThisFires();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.ExecuteIfBoundUnboundQuiet", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.ExecuteIfBoundUnboundQuiet();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.RemoveAllStopsBroadcast", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.RemoveAllStopsBroadcast();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.BindMissingUFunctionRejected", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.BindMissingUFunctionRejected();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.RetValWriteback", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.RetValWriteback();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.FNameParamFires", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.FNameParamFires();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.ZeroParamFires", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.ZeroParamFires();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.ConvertCallPtrFires", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.ConvertCallPtrFires();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateProperty.SoftReloadCopiesCallPtrSlot", "[NativeEngine][DelegateProperty]")
{
	FBindFixture_DelegatePropertyTests_DelegateProperty_0 FixtureInstance;
	FixtureInstance.SoftReloadCopiesCallPtrSlot();
}


#endif
