#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_definitions.h"
#include "as_property.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeReloadExecutionTests
{
    struct FReloadExecutionFixture
    {
        FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/reload-execution")/Id);
        FAngelscriptRuntime Runtime;
        bool Write(const FString& Code)
        {
            return IFileManager::Get().MakeDirectory(*Root,true)
                && FFileHelper::SaveStringToFile(Code,*(Root/TEXT("Execution.as")));
        }
        bool Start(const FString& Code)
        {
            if (!Write(Code)) return false;
            FAngelscriptRuntimeStartupRequest Request{true,true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASReloadExecution_")+Id;
            Runtime.Start(Request);
            return Runtime.IsReady();
        }
        static FString Code(const FString& Initializer=TEXT(""),const FString& Constructor=TEXT("Value = 1;"),
            const FString& Defaults=TEXT("return 3;"),const FString& Expression=TEXT("Value + MutableSeed"))
        {
            return TEXT("int MutableSeed = 7; int Zero = 0;\n")+Initializer+TEXT("\nint DefaultSeed() { ")+Defaults+TEXT(" }\n")
                +TEXT("class UReloadExecutionProbe : UObject {\n UPROPERTY() int Value = 0;\n")
                +TEXT(" UReloadExecutionProbe() { ")+Constructor+TEXT(" }\n default Value = DefaultSeed();\n")
                +TEXT(" UFUNCTION() int Read() { return ")+Expression+TEXT("; }\n")
                +TEXT(" UFUNCTION() void SetSeed(int NewValue) { MutableSeed = NewValue; }\n}\n");
        }
    };
    static int32 Read(UObject* Object,UFunction* Function)
    { int32 Result=-999; if (Object && Function) Object->ProcessEvent(Function,&Result); return Result; }
    static void SetSeed(UObject* Object,int32 Seed)
    { if (UFunction* Function=Object->FindFunction(TEXT("SetSeed"))) Object->ProcessEvent(Function,&Seed); }
    static bool HasGlobal(FAngelscriptRuntime& Runtime,const TCHAR* Name)
    {
        auto* Engine=static_cast<asCScriptEngine*>(Runtime.GetScriptEngine());
        for (const asCDefinitions* Set : Engine->GetRegisteredDefinitions())
            for (const asCGlobalProperty* Global : Set->GetGlobals())
                if (FString(UTF8_TO_TCHAR(Global->name.AddressOf()))==Name) return true;
        return false;
    }
    struct FExistingProbe
    {
        asIScriptEngine* Engine;
        UClass* Class;
        UASFunction* Function;
        FIntProperty* Property;
        TStrongObjectPtr<UObject> Object;
        explicit FExistingProbe(FAngelscriptRuntime& Runtime)
            : Engine(Runtime.GetScriptEngine()),Class(Runtime.FindScriptClass(TEXT("UReloadExecutionProbe"))),
              Function(Class?Cast<UASFunction>(Class->FindFunctionByName(TEXT("Read"))):nullptr),
              Property(Class?FindFProperty<FIntProperty>(Class,TEXT("Value")):nullptr),
              Object(Class?NewObject<UObject>(GetTransientPackage(),Class):nullptr)
        { if (Property && Object) Property->SetPropertyValue_InContainer(Object.Get(),42); if (Object) SetSeed(Object.Get(),20); }
    };
}
using namespace AngelscriptRuntimeReloadExecutionTests;

TEST_CLASS_WITH_FLAGS(ReloadExecution,"Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    void ExpectKnownExecutionLogs()
    {
        // Both failure paths must actually throw. In UE, zero occurrences means
        // one or more matches; alternate the known stack/section lines so this
        // helper never requires a defaults frame in the constructor-only case.
        TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"),EAutomationExpectedErrorFlags::Exact,0);
        TestRunner->AddExpectedError(TEXT("^Angelscript: (Execution|  (void )?UReloadExecutionProbe::(UReloadExecutionProbe|__InitDefaults)\\(\\) \\| Line [0-9]+ \\| Col [0-9]+|  int DefaultSeed\\(\\) \\| Line [0-9]+ \\| Col [0-9]+)?$"),EAutomationExpectedErrorFlags::Contains,0);
    }
    void CheckRetained(FReloadExecutionFixture& Fixture,FExistingProbe& Probe)
    {
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Probe.Engine==Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(Probe.Class==Fixture.Runtime.FindScriptClass(TEXT("UReloadExecutionProbe"))));
        ASSERT_THAT(IsTrue(Probe.Function==Probe.Class->FindFunctionByName(TEXT("Read"))));
        ASSERT_THAT(AreEqual(42,Probe.Property->GetPropertyValue_InContainer(Probe.Object.Get())));
        ASSERT_THAT(AreEqual(3,Probe.Property->GetPropertyValue_InContainer(Probe.Class->GetDefaultObject())));
        ASSERT_THAT(AreEqual(62,Read(Probe.Object.Get(),Probe.Function)));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")),*Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Execution.as")),*Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(uint32(1),Fixture.Runtime.GetNativeEngineCreateCount()));
        ASSERT_THAT(AreEqual(uint32(0),Fixture.Runtime.GetNativeEngineReleaseCount()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void CheckRetry(FReloadExecutionFixture& Fixture,FExistingProbe& Probe)
    {
        ASSERT_THAT(IsTrue(Fixture.Write(FReloadExecutionFixture::Code(TEXT(""),TEXT("Value = 8;"),TEXT("return 5;"),TEXT("Value + MutableSeed + 100")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,Fixture.Runtime.ReloadSources(),*Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().IsEmpty()));
        ASSERT_THAT(IsTrue(Probe.Engine==Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(Probe.Class==Fixture.Runtime.FindScriptClass(TEXT("UReloadExecutionProbe"))));
        ASSERT_THAT(AreEqual(42,Probe.Property->GetPropertyValue_InContainer(Probe.Object.Get())));
        ASSERT_THAT(AreEqual(162,Read(Probe.Object.Get(),Probe.Function)));
        TStrongObjectPtr<UObject> Fresh(NewObject<UObject>(GetTransientPackage(),Probe.Class));
        ASSERT_THAT(IsNotNull(Fresh.Get()));
        ASSERT_THAT(AreEqual(5,Probe.Property->GetPropertyValue_InContainer(Fresh.Get())));
        ASSERT_THAT(AreEqual(125,Read(Fresh.Get(),Probe.Function)));
        ASSERT_THAT(AreEqual(uint32(1),Fixture.Runtime.GetNativeEngineCreateCount()));
        TestRunner->AddInfo(TEXT("Reload execution recovery: sameEngine=1 sameClass=1 existingValue=42 mutableGlobal=20 freshDefaults=5 oldCall=62 newCall=162 freshCall=125 retiredCandidate=1 ambientEngine=0"));
    }
public:
    TEST_METHOD(GlobalInitializerExceptionRetainsGenerationAndCanRetry)
    {
        FReloadExecutionFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(FReloadExecutionFixture::Code()),*Fixture.Runtime.GetDiagnostic()));
        FExistingProbe Probe(Fixture.Runtime);
        ASSERT_THAT(IsNotNull(Probe.Object.Get()));
        ASSERT_THAT(AreEqual(62,Read(Probe.Object.Get(),Probe.Function)));
        ASSERT_THAT(IsTrue(Fixture.Write(FReloadExecutionFixture::Code(TEXT("int Broken = 100 / Zero;"),TEXT("Value = 1;"),TEXT("return 3;"),TEXT("Value + MutableSeed + 100")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed,Fixture.Runtime.ReloadSources(),TEXT("A throwing global initializer must reject the reload candidate")));
        CheckRetained(Fixture,Probe);
        ASSERT_THAT(IsFalse(HasGlobal(Fixture.Runtime,TEXT("Broken"))));
        CheckRetry(Fixture,Probe);
    }
    TEST_METHOD(NativeGlobalsBeforeExceptionAreRemovedAndRetryConstructsFreshValues)
    {
        FReloadExecutionFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(FReloadExecutionFixture::Code()),*Fixture.Runtime.GetDiagnostic()));
        FExistingProbe Probe(Fixture.Runtime);
        ASSERT_THAT(IsTrue(Fixture.Write(FReloadExecutionFixture::Code(TEXT("FString CandidateText = \"candidate\"; TArray<int> CandidateValues; int Broken = 100 / Zero;")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed,Fixture.Runtime.ReloadSources()));
        CheckRetained(Fixture,Probe);
        ASSERT_THAT(IsFalse(HasGlobal(Fixture.Runtime,TEXT("CandidateText"))));
        ASSERT_THAT(IsFalse(HasGlobal(Fixture.Runtime,TEXT("CandidateValues"))));
        ASSERT_THAT(IsFalse(HasGlobal(Fixture.Runtime,TEXT("Broken"))));
        ASSERT_THAT(IsTrue(Fixture.Write(FReloadExecutionFixture::Code(TEXT("FString CandidateText = \"ready\"; TArray<int> CandidateValues;"),TEXT("Value = 1;"),TEXT("return 3;"),TEXT("Value + MutableSeed + CandidateText.Len()")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,Fixture.Runtime.ReloadSources(),*Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(67,Read(Probe.Object.Get(),Probe.Function)));
        ASSERT_THAT(IsTrue(HasGlobal(Fixture.Runtime,TEXT("CandidateText"))));
        ASSERT_THAT(IsTrue(HasGlobal(Fixture.Runtime,TEXT("CandidateValues"))));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().IsEmpty()));
    }
    TEST_METHOD(ConstructorExceptionKeepsLiveAndBlueprintObjectsAndCanRetry)
    {
        ExpectKnownExecutionLogs();
        FReloadExecutionFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(FReloadExecutionFixture::Code()),*Fixture.Runtime.GetDiagnostic()));
        FExistingProbe Probe(Fixture.Runtime);
        TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(Probe.Class,GetTransientPackage(),
            FName(*(TEXT("BP_Execution_")+Fixture.Id)),BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass()));
        ASSERT_THAT(IsNotNull(Blueprint.Get()));
        FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
        TStrongObjectPtr<UObject> Child(NewObject<UObject>(GetTransientPackage(),Blueprint->GeneratedClass));
        Probe.Property->SetPropertyValue_InContainer(Child.Get(),51);
        ASSERT_THAT(IsTrue(Fixture.Write(FReloadExecutionFixture::Code(TEXT(""),TEXT("int FailureZero = 0; Value = 100 / FailureZero;"),TEXT("return 3;"),TEXT("Value + MutableSeed + 100")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed,Fixture.Runtime.ReloadSources()));
        CheckRetained(Fixture,Probe);
        ASSERT_THAT(AreEqual(51,Probe.Property->GetPropertyValue_InContainer(Child.Get())));
        ASSERT_THAT(AreEqual(71,Read(Child.Get(),Probe.Function)));
        CheckRetry(Fixture,Probe);
        ASSERT_THAT(AreEqual(151+20,Read(Child.Get(),Probe.Function)));
    }
    TEST_METHOD(DefaultsCalleeExceptionRetainsPublishedDefaultsAndCanRetry)
    {
        ExpectKnownExecutionLogs();
        FReloadExecutionFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(FReloadExecutionFixture::Code()),*Fixture.Runtime.GetDiagnostic()));
        FExistingProbe Probe(Fixture.Runtime);
        ASSERT_THAT(IsTrue(Fixture.Write(FReloadExecutionFixture::Code(TEXT(""),TEXT("Value = 1;"),TEXT("int FailureZero = 0; return 100 / FailureZero;"),TEXT("Value + MutableSeed + 100")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed,Fixture.Runtime.ReloadSources()));
        CheckRetained(Fixture,Probe);
        CheckRetry(Fixture,Probe);
    }
    TEST_METHOD(SuccessfulReloadKeepsMutableGlobalAndExistingFields)
    {
        FReloadExecutionFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(FReloadExecutionFixture::Code()),*Fixture.Runtime.GetDiagnostic()));
        FExistingProbe Probe(Fixture.Runtime);
        ASSERT_THAT(AreEqual(62,Read(Probe.Object.Get(),Probe.Function)));
        CheckRetry(Fixture,Probe);
        Fixture.Runtime.Stop();
        ASSERT_THAT(IsNull(Probe.Function->ScriptFunction));
        ASSERT_THAT(AreEqual(uint32(1),Fixture.Runtime.GetNativeEngineReleaseCount()));
    }

    TEST_METHOD(ConstructorBodiesRefreshUnmodifiedInstancesAndKeepUserValues)
    {
        FReloadExecutionFixture Fixture;
        const FString Initial = TEXT(
            "int ConstructorCount = 0;\n"
            "class UReloadConstructorProbe : UObject {\n"
            " UPROPERTY() int Value = 0;\n"
            " UReloadConstructorProbe() { ConstructorCount += 1; Value = 1; }\n"
            " UFUNCTION() int Read() { return Value; }\n}\n");
        ASSERT_THAT(IsTrue(Fixture.Start(Initial), *Fixture.Runtime.GetDiagnostic()));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("UReloadConstructorProbe"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Function = Class->FindFunctionByName(TEXT("Read"));
        auto* Property = FindFProperty<FIntProperty>(Class, TEXT("Value"));
        ASSERT_THAT(IsNotNull(Function));
        ASSERT_THAT(IsNotNull(Property));
        TStrongObjectPtr<UObject> Plain(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UObject> Changed(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(IsNotNull(Plain.Get()));
        ASSERT_THAT(IsNotNull(Changed.Get()));
        ASSERT_THAT(AreEqual(1, Read(Plain.Get(), Function)));
        ASSERT_THAT(AreEqual(1, Property->GetPropertyValue_InContainer(Class->GetDefaultObject())));
        Property->SetPropertyValue_InContainer(Changed.Get(), 42);
        auto* AsClass = Cast<UASClass>(Class);
        ASSERT_THAT(IsNotNull(AsClass));
        auto* Type = static_cast<asCObjectType*>(AsClass->ScriptTypePtr);
        ASSERT_THAT(IsNotNull(Type));
        int32 MetadataConstructors = 0;
        for (asUINT Index = 0; Index < Type->metadataBehaviours.GetLength(); ++Index)
        {
            const auto& Behaviour = Type->metadataBehaviours[Index];
            if (Behaviour.kind == asBEHAVE_CONSTRUCT && Behaviour.function && Behaviour.function->GetParamCount() == 0)
                ++MetadataConstructors;
        }
        TestRunner->AddInfo(FString::Printf(TEXT("Reload constructor metadata: legacyId=%d metadataDefaultCtors=%d boundClassConstructor=%d"),
            Type->beh.construct, MetadataConstructors, AsClass->ConstructFunction != nullptr));
        ASSERT_THAT(IsTrue(Fixture.Write(Initial.Replace(TEXT("Value = 1;"), TEXT("Value = 8;")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied, Fixture.Runtime.ReloadSources(), *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Class == Fixture.Runtime.FindScriptClass(TEXT("UReloadConstructorProbe"))));
        ASSERT_THAT(IsTrue(Function == Class->FindFunctionByName(TEXT("Read"))));
        ASSERT_THAT(AreEqual(8, Read(Plain.Get(), Function), TEXT("An unmodified instance must execute the replacement constructor")));
        ASSERT_THAT(AreEqual(42, Read(Changed.Get(), Function), TEXT("A user-modified field survives constructor refresh")));
        ASSERT_THAT(AreEqual(8, Property->GetPropertyValue_InContainer(Class->GetDefaultObject())));
        TStrongObjectPtr<UObject> Fresh(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(IsNotNull(Fresh.Get()));
        ASSERT_THAT(AreEqual(8, Read(Fresh.Get(), Function)));
        TestRunner->AddInfo(TEXT("Reload constructor refresh: unmodified=8 userValue=42 cdo=8 fresh=8 sameClass=1 sameFunction=1"));
    }

    TEST_METHOD(DefaultsRefreshUnmodifiedObjectsAndPreserveBlueprintOverrides)
    {
        FReloadExecutionFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(FReloadExecutionFixture::Code()), *Fixture.Runtime.GetDiagnostic()));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("UReloadExecutionProbe"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FIntProperty>(Class, TEXT("Value"));
        ASSERT_THAT(IsNotNull(Property));
        TStrongObjectPtr<UObject> Plain(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UObject> Changed(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(3, Property->GetPropertyValue_InContainer(Plain.Get())));
        Property->SetPropertyValue_InContainer(Changed.Get(), 42);
        TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(Class, GetTransientPackage(),
            FName(*(TEXT("BP_Defaults_") + Fixture.Id)), BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass()));
        ASSERT_THAT(IsNotNull(Blueprint.Get()));
        FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
        UClass* ChildClass = Blueprint->GeneratedClass;
        ASSERT_THAT(IsNotNull(ChildClass));
        Property->SetPropertyValue_InContainer(ChildClass->GetDefaultObject(), 9);
        TStrongObjectPtr<UObject> Child(NewObject<UObject>(GetTransientPackage(), ChildClass));
        TStrongObjectPtr<UObject> ChangedChild(NewObject<UObject>(GetTransientPackage(), ChildClass));
        ASSERT_THAT(AreEqual(9, Property->GetPropertyValue_InContainer(Child.Get())));
        Property->SetPropertyValue_InContainer(ChangedChild.Get(), 51);
        ASSERT_THAT(IsTrue(Fixture.Write(FReloadExecutionFixture::Code(TEXT(""), TEXT("Value = 8;"), TEXT("return 5;")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied, Fixture.Runtime.ReloadSources(), *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Class == Fixture.Runtime.FindScriptClass(TEXT("UReloadExecutionProbe"))));
        ASSERT_THAT(AreEqual(5, Property->GetPropertyValue_InContainer(Class->GetDefaultObject())));
        ASSERT_THAT(AreEqual(5, Property->GetPropertyValue_InContainer(Plain.Get())));
        ASSERT_THAT(AreEqual(42, Property->GetPropertyValue_InContainer(Changed.Get())));
        ASSERT_THAT(AreEqual(9, Property->GetPropertyValue_InContainer(ChildClass->GetDefaultObject())));
        ASSERT_THAT(AreEqual(9, Property->GetPropertyValue_InContainer(Child.Get())));
        ASSERT_THAT(AreEqual(51, Property->GetPropertyValue_InContainer(ChangedChild.Get())));
        TStrongObjectPtr<UObject> Fresh(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UObject> FreshChild(NewObject<UObject>(GetTransientPackage(), ChildClass));
        ASSERT_THAT(AreEqual(5, Property->GetPropertyValue_InContainer(Fresh.Get())));
        ASSERT_THAT(AreEqual(9, Property->GetPropertyValue_InContainer(FreshChild.Get())));
        TestRunner->AddInfo(TEXT("Reload defaults refresh: plain=5 user=42 cdo=5 blueprintCdo=9 blueprintInstance=9 blueprintUser=51 fresh=5 freshBlueprint=9"));
    }

    TEST_METHOD(FailedGlobalInitializerRestoresExistingObjectPrivateValuesAndReferences)
    {
        FReloadExecutionFixture Fixture;
        const FString Initial = TEXT(
            "int Zero = 0;\n"
            "class UReloadSideEffectProbe : UObject {\n"
            " UPROPERTY() int Value = 3;\n"
            " private FString HiddenText = \"initial\";\n"
            " private TArray<int> HiddenValues;\n"
            " private UObject Reference;\n"
            " UFUNCTION() void Arm(UObject Other) { Value = 42; HiddenText = \"retained\"; HiddenValues.Add(7); HiddenValues.Add(11); Reference = Other; SavedTarget = this; }\n"
            " void Corrupt() { Value = 99; HiddenText = \"bad\"; HiddenValues.Empty(); Reference = nullptr; }\n"
            " UFUNCTION() bool IsRetained() { return Value == 42 && HiddenText == \"retained\" && HiddenValues.Num() == 2 && HiddenValues[0] == 7 && HiddenValues[1] == 11 && Reference != nullptr; }\n"
            " UFUNCTION() int Version() { return 1; }\n"
            "}\n"
            "UReloadSideEffectProbe SavedTarget;\n"
            "int Mutate() { SavedTarget.Corrupt(); return 4; }\n");
        ASSERT_THAT(IsTrue(Fixture.Start(Initial), *Fixture.Runtime.GetDiagnostic()));
        asIScriptEngine* Engine = Fixture.Runtime.GetScriptEngine();
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("UReloadSideEffectProbe"));
        ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UObject> Referent(NewObject<UObject>(GetTransientPackage(), Class));
        TWeakObjectPtr<UObject> WeakReferent(Referent.Get());
        auto* Value = FindFProperty<FIntProperty>(Class, TEXT("Value"));
        UFunction* Arm = Class->FindFunctionByName(TEXT("Arm"));
        UFunction* Check = Class->FindFunctionByName(TEXT("IsRetained"));
        UFunction* Version = Class->FindFunctionByName(TEXT("Version"));
        ASSERT_THAT(IsNotNull(Value));
        ASSERT_THAT(IsNotNull(Arm));
        ASSERT_THAT(IsNotNull(Check));
        ASSERT_THAT(IsNotNull(Version));
        struct { UObject* Other; } Params{Referent.Get()};
        Probe->ProcessEvent(Arm, &Params);
        auto HasRetainedValues = [&]() { bool Result = false; Probe->ProcessEvent(Check, &Result); return Result; };
        ASSERT_THAT(IsTrue(HasRetainedValues()));
        ASSERT_THAT(AreEqual(1, Read(Probe.Get(), Version)));
        Referent.Reset();
        const FString Broken = Initial.Replace(TEXT("return 1;"), TEXT("return 2;"))
            + TEXT("int CandidateMutation = Mutate(); int Broken = 100 / Zero;\n");
        ASSERT_THAT(IsTrue(Fixture.Write(Broken)));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed, Fixture.Runtime.ReloadSources()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Engine == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(Class == Fixture.Runtime.FindScriptClass(TEXT("UReloadSideEffectProbe"))));
        ASSERT_THAT(AreEqual(42, Value->GetPropertyValue_InContainer(Probe.Get()), TEXT("Rejected global execution must restore the existing reflected field")));
        ASSERT_THAT(IsTrue(HasRetainedValues(), TEXT("Rejected global execution must restore private native values and references")));
        ASSERT_THAT(AreEqual(1, Read(Probe.Get(), Version)));
        ASSERT_THAT(IsFalse(HasGlobal(Fixture.Runtime, TEXT("CandidateMutation"))));
        ASSERT_THAT(IsFalse(HasGlobal(Fixture.Runtime, TEXT("Broken"))));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(WeakReferent.IsValid()));
        ASSERT_THAT(IsTrue(Fixture.Write(Initial.Replace(TEXT("return 1;"), TEXT("return 3;")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied, Fixture.Runtime.ReloadSources(), *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(HasRetainedValues()));
        ASSERT_THAT(AreEqual(3, Read(Probe.Get(), Version)));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(WeakReferent.IsValid()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineCreateCount()));
        TestRunner->AddInfo(TEXT("Reload object rollback: reflected=42 privateString=retained privateArray=2 referenceAlive=1 sameEngine=1 oldVersion=1 retryVersion=3 candidateGlobalsRemoved=1"));
    }

};
#endif
