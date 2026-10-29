#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    struct FRuntimeEventDispatchFixture
    {
        FAngelscriptRuntime Runtime;
        FString Error;
        bool Start(const FString& Code)
        {
            const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/event-dispatch") / Id);
            if (!IFileManager::Get().MakeDirectory(*Root, true) || !FFileHelper::SaveStringToFile(Code, *(Root / TEXT("EventDispatch.as"))))
            { Error = TEXT("Could not write event-dispatch source"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/AngelscriptEventDispatch_") + Id;
            Runtime.Start(Request); Error = Runtime.GetDiagnostic(); return Runtime.IsReady();
        }
        bool Bind(UObject* Object, const TCHAR* Name, FName Target)
        {
            UFunction* Function = Object ? Object->FindFunction(FName(Name)) : nullptr;
            if (!Function) { Error = FString(TEXT("Missing bind entry: ")) + Name; return false; }
            struct FParameters { FName Name; } Parameters{Target}; Object->ProcessEvent(Function, &Parameters); return true;
        }
        bool Call(UObject* Object, const TCHAR* Name, int32 Input, int32& Output)
        {
            UFunction* Function = Object ? Object->FindFunction(FName(Name)) : nullptr;
            if (!Function) { Error = FString(TEXT("Missing dispatch entry: ")) + Name; return false; }
            struct FParameters { int32 Value; int32 ReturnValue = MIN_int32; } Parameters{Input};
            Object->ProcessEvent(Function, &Parameters); Output = Parameters.ReturnValue; return true;
        }
        bool Fire(UObject* Object, int32 Value)
        {
            UFunction* Function = Object ? Object->FindFunction(TEXT("Fire")) : nullptr;
            if (!Function) { Error = TEXT("Missing Fire entry"); return false; }
            struct FParameters { int32 Value; } Parameters{Value}; Object->ProcessEvent(Function, &Parameters); return true;
        }
        int32 Read(UObject* Object, const TCHAR* Name)
        {
            const auto* Property = Object ? FindFProperty<FIntProperty>(Object->GetClass(), Name) : nullptr;
            return Property ? Property->GetPropertyValue_InContainer(Object) : MIN_int32;
        }
    };
    const TCHAR* BlueprintEventSource = TEXT(R"AS(
class URuntimeBlueprintEventProbe
{
    UFUNCTION(BlueprintCallable, BlueprintEvent)
    int Compute(int Value) { return Value + 5; }
    UFUNCTION()
    int Run(int Value) { return Compute(Value); }
}
)AS");
    UBlueprint* MakeConstantOverride(UClass* Parent, FString& Error)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        UPackage* Package = CreatePackage(*(FString(TEXT("/Temp/RuntimeEventOverride_")) + Id));
        Package->SetFlags(RF_Transient);
        UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(Parent, Package, FName(*(TEXT("BP_Event_") + Id)),
            BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("RuntimeEventDispatch"));
        if (!Blueprint) { Error = TEXT("Could not create Blueprint child"); return nullptr; }
        UFunction* Signature = Parent->FindFunctionByName(TEXT("Compute"));
        if (!Signature) { Error = TEXT("Missing Blueprint event signature"); return nullptr; }
        UEdGraph* Graph = FBlueprintEditorUtils::CreateNewGraph(Blueprint, TEXT("Compute"), UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
        FBlueprintEditorUtils::AddFunctionGraph(Blueprint, Graph, false, Parent);
        UK2Node_FunctionEntry* Entry = nullptr; UK2Node_FunctionResult* Result = nullptr;
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            if (auto* Found = Cast<UK2Node_FunctionEntry>(Node)) Entry = Found;
            if (auto* Found = Cast<UK2Node_FunctionResult>(Node)) Result = Found;
        }
        if (!Entry || !Result) { Error = TEXT("Missing generated Blueprint function nodes"); return nullptr; }
        UEdGraphPin* Return = Result->FindPin(UEdGraphSchema_K2::PN_ReturnValue);
        UEdGraphPin* Then = Entry->FindPin(UEdGraphSchema_K2::PN_Then);
        UEdGraphPin* Execute = Result->FindPin(UEdGraphSchema_K2::PN_Execute);
        if (!Return) { Error = TEXT("Missing Blueprint return pin: "); for (UEdGraphPin* Pin : Result->Pins) Error += Pin->PinName.ToString() + TEXT(" "); return nullptr; }
        Return->DefaultValue = TEXT("91");
        if (Then && Execute && !Then->LinkedTo.Contains(Execute) && !Graph->GetSchema()->TryCreateConnection(Then, Execute))
        { Error = TEXT("Could not connect Blueprint return execution"); return nullptr; }
        FKismetEditorUtilities::CompileBlueprint(Blueprint);
        if (Blueprint->Status == BS_Error || !Blueprint->GeneratedClass) { Error = TEXT("Blueprint override did not compile"); return nullptr; }
        return Blueprint;
    }
}

