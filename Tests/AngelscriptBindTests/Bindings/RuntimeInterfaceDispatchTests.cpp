#include "BindTestHarness.h"
#include "RuntimeInterfaceTestTypes.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/ScriptInterface.h"
#include "UObject/Stack.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FRuntimeInterfaceFixture
    {
        FAngelscriptRuntime Runtime;
        FString Error;
        bool Start(const FString& Source)
        {
            const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/interfaces") / Id);
            if (!IFileManager::Get().MakeDirectory(*Root, true)
                || !FFileHelper::SaveStringToFile(Source, *(Root / TEXT("Interfaces.as"))))
            { Error = TEXT("Could not write interface source"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root); Request.ScriptPackageName = TEXT("/Script/AngelscriptInterface_") + Id;
            Runtime.Start(Request); Error = Runtime.GetDiagnostic(); return Runtime.IsReady();
        }
        bool Call(UObject* Caller, UObject* Target, int32 Input, int32& Result)
        {
            UFunction* Function = Caller ? Caller->FindFunction(TEXT("Run")) : nullptr;
            if (!Function) { Error = TEXT("Missing interface caller entry"); return false; }
            auto* TargetProperty = FindFProperty<FObjectPropertyBase>(Function, TEXT("Target"));
            auto* InputProperty = FindFProperty<FIntProperty>(Function, TEXT("Value"));
            auto* ReturnProperty = CastField<FIntProperty>(Function->GetReturnProperty());
            if (!TargetProperty || !InputProperty || !ReturnProperty) { Error = TEXT("Wrong interface caller signature"); return false; }
            FStructOnScope Parameters(Function);
            TargetProperty->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Target);
            InputProperty->SetPropertyValue_InContainer(Parameters.GetStructMemory(), Input);
            Caller->ProcessEvent(Function, Parameters.GetStructMemory());
            Result = ReturnProperty->GetPropertyValue_InContainer(Parameters.GetStructMemory());
            return true;
        }
    };

    const TCHAR* InterfaceImplementation = TEXT(R"AS(
class URuntimeScriptQueryObject : UObject, URuntimeQueryInterface
{
    UFUNCTION() int QueryValue(int Value) const { return Value + 5; }
    UFUNCTION() void AdjustValue(int Delta, int& Value) { Value += Delta; }
}
)AS");

    const TCHAR* InterfaceCaller = TEXT(R"AS(
class URuntimeInterfaceCaller
{
    UFUNCTION() int Run(UObject Target, int Value)
    {
        URuntimeQueryInterface Query = Cast<URuntimeQueryInterface>(Target);
        int Adjusted = 10;
        Query.AdjustValue(3, Adjusted);
        return Query.QueryValue(Value) + Adjusted;
    }
}
)AS");
}

