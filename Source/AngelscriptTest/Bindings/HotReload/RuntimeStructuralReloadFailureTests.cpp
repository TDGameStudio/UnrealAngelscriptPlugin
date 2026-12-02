#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeStructuralReloadFailureTests
{
    struct FStructuralFailureFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/structural-failures") / Id);
        FAngelscriptRuntime Runtime;
        bool Write(const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("Failure.as")));
        }
        bool Start(const FString& Source)
        {
            if (!Write(Source)) return false;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASStructuralFailure_") + Id;
            Runtime.Start(Request);
            return Runtime.IsReady();
        }
        static FString Code(bool Changed = false, bool GlobalFailure = false, bool DefaultFailure = false)
        {
            return FString(TEXT("int Zero = 0;\nint Trigger() { return 100 / Zero; }\n"))
                + (GlobalFailure ? TEXT("int Candidate = Trigger();\n") : TEXT(""))
                + TEXT("int DefaultSeed() { ") + (DefaultFailure ? TEXT("return Trigger();") : Changed ? TEXT("return 5;") : TEXT("return 3;"))
                + TEXT(" }\nclass UStructuralFailureProbe : UObject {\n UPROPERTY() int Value = 0;\n")
                + (Changed ? TEXT(" UPROPERTY() int Added = 5;\n") : TEXT(""))
                + TEXT(" default Value = DefaultSeed();\n UFUNCTION() int Read() { return Value")
                + (Changed ? TEXT(" + 100") : TEXT("")) + TEXT("; }\n}\n");
        }
    };
}
using namespace AngelscriptRuntimeStructuralReloadFailureTests;

// Compatible-reload rollback tests do not prove this path: adding a reflected
// field forces new UClass/CDO materialization before UE object replacement.
TEST_CLASS_WITH_FLAGS(StructuralReloadFailure, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    void Verify(bool GlobalFailure)
    {
        FStructuralFailureFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(FStructuralFailureFixture::Code()), *Fixture.Runtime.GetDiagnostic()));
        UClass* OldClass = Fixture.Runtime.FindScriptClass(TEXT("UStructuralFailureProbe"));
        ASSERT_THAT(IsNotNull(OldClass));
        FIntProperty* Value = FindFProperty<FIntProperty>(OldClass, TEXT("Value"));
        ASSERT_THAT(IsNotNull(Value));
        ASSERT_THAT(AreEqual(3, Value->GetPropertyValue_InContainer(OldClass->GetDefaultObject())));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), OldClass));
        ASSERT_THAT(IsNotNull(Object.Get()));
        UObject* OldObject = Object.Get();
        Value->SetPropertyValue_InContainer(Object.Get(), 42);
        UFunction* OldRead = OldClass->FindFunctionByName(TEXT("Read"));
        ASSERT_THAT(IsNotNull(OldRead));
        auto* Sdk = Fixture.Runtime.GetScriptEngine();
        const FString OldClassPath = OldClass->GetPathName();
        const FString OldObjectPath = Object->GetPathName();
        // Global initialization returns structured diagnostics without VM stack logs.
        // CDO default exceptions also emit the known execution exception frames.
        if (!GlobalFailure)
        {
            TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 0);
            TestRunner->AddExpectedError(TEXT("^Angelscript: (Failure|  (int (Trigger|DefaultSeed)\\(\\)|(?:void )?UStructuralFailureProbe::(UStructuralFailureProbe|__InitDefaults)\\(\\)) \\| Line [0-9]+ \\| Col [0-9]+)?$"), EAutomationExpectedErrorFlags::Contains, 0);
        }
        ASSERT_THAT(IsTrue(Fixture.Write(FStructuralFailureFixture::Code(true, GlobalFailure, !GlobalFailure))));
        TestRunner->AddInfo(GlobalFailure ? TEXT("Structural failure candidate: global initializer with added reflected field") : TEXT("Structural failure candidate: default body with added reflected field"));
        const auto Result = Fixture.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        TestRunner->AddInfo(FString::Printf(TEXT("Structural failure outcome: global=%d result=%d sameClass=%d ready=%d diagnostic=%s"),
            GlobalFailure, int32(Result), OldClass == Fixture.Runtime.FindScriptClass(TEXT("UStructuralFailureProbe")), Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed, Result,
            *FString::Printf(TEXT("Throwing structural candidate must return Failed; actual=%d: %s"), int32(Result), *Fixture.Runtime.GetDiagnostic())));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Sdk == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(OldClass == Fixture.Runtime.FindScriptClass(TEXT("UStructuralFailureProbe"))));
        ASSERT_THAT(IsTrue(Object.Get() == OldObject));
        ASSERT_THAT(AreEqual(OldClassPath, OldClass->GetPathName()));
        ASSERT_THAT(AreEqual(OldObjectPath, Object->GetPathName()));
        ASSERT_THAT(IsTrue(Object->GetClass() == OldClass));
        ASSERT_THAT(IsTrue(OldRead == OldClass->FindFunctionByName(TEXT("Read"))));
        ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(OldClass, TEXT("Added"))));
        ASSERT_THAT(AreEqual(42, Value->GetPropertyValue_InContainer(Object.Get())));
        ASSERT_THAT(AreEqual(3, Value->GetPropertyValue_InContainer(OldClass->GetDefaultObject())));
        int32 Read = 0;
        Object->ProcessEvent(OldRead, &Read);
        ASSERT_THAT(AreEqual(42, Read));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")), *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Fixture.Write(FStructuralFailureFixture::Code(true))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,
            Fixture.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural), *Fixture.Runtime.GetDiagnostic()));
        UClass* NewClass = Fixture.Runtime.FindScriptClass(TEXT("UStructuralFailureProbe"));
        ASSERT_THAT(IsNotNull(NewClass));
        ASSERT_THAT(IsTrue(NewClass != OldClass));
        ASSERT_THAT(IsTrue(Sdk == Fixture.Runtime.GetScriptEngine()));
        FIntProperty* NewValue = FindFProperty<FIntProperty>(NewClass, TEXT("Value"));
        FIntProperty* Added = FindFProperty<FIntProperty>(NewClass, TEXT("Added"));
        ASSERT_THAT(IsNotNull(NewValue));
        ASSERT_THAT(IsNotNull(Added));
        TStrongObjectPtr<UObject> Fresh(NewObject<UObject>(GetTransientPackage(), NewClass));
        ASSERT_THAT(IsNotNull(Fresh.Get()));
        ASSERT_THAT(AreEqual(5, NewValue->GetPropertyValue_InContainer(Fresh.Get())));
        ASSERT_THAT(AreEqual(5, Added->GetPropertyValue_InContainer(Fresh.Get())));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineCreateCount()));
        TestRunner->AddInfo(FString::Printf(TEXT("Structural failure recovery: global=%d oldClassAndObject=1 oldValue=42 oldCdo=3 oldCode=42 retryReplacement=1 freshDefaults=5,5 sameRuntime=1"), GlobalFailure));
    }
    TEST_METHOD(GlobalInitializerExceptionRetainsOldClassAndObjects) { Verify(true); }
    TEST_METHOD(DefaultExceptionRetainsOldClassAndObjects) { Verify(false); }
};
#endif