TEST_CLASS_WITH_FLAGS(EventDispatch, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(DynamicSinglePropertySharesNativeBindingsAndReturnValues)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FRuntimeQuery, int, Value);
class URuntimeSingleDelegateProbe
{
    UPROPERTY() FRuntimeQuery Callback;
    UFUNCTION() int AddOne(int Value) { return Value + 1; }
    UFUNCTION() int AddHundred(int Value) { return Value + 100; }
    UFUNCTION() void Bind(const FName& Name) { Callback.BindDynamic(this, Name); }
    UFUNCTION() int Run(int Value) { return Callback.Execute(Value); }
    UFUNCTION() void Clear() { Callback.Clear(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeSingleDelegateProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        auto* Property = FindFProperty<FDelegateProperty>(Class, TEXT("Callback")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(Property->SignatureFunction));
        ASSERT_THAT(AreEqual(int32(sizeof(FScriptDelegate)), Property->GetSize()));
        ASSERT_THAT(IsTrue(Fixture.Bind(Object.Get(), TEXT("Bind"), TEXT("AddOne")), *Fixture.Error));
        auto* Native = Property->ContainerPtrToValuePtr<FScriptDelegate>(Object.Get()); ASSERT_THAT(IsTrue(Native->IsBound()));
        struct FParameters { int32 Value; int32 ReturnValue = MIN_int32; } Parameters{41};
        Native->ProcessDelegate<UObject>(&Parameters); ASSERT_THAT(AreEqual(42, Parameters.ReturnValue));
        Native->BindUFunction(Object.Get(), TEXT("AddHundred"));
        int32 Result = MIN_int32; ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Run"), 7, Result), *Fixture.Error));
        ASSERT_THAT(AreEqual(107, Result));
        UFunction* Clear = Object->FindFunction(TEXT("Clear")); ASSERT_THAT(IsNotNull(Clear)); Object->ProcessEvent(Clear, nullptr);
        ASSERT_THAT(IsFalse(Native->IsBound()));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }
    TEST_METHOD(DynamicMulticastPropertySharesNativeListenersAndClear)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRuntimeChanged, int, Value);
class URuntimeMulticastDelegateProbe
{
    UPROPERTY(BlueprintAssignable) FRuntimeChanged Changed;
    UPROPERTY() int First;
    UPROPERTY() int Second;
    UFUNCTION() void RecordFirst(int Value) { First = Value; }
    UFUNCTION() void RecordSecond(int Value) { Second = Value + 10; }
    UFUNCTION() void Bind(const FName& Name) { Changed.AddDynamic(this, Name); }
    UFUNCTION() void Fire(int Value) { Changed.Broadcast(Value); }
    UFUNCTION() void Clear() { Changed.Clear(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeMulticastDelegateProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        auto* Property = FindFProperty<FMulticastInlineDelegateProperty>(Class, TEXT("Changed")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(Property->SignatureFunction)); ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_BlueprintAssignable)));
        ASSERT_THAT(AreEqual(int32(sizeof(FMulticastScriptDelegate)), Property->GetSize()));
        ASSERT_THAT(IsTrue(Fixture.Bind(Object.Get(), TEXT("Bind"), TEXT("RecordFirst")), *Fixture.Error));
        auto* Native = Property->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Object.Get());
        FScriptDelegate Second; Second.BindUFunction(Object.Get(), TEXT("RecordSecond")); Native->AddUnique(Second);
        ASSERT_THAT(IsTrue(Fixture.Fire(Object.Get(), 7), *Fixture.Error));
        ASSERT_THAT(AreEqual(7, Fixture.Read(Object.Get(), TEXT("First")))); ASSERT_THAT(AreEqual(17, Fixture.Read(Object.Get(), TEXT("Second"))));
        struct FParameters { int32 Value; } Parameters{9}; Native->ProcessDelegate<UObject>(&Parameters);
        ASSERT_THAT(AreEqual(9, Fixture.Read(Object.Get(), TEXT("First")))); ASSERT_THAT(AreEqual(19, Fixture.Read(Object.Get(), TEXT("Second"))));
        UFunction* Clear = Object->FindFunction(TEXT("Clear")); ASSERT_THAT(IsNotNull(Clear)); Object->ProcessEvent(Clear, nullptr);
        ASSERT_THAT(IsFalse(Native->IsBound()));
        ASSERT_THAT(IsTrue(Fixture.Fire(Object.Get(), 11), *Fixture.Error));
        ASSERT_THAT(AreEqual(9, Fixture.Read(Object.Get(), TEXT("First")))); ASSERT_THAT(AreEqual(19, Fixture.Read(Object.Get(), TEXT("Second"))));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }
    TEST_METHOD(BlueprintEventUsesItsScriptDefaultImplementation)
    {
        FRuntimeEventDispatchFixture Fixture; const bool Started = Fixture.Start(BlueprintEventSource);
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeBlueprintEventProbe")); ASSERT_THAT(IsNotNull(Class));
        UFunction* Event = Class->FindFunctionByName(TEXT("Compute")); ASSERT_THAT(IsNotNull(Event));
        ASSERT_THAT(IsTrue(Event->HasAnyFunctionFlags(FUNC_BlueprintEvent)));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        int32 Result = MIN_int32;
        ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Compute"), 7, Result), *Fixture.Error)); ASSERT_THAT(AreEqual(12, Result));
        ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Run"), 7, Result), *Fixture.Error)); ASSERT_THAT(AreEqual(12, Result));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }
    TEST_METHOD(BlueprintOverrideIsReachedFromAScriptEventCall)
    {
        FRuntimeEventDispatchFixture Fixture; const bool Started = Fixture.Start(BlueprintEventSource);
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Parent = Fixture.Runtime.FindScriptClass(TEXT("URuntimeBlueprintEventProbe")); ASSERT_THAT(IsNotNull(Parent));
        TStrongObjectPtr<UBlueprint> Blueprint(MakeConstantOverride(Parent, Fixture.Error));
        ASSERT_THAT(IsTrue(Blueprint.IsValid(), *Fixture.Error));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass));
        int32 Result = MIN_int32;
        ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Compute"), 7, Result), *Fixture.Error)); ASSERT_THAT(AreEqual(91, Result));
        ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Run"), 7, Result), *Fixture.Error)); ASSERT_THAT(AreEqual(91, Result));
        Object.Reset(); Blueprint.Reset(); CollectGarbage(RF_NoFlags, true); Fixture.Runtime.Stop();
    }
    TEST_METHOD(NoArgumentVoidEventUpdatesInstance)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeVoidEventProbe
{
    UPROPERTY() int Count = 0;
    UFUNCTION(BlueprintEvent) void Signal() { Count += 1; }
    UFUNCTION() int Run(int Value) { Signal(); Signal(); return Count + Value; }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeVoidEventProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Signal = Class->FindFunctionByName(TEXT("Signal")); ASSERT_THAT(IsNotNull(Signal));
        Object->ProcessEvent(Signal, nullptr);
        int32 Result = 0; ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Run"), 7, Result), *Fixture.Error));
        ASSERT_THAT(AreEqual(10, Result)); ASSERT_THAT(AreEqual(3, Fixture.Read(Object.Get(), TEXT("Count"))));
    }

    TEST_METHOD(NestedEventsKeepIndependentArgumentsAndReturnValues)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeNestedEventProbe
{
    UPROPERTY() int Count = 0;
    UFUNCTION(BlueprintEvent)
    int Compute(int Value) { Count += 1; if (Value == 0) return 3; return Compute(Value - 1) + 2; }
    UFUNCTION() int Run(int Value) { return Compute(Value); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeNestedEventProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        int32 Result = 0; ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Run"), 5, Result), *Fixture.Error));
        ASSERT_THAT(AreEqual(13, Result)); ASSERT_THAT(AreEqual(6, Fixture.Read(Object.Get(), TEXT("Count"))));
        ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Compute"), 2, Result), *Fixture.Error));
        ASSERT_THAT(AreEqual(7, Result)); ASSERT_THAT(AreEqual(9, Fixture.Read(Object.Get(), TEXT("Count"))));
    }

    TEST_METHOD(ConstStringInputAndMutableReferenceSurviveEventDispatch)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeStringEventProbe
{
    UFUNCTION(BlueprintEvent)
    FString Format(const FString& Prefix, int& Value) { Value += 5; FString Result = Prefix; Result.Append(" done"); return Result; }
    UFUNCTION() int Run(int Input)
    {
        int Value = Input;
        FString Result = Format("event", Value);
        return Value + Result.Len();
    }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeStringEventProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        int32 Result = 0; ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Run"), 7, Result), *Fixture.Error));
        ASSERT_THAT(AreEqual(22, Result));
        UFunction* Format = Class->FindFunctionByName(TEXT("Format")); ASSERT_THAT(IsNotNull(Format));
        FStructOnScope Parameters(Format);
        auto* Prefix = FindFProperty<FStrProperty>(Format, TEXT("Prefix")); ASSERT_THAT(IsNotNull(Prefix));
        auto* Value = FindFProperty<FIntProperty>(Format, TEXT("Value")); ASSERT_THAT(IsNotNull(Value));
        auto* Return = CastField<FStrProperty>(Format->GetReturnProperty()); ASSERT_THAT(IsNotNull(Return));
        Prefix->SetPropertyValue_InContainer(Parameters.GetStructMemory(), TEXT("native"));
        Value->SetPropertyValue_InContainer(Parameters.GetStructMemory(), 20);
        Object->ProcessEvent(Format, Parameters.GetStructMemory());
        ASSERT_THAT(AreEqual(25, Value->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
        ASSERT_THAT(AreEqual(FString(TEXT("native done")), Return->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
    }

    TEST_METHOD(ObjectEventPreservesIdentityAndNull)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeObjectEventProbe
{
    UFUNCTION(BlueprintEvent) UObject Echo(UObject Value) { return Value; }
    UFUNCTION() UObject Run(UObject Value) { return Echo(Value); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeObjectEventProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Run = Class->FindFunctionByName(TEXT("Run")); ASSERT_THAT(IsNotNull(Run));
        auto* Input = FindFProperty<FObjectPropertyBase>(Run, TEXT("Value")); ASSERT_THAT(IsNotNull(Input));
        auto* Return = CastField<FObjectPropertyBase>(Run->GetReturnProperty()); ASSERT_THAT(IsNotNull(Return));
        FStructOnScope Parameters(Run);
        Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Object.Get());
        Object->ProcessEvent(Run, Parameters.GetStructMemory());
        ASSERT_THAT(AreEqual(Object.Get(), Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory())));
        Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), nullptr);
        Object->ProcessEvent(Run, Parameters.GetStructMemory());
        ASSERT_THAT(IsNull(Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory())));
    }

    TEST_METHOD(ArrayEventReturnIsIndependentOfItsConstInput)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeArrayEventProbe
{
    UFUNCTION(BlueprintEvent)
    TArray<int> Extend(const TArray<int>& Values) { TArray<int> Copy = Values; Copy.Add(9); return Copy; }
    UFUNCTION() int Run(int Value)
    {
        TArray<int> Values; Values.Add(Value);
        TArray<int> Changed = Extend(Values);
        if (Values.Num() != 1) return -1;
        return Changed[0] + Changed[1];
    }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeArrayEventProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        int32 Result = 0; ASSERT_THAT(IsTrue(Fixture.Call(Object.Get(), TEXT("Run"), 7, Result), *Fixture.Error));
        ASSERT_THAT(AreEqual(16, Result));
    }

    TEST_METHOD(StoppingAnotherRuntimeDoesNotChangeEventDispatch)
    {
        FRuntimeEventDispatchFixture First, Second;
        ASSERT_THAT(IsTrue(First.Start(BlueprintEventSource), *First.Error));
        ASSERT_THAT(IsTrue(Second.Start(BlueprintEventSource), *Second.Error));
        UClass* Class = Second.Runtime.FindScriptClass(TEXT("URuntimeBlueprintEventProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        First.Runtime.Stop();
        int32 Result = 0; ASSERT_THAT(IsTrue(Second.Call(Object.Get(), TEXT("Run"), 8, Result), *Second.Error));
        ASSERT_THAT(AreEqual(13, Result));
    }
    TEST_METHOD(DoublePrecisionArgumentAndReturnUseCompleteStorage)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeDoubleEventProbe
{
    UFUNCTION(BlueprintEvent) float64 Scale(float64 Value) { return Value * 2.5; }
    UFUNCTION() float64 Run(float64 Value) { return Scale(Value); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeDoubleEventProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Run = Class->FindFunctionByName(TEXT("Run")); ASSERT_THAT(IsNotNull(Run));
        auto* Input = FindFProperty<FDoubleProperty>(Run, TEXT("Value")); ASSERT_THAT(IsNotNull(Input));
        auto* Return = CastField<FDoubleProperty>(Run->GetReturnProperty()); ASSERT_THAT(IsNotNull(Return));
        FStructOnScope Parameters(Run);
        Input->SetPropertyValue_InContainer(Parameters.GetStructMemory(), 3.25);
        Object->ProcessEvent(Run, Parameters.GetStructMemory());
        ASSERT_THAT(IsNear(8.125, Return->GetPropertyValue_InContainer(Parameters.GetStructMemory()), 1.e-9));
    }

    TEST_METHOD(BooleanArgumentAndReturnUseReflectedValues)
    {
        FRuntimeEventDispatchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeBooleanEventProbe
{
    UFUNCTION(BlueprintEvent) bool Negate(bool Value) { return !Value; }
    UFUNCTION() bool Run(bool Value) { return Negate(Value); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeBooleanEventProbe")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Run = Class->FindFunctionByName(TEXT("Run")); ASSERT_THAT(IsNotNull(Run));
        auto* Input = FindFProperty<FBoolProperty>(Run, TEXT("Value")); ASSERT_THAT(IsNotNull(Input));
        auto* Return = CastField<FBoolProperty>(Run->GetReturnProperty()); ASSERT_THAT(IsNotNull(Return));
        FStructOnScope Parameters(Run);
        Input->SetPropertyValue_InContainer(Parameters.GetStructMemory(), true);
        Object->ProcessEvent(Run, Parameters.GetStructMemory());
        ASSERT_THAT(IsFalse(Return->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
        Input->SetPropertyValue_InContainer(Parameters.GetStructMemory(), false);
        Object->ProcessEvent(Run, Parameters.GetStructMemory());
        ASSERT_THAT(IsTrue(Return->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
    }
};
#endif