struct FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void NativeExecuteCallsScriptInterfaceImplementation()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(InterfaceImplementation);
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeScriptQueryObject")); ASSERT_THAT(IsNotNull(Class));
        ASSERT_THAT(IsTrue(Class->ImplementsInterface(URuntimeQueryInterface::StaticClass())));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(12, IRuntimeQueryInterface::Execute_QueryValue(Object.Get(), 7)));
        int32 Value = 10; IRuntimeQueryInterface::Execute_AdjustValue(Object.Get(), 3, Value);
        ASSERT_THAT(AreEqual(13, Value));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }

    void ScriptInterfaceCallsNativeImplementationAndWritesReferences()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(InterfaceCaller);
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceCaller")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Caller(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> Target(NewObject<URuntimeNativeQueryObject>());
        int32 Result = 0; const bool Called = Fixture.Call(Caller.Get(), Target.Get(), 7, Result);
        ASSERT_THAT(IsTrue(Called, *Fixture.Error));
        ASSERT_THAT(AreEqual(63, Result));
        Caller.Reset(); Target.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }

    void ScriptInterfaceCallsScriptImplementationAndWritesReferences()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(FString(InterfaceImplementation) + InterfaceCaller);
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* CallerClass = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceCaller")); ASSERT_THAT(IsNotNull(CallerClass));
        UClass* TargetClass = Fixture.Runtime.FindScriptClass(TEXT("URuntimeScriptQueryObject")); ASSERT_THAT(IsNotNull(TargetClass));
        TStrongObjectPtr<UObject> Caller(NewObject<UObject>(GetTransientPackage(), CallerClass));
        TStrongObjectPtr<UObject> Target(NewObject<UObject>(GetTransientPackage(), TargetClass));
        int32 Result = 0; const bool Called = Fixture.Call(Caller.Get(), Target.Get(), 7, Result);
        ASSERT_THAT(IsTrue(Called, *Fixture.Error));
        ASSERT_THAT(AreEqual(25, Result));
        Caller.Reset(); Target.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }
    void StoppingAnotherRuntimePreservesNativeInterfaceDispatch()
    {
        FRuntimeInterfaceFixture First, Second;
        const FString Source = FString(InterfaceImplementation) + InterfaceCaller;
        const bool FirstStarted = First.Start(Source); ASSERT_THAT(IsTrue(FirstStarted, *First.Error));
        const bool SecondStarted = Second.Start(Source); ASSERT_THAT(IsTrue(SecondStarted, *Second.Error));
        UClass* Class = Second.Runtime.FindScriptClass(TEXT("URuntimeInterfaceCaller")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Caller(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> Target(NewObject<URuntimeNativeQueryObject>());
        First.Runtime.Stop();
        int32 Result = 0; const bool Called = Second.Call(Caller.Get(), Target.Get(), 7, Result);
        ASSERT_THAT(IsTrue(Called, *Second.Error)); ASSERT_THAT(AreEqual(63, Result));
        Caller.Reset(); Target.Reset(); CollectGarbage(RF_NoFlags, true); Second.Runtime.Stop();
    }
    void MissingInterfaceMethodRejectsTheCandidate()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeMissingInterfaceMethod : UObject, URuntimeQueryInterface
{
    UFUNCTION() int QueryValue(int Value) const { return Value + 5; }
}
)AS"));
        ASSERT_THAT(IsFalse(Started, TEXT("Missing interface methods must reject startup")));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("missing required method")), *Fixture.Error));
        ASSERT_THAT(IsFalse(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("URuntimeMissingInterfaceMethod"))));
        ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineReleaseCount()));
        Fixture.Runtime.Stop();
        const bool Retried = Fixture.Start(InterfaceImplementation); ASSERT_THAT(IsTrue(Retried, *Fixture.Error));
        ASSERT_THAT(AreEqual(uint32(2), Fixture.Runtime.GetNativeEngineCreateCount()));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeScriptQueryObject")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(12, IRuntimeQueryInterface::Execute_QueryValue(Object.Get(), 7)));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }
    void IncompatibleInterfaceMethodRejectsTheCandidate()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeIncompatibleInterfaceMethod : UObject, URuntimeQueryInterface
{
    UFUNCTION() float64 QueryValue(int Value) const { return Value + 5.0; }
    UFUNCTION() void AdjustValue(int Delta, int& Value) { Value += Delta; }
}
)AS"));
        ASSERT_THAT(IsFalse(Started, TEXT("Incompatible interface signatures must reject startup")));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("incompatible signature")), *Fixture.Error));
        ASSERT_THAT(IsFalse(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("URuntimeIncompatibleInterfaceMethod"))));
    }
    void InterfaceFieldUsesNativeStorageAndPreservesBothPointers()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceValueHolder
{
    UPROPERTY() URuntimeQueryInterface Target;
    UFUNCTION() int Read() { return Target.QueryValue(7); }
    UFUNCTION() void Write(UObject Value) { Target = Cast<URuntimeQueryInterface>(Value); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceValueHolder")); ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FInterfaceProperty>(Class, TEXT("Target")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(AreEqual(URuntimeQueryInterface::StaticClass(), Property->InterfaceClass.Get()));
        ASSERT_THAT(AreEqual(int32(sizeof(FScriptInterface)), Property->GetElementSize()));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> Target(NewObject<URuntimeNativeQueryObject>());
        FScriptInterface* Value = Property->GetPropertyValuePtr_InContainer(Holder.Get());
        Value->SetObject(Target.Get());
        Value->SetInterface(Target->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()));
        UFunction* Read = Class->FindFunctionByName(TEXT("Read")); ASSERT_THAT(IsNotNull(Read));
        struct FResult { int32 ReturnValue = 0; } Result;
        Holder->ProcessEvent(Read, &Result); ASSERT_THAT(AreEqual(47, Result.ReturnValue));
        Value->SetObject(nullptr); Value->SetInterface(nullptr);
        UFunction* Write = Class->FindFunctionByName(TEXT("Write")); ASSERT_THAT(IsNotNull(Write));
        struct FInput { UObject* Value; } Input{Target.Get()};
        Holder->ProcessEvent(Write, &Input);
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Target.Get()), Value->GetObject()));
        ASSERT_THAT(AreEqual(Target->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), Value->GetInterface()));
        Holder.Reset(); Target.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }

    void InterfaceParametersAndReturnUseNativeStorage()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceValueCall
{
    UFUNCTION() URuntimeQueryInterface Echo(URuntimeQueryInterface Value) { return Value; }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceValueCall")); ASSERT_THAT(IsNotNull(Class));
        UFunction* Echo = Class->FindFunctionByName(TEXT("Echo")); ASSERT_THAT(IsNotNull(Echo));
        auto* Input = FindFProperty<FInterfaceProperty>(Echo, TEXT("Value")); ASSERT_THAT(IsNotNull(Input));
        auto* Return = CastField<FInterfaceProperty>(Echo->GetReturnProperty()); ASSERT_THAT(IsNotNull(Return));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> Target(NewObject<URuntimeNativeQueryObject>());
        FStructOnScope Parameters(Echo);
        FScriptInterface* Argument = Input->GetPropertyValuePtr_InContainer(Parameters.GetStructMemory());
        Argument->SetObject(Target.Get()); Argument->SetInterface(Target->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()));
        Object->ProcessEvent(Echo, Parameters.GetStructMemory());
        const FScriptInterface* Result = Return->GetPropertyValuePtr_InContainer(Parameters.GetStructMemory());
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Target.Get()), Result->GetObject()));
        ASSERT_THAT(AreEqual(Target->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), Result->GetInterface()));
    }
    void InterfaceFieldReferenceWritebackPreservesAdjacentFieldsAndNull()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceFields
{
    UPROPERTY() int Before = 17;
    UPROPERTY() URuntimeQueryInterface Target;
    UPROPERTY() int After = 23;
    UPROPERTY() URuntimeQueryInterface Other;
    void Replace(URuntimeQueryInterface& Value, URuntimeQueryInterface Replacement) { Value = Replacement; }
    UFUNCTION() void Write(UObject Object) { Replace(Target, Cast<URuntimeQueryInterface>(Object)); }
    UFUNCTION() void Clear() { Target = nullptr; }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceFields")); ASSERT_THAT(IsNotNull(Class));
        auto* TargetProperty = FindFProperty<FInterfaceProperty>(Class, TEXT("Target")); ASSERT_THAT(IsNotNull(TargetProperty));
        auto* OtherProperty = FindFProperty<FInterfaceProperty>(Class, TEXT("Other")); ASSERT_THAT(IsNotNull(OtherProperty));
        auto* Before = FindFProperty<FIntProperty>(Class, TEXT("Before")); ASSERT_THAT(IsNotNull(Before));
        auto* After = FindFProperty<FIntProperty>(Class, TEXT("After")); ASSERT_THAT(IsNotNull(After));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> Target(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Other(NewObject<URuntimeNativeQueryObject>());
        FScriptInterface* OtherValue = OtherProperty->GetPropertyValuePtr_InContainer(Holder.Get());
        OtherValue->SetObject(Other.Get()); OtherValue->SetInterface(Other->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()));
        UFunction* Write = Class->FindFunctionByName(TEXT("Write")); ASSERT_THAT(IsNotNull(Write));
        struct FInput { UObject* Object; } Input{Target.Get()};
        Holder->ProcessEvent(Write, &Input);
        FScriptInterface* Value = TargetProperty->GetPropertyValuePtr_InContainer(Holder.Get());
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Target.Get()), Value->GetObject()));
        ASSERT_THAT(AreEqual(Target->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), Value->GetInterface()));
        ASSERT_THAT(AreEqual(17, Before->GetPropertyValue_InContainer(Holder.Get())));
        ASSERT_THAT(AreEqual(23, After->GetPropertyValue_InContainer(Holder.Get())));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Other.Get()), OtherValue->GetObject()));
        TWeakObjectPtr<UObject> WeakTarget(Target.Get());
        Target.Reset(); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsTrue(WeakTarget.IsValid(), TEXT("The interface field must retain its UObject for GC")));
        UFunction* Clear = Class->FindFunctionByName(TEXT("Clear")); ASSERT_THAT(IsNotNull(Clear));
        Holder->ProcessEvent(Clear, nullptr);
        ASSERT_THAT(IsNull(Value->GetObject()));
        ASSERT_THAT(IsNull(Value->GetInterface()));
        ASSERT_THAT(AreEqual(23, After->GetPropertyValue_InContainer(Holder.Get())));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Other.Get()), OtherValue->GetObject()));
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakTarget.IsValid(), TEXT("Clearing the interface must release its UObject")));
    }

    void InterfaceReferenceParametersWriteBackNativePointers()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceReferenceCall
{
    UFUNCTION() void Replace(URuntimeQueryInterface& Value, URuntimeQueryInterface Replacement) { Value = Replacement; }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceReferenceCall")); ASSERT_THAT(IsNotNull(Class));
        UFunction* Replace = Class->FindFunctionByName(TEXT("Replace")); ASSERT_THAT(IsNotNull(Replace));
        auto* Input = FindFProperty<FInterfaceProperty>(Replace, TEXT("Value")); ASSERT_THAT(IsNotNull(Input));
        auto* Replacement = FindFProperty<FInterfaceProperty>(Replace, TEXT("Replacement")); ASSERT_THAT(IsNotNull(Replacement));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> Target(NewObject<URuntimeNativeQueryObject>());
        FStructOnScope Parameters(Replace);
        FScriptInterface* Value = Input->GetPropertyValuePtr_InContainer(Parameters.GetStructMemory());
        FScriptInterface* NewValue = Replacement->GetPropertyValuePtr_InContainer(Parameters.GetStructMemory());
        NewValue->SetObject(Target.Get()); NewValue->SetInterface(Target->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()));
        Object->ProcessEvent(Replace, Parameters.GetStructMemory());
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Target.Get()), Value->GetObject()));
        ASSERT_THAT(AreEqual(Target->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), Value->GetInterface()));
        NewValue->SetObject(nullptr);
        FFrame Stack(Object.Get(), Replace, Parameters.GetStructMemory(), nullptr, Replace->ChildProperties);
        FOutParmRec Output{};
        Output.Property = Input;
        Output.PropAddr = reinterpret_cast<uint8*>(Value);
        Stack.OutParms = &Output;
        Replace->Invoke(Object.Get(), Stack, nullptr);
        ASSERT_THAT(IsNull(Value->GetObject()));
        ASSERT_THAT(IsNull(Value->GetInterface()));
    }

    void ScriptPassesInterfaceValuesThroughNativeMethodsAndReferenceFields()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeNativeValueCaller
{
    UPROPERTY() URuntimeQueryInterface Field;
    UFUNCTION() int Run(UObject Provider, UObject Target)
    {
        URuntimeValueInterface Native = Cast<URuntimeValueInterface>(Provider);
        URuntimeQueryInterface Value = Native.EchoInterface(Cast<URuntimeQueryInterface>(Target));
        Native.ReplaceInterface(Field, Value);
        return Field.QueryValue(2);
    }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeNativeValueCaller")); ASSERT_THAT(IsNotNull(Class));
        UFunction* Run = Class->FindFunctionByName(TEXT("Run")); ASSERT_THAT(IsNotNull(Run));
        auto* Field = FindFProperty<FInterfaceProperty>(Class, TEXT("Field")); ASSERT_THAT(IsNotNull(Field));
        TStrongObjectPtr<UObject> Caller(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeValueObject> Provider(NewObject<URuntimeNativeValueObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Target(NewObject<URuntimeNativeQueryObject>());
        IConsoleVariable* Mode = IConsoleManager::Get().FindConsoleVariable(TEXT("as.ReflectiveFallback.UseCache")); ASSERT_THAT(IsNotNull(Mode));
        const int32 PreviousMode = Mode->GetInt();
        ON_SCOPE_EXIT { Mode->Set(PreviousMode, ECVF_SetByCode); };
        for (int32 CacheMode : {1, 0})
        {
            Mode->Set(CacheMode, ECVF_SetByCode);
            Field->GetPropertyValuePtr_InContainer(Caller.Get())->SetObject(nullptr);
            FStructOnScope Parameters(Run);
            FindFProperty<FObjectPropertyBase>(Run, TEXT("Provider"))->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Provider.Get());
            FindFProperty<FObjectPropertyBase>(Run, TEXT("Target"))->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Target.Get());
            Caller->ProcessEvent(Run, Parameters.GetStructMemory());
            ASSERT_THAT(AreEqual(42, FindFProperty<FIntProperty>(Run, TEXT("ReturnValue"))->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
            const FScriptInterface* Value = Field->GetPropertyValuePtr_InContainer(Caller.Get());
            ASSERT_THAT(AreEqual(static_cast<UObject*>(Target.Get()), Value->GetObject()));
            ASSERT_THAT(AreEqual(Target->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), Value->GetInterface()));
        }
    }

    void NativeExecutePassesInterfaceValuesToScriptImplementation()
    {
        FRuntimeInterfaceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeScriptValueProvider : UObject, URuntimeValueInterface
{
    UFUNCTION() URuntimeQueryInterface EchoInterface(URuntimeQueryInterface&in Value) { return Value; }
    UFUNCTION() void ReplaceInterface(URuntimeQueryInterface& Value, URuntimeQueryInterface&in Replacement) { Value = Replacement; }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeScriptValueProvider")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Provider(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> Target(NewObject<URuntimeNativeQueryObject>());
        TScriptInterface<IRuntimeQueryInterface> Input;
        Input.SetObject(Target.Get()); Input.SetInterface(static_cast<IRuntimeQueryInterface*>(Target.Get()));
        const auto Result = IRuntimeValueInterface::Execute_EchoInterface(Provider.Get(), Input);
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Target.Get()), Result.GetObject()));
        ASSERT_THAT(AreEqual(Input.GetInterface(), Result.GetInterface()));
        TScriptInterface<IRuntimeQueryInterface> Output;
        IRuntimeValueInterface::Execute_ReplaceInterface(Provider.Get(), Output, Input);
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Target.Get()), Output.GetObject()));
        ASSERT_THAT(AreEqual(Input.GetInterface(), Output.GetInterface()));
        IRuntimeValueInterface::Execute_ReplaceInterface(Provider.Get(), Output, {});
        ASSERT_THAT(IsNull(Output.GetObject()));
        ASSERT_THAT(IsNull(Output.GetInterface()));
    }

};

TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.NativeExecuteCallsScriptInterfaceImplementation", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.NativeExecuteCallsScriptInterfaceImplementation();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.ScriptInterfaceCallsNativeImplementationAndWritesReferences", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.ScriptInterfaceCallsNativeImplementationAndWritesReferences();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.ScriptInterfaceCallsScriptImplementationAndWritesReferences", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.ScriptInterfaceCallsScriptImplementationAndWritesReferences();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.StoppingAnotherRuntimePreservesNativeInterfaceDispatch", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.StoppingAnotherRuntimePreservesNativeInterfaceDispatch();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.MissingInterfaceMethodRejectsTheCandidate", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.MissingInterfaceMethodRejectsTheCandidate();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.IncompatibleInterfaceMethodRejectsTheCandidate", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.IncompatibleInterfaceMethodRejectsTheCandidate();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.InterfaceFieldUsesNativeStorageAndPreservesBothPointers", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.InterfaceFieldUsesNativeStorageAndPreservesBothPointers();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.InterfaceParametersAndReturnUseNativeStorage", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.InterfaceParametersAndReturnUseNativeStorage();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.InterfaceFieldReferenceWritebackPreservesAdjacentFieldsAndNull", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.InterfaceFieldReferenceWritebackPreservesAdjacentFieldsAndNull();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.InterfaceReferenceParametersWriteBackNativePointers", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.InterfaceReferenceParametersWriteBackNativePointers();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.ScriptPassesInterfaceValuesThroughNativeMethodsAndReferenceFields", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.ScriptPassesInterfaceValuesThroughNativeMethodsAndReferenceFields();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceDispatch.NativeExecutePassesInterfaceValuesToScriptImplementation", "[Bindings][InterfaceDispatch]")
{
	FBindFixture_RuntimeInterfaceDispatchTests_InterfaceDispatch_0 FixtureInstance;
	FixtureInstance.NativeExecutePassesInterfaceValuesToScriptImplementation();
}

#endif
