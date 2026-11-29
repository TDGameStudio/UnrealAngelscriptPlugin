#include "BindTestHarness.h"
#include "Curves/CurveFloat.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeReloadNativeLifetimeTests
{
    struct FNativeLifetimeFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/reload-native-lifetime") / Id);
        FAngelscriptRuntime Runtime;
        bool Write(const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("NativeLifetime.as")));
        }
        bool Start(const FString& Source)
        {
            if (!Write(Source)) return false;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASReloadNativeLifetime_") + Id;
            Runtime.Start(Request);
            return Runtime.IsReady();
        }
        static FString Code(const FString& SecondBody = TEXT("return \"initial-two\";"),
            const FString& DefaultBody = TEXT("return 3;"), bool bRetry = false)
        {
            const FString First = bRetry ? TEXT("retry-one") : TEXT("initial-one");
            const FString Version = bRetry ? TEXT("3") : TEXT("1");
            return TEXT("int Zero = 0;\nFString MakeSecond(int FirstLength) { ")
                + FString::Printf(TEXT("if (FirstLength != %d) return \"wrong-first\"; "), First.Len())
                + SecondBody + TEXT(" }\nint DefaultSeed() { ") + DefaultBody + TEXT(" }\n")
                + TEXT("UCLASS()\nclass UReloadNativeLifetimeProbe : UObject {\n")
                + TEXT(" private FString First = \"") + First + TEXT("\";\n")
                + TEXT(" private FString Second = MakeSecond(First.Len());\n")
                + TEXT(" private TArray<FString> Tail;\n private UObject Reference;\n")
                + TEXT(" UPROPERTY() int Value = 0;\n")
                + TEXT(" UReloadNativeLifetimeProbe() { Tail.Add(\"seed\"); }\n")
                + TEXT(" default Value = DefaultSeed();\n")
                + TEXT(" UFUNCTION() void Arm(UObject Other) { First = \"retained-one\"; Second = \"retained-two\"; Tail.Empty(); Tail.Add(\"retained-a\"); Tail.Add(\"retained-b\"); Reference = Other; Value = 42; }\n")
                + TEXT(" UFUNCTION() bool IsRetained() { return First == \"retained-one\" && Second == \"retained-two\" && Tail.Num() == 2 && Tail[0] == \"retained-a\" && Tail[1] == \"retained-b\" && Reference != nullptr && Value == 42; }\n")
                + TEXT(" UFUNCTION() bool IsFresh() { return First == \"retry-one\" && Second == \"retry-two\" && Tail.Num() == 1 && Tail[0] == \"seed\" && Reference == nullptr && Value == 5; }\n")
                + TEXT(" UFUNCTION() UObject ReadReference() { return Reference; }\n")
                + TEXT(" UFUNCTION() int Version() { return ") + Version + TEXT("; }\n}\n");
        }
    };
    template<typename T> bool Invoke(UObject* Object, const TCHAR* Name, T& Result)
    {
        UFunction* Function = Object ? Object->FindFunction(Name) : nullptr;
        if (!Function || Function->NumParms != 1 || Function->ParmsSize != sizeof(T)) return false;
        Object->ProcessEvent(Function, &Result);
        return true;
    }
}
using namespace AngelscriptRuntimeReloadNativeLifetimeTests;

// Extends RuntimeReloadExecutionTests' actual UObject rollback coverage to a
// native FString member initializer failure before later native members begin.
// The original construction tests establish declaration order; MakeSecond can
// throw only after First.Len() verifies that the earlier FString is usable.
struct FBindFixture_RuntimeReloadNativeLifetimeTests_ReloadNativeLifetime_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void Verify(bool bMemberFailure, bool bDefaultsFailure)
    {
        FNativeLifetimeFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Start(FNativeLifetimeFixture::Code()), *Fixture.Runtime.GetDiagnostic()));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("UReloadNativeLifetimeProbe"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Engine = Fixture.Runtime.GetScriptEngine();
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UObject> Referent(NewObject<UCurveFloat>(GetTransientPackage()));
        ASSERT_THAT(IsNotNull(Probe.Get()));
        ASSERT_THAT(IsNotNull(Referent.Get()));
        TWeakObjectPtr<UObject> WeakReferent(Referent.Get());
        UFunction* Arm = Class->FindFunctionByName(TEXT("Arm"));
        UFunction* Check = Class->FindFunctionByName(TEXT("IsRetained"));
        UFunction* Version = Class->FindFunctionByName(TEXT("Version"));
        ASSERT_THAT(IsNotNull(Arm));
        ASSERT_THAT(IsNotNull(Check));
        ASSERT_THAT(IsNotNull(Version));
        struct FArm { UObject* Other; } Params{Referent.Get()};
        Probe->ProcessEvent(Arm, &Params);
        bool Retained = false;
        ASSERT_THAT(IsTrue(Invoke(Probe.Get(), TEXT("IsRetained"), Retained)));
        ASSERT_THAT(IsTrue(Retained));
        Referent.Reset();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(WeakReferent.IsValid()));
        if (bMemberFailure || bDefaultsFailure)
        {
            TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 0);
            TestRunner->AddExpectedError(TEXT("^Angelscript: (NativeLifetime|  (FString MakeSecond\\(int( FirstLength)?\\)|int DefaultSeed\\(\\)|(void )?UReloadNativeLifetimeProbe::(UReloadNativeLifetimeProbe|__InitDefaults)\\(\\)) \\| Line [0-9]+ \\| Col [0-9]+)?$"), EAutomationExpectedErrorFlags::Contains, 0);
            const FString Broken = FNativeLifetimeFixture::Code(
                bMemberFailure ? TEXT("int Broken = 100 / Zero; return \"unreachable\" + Broken;") : TEXT("return \"candidate-two\";"),
                bDefaultsFailure ? TEXT("return 100 / Zero;") : TEXT("return 4;"));
            ASSERT_THAT(IsTrue(Fixture.Write(Broken)));
            const EAngelscriptSourceReloadResult Rejected = Fixture.Runtime.ReloadSources();
            ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed, Rejected, *Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
            ASSERT_THAT(IsTrue(Engine == Fixture.Runtime.GetScriptEngine()));
            ASSERT_THAT(IsTrue(Class == Fixture.Runtime.FindScriptClass(TEXT("UReloadNativeLifetimeProbe"))));
            ASSERT_THAT(IsTrue(Check == Class->FindFunctionByName(TEXT("IsRetained"))));
            ASSERT_THAT(IsTrue(Version == Class->FindFunctionByName(TEXT("Version"))));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")), *Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("NativeLifetime.as")), *Fixture.Runtime.GetDiagnostic()));
            Retained = false;
            ASSERT_THAT(IsTrue(Invoke(Probe.Get(), TEXT("IsRetained"), Retained)));
            ASSERT_THAT(IsTrue(Retained, TEXT("A rejected constructor/default must restore every earlier and later native member")));
            int32 OldVersion = -1;
            ASSERT_THAT(IsTrue(Invoke(Probe.Get(), TEXT("Version"), OldVersion)));
            ASSERT_THAT(AreEqual(1, OldVersion));
            UObject* Reference = nullptr;
            ASSERT_THAT(IsTrue(Invoke(Probe.Get(), TEXT("ReadReference"), Reference)));
            ASSERT_THAT(IsTrue(Reference == WeakReferent.Get()));
            CollectGarbage(RF_NoFlags);
            ASSERT_THAT(IsTrue(WeakReferent.IsValid()));
        }
        ASSERT_THAT(IsTrue(Fixture.Write(FNativeLifetimeFixture::Code(TEXT("return \"retry-two\";"), TEXT("return 5;"), true))));
        const EAngelscriptSourceReloadResult Applied = Fixture.Runtime.ReloadSources();
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied, Applied, *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Engine == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(Class == Fixture.Runtime.FindScriptClass(TEXT("UReloadNativeLifetimeProbe"))));
        Retained = false;
        ASSERT_THAT(IsTrue(Invoke(Probe.Get(), TEXT("IsRetained"), Retained)));
        ASSERT_THAT(IsTrue(Retained));
        int32 NewVersion = -1;
        ASSERT_THAT(IsTrue(Invoke(Probe.Get(), TEXT("Version"), NewVersion)));
        ASSERT_THAT(AreEqual(3, NewVersion));
        TStrongObjectPtr<UObject> Fresh(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(IsNotNull(Fresh.Get()));
        bool FreshValues = false;
        ASSERT_THAT(IsTrue(Invoke(Fresh.Get(), TEXT("IsFresh"), FreshValues)));
        ASSERT_THAT(IsTrue(FreshValues, TEXT("Retry must fully construct fresh strings, array storage and defaults")));
        UObject* Reference = nullptr;
        ASSERT_THAT(IsTrue(Invoke(Probe.Get(), TEXT("ReadReference"), Reference)));
        ASSERT_THAT(IsTrue(Reference == WeakReferent.Get()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(WeakReferent.IsValid()));
        Fresh.Reset();
        Probe.Reset();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(WeakReferent.IsValid(), TEXT("The recovered native reference is released with its owner")));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineCreateCount()));
        Fixture.Runtime.Stop();
        TestRunner->AddInfo(FString::Printf(TEXT("Reload native lifetime: memberFailure=%d defaultsFailure=%d strings=2 arrayStrings=2 referenceIdentity=1 oldVersion=1 retryVersion=3 freshDefaults=5 gcRetained=1 gcReleased=1 sameEngine=1"), bMemberFailure, bDefaultsFailure));
    }
    void MemberInitializerFailureRestoresNativeValues() { Verify(true, false); }
    void DefaultFailureRestoresNativeValues() { Verify(false, true); }
    void SuccessfulReloadRetainsNativeValues() { Verify(false, false); }
};

TEST_CASE("AngelscriptBind.Bindings.ReloadNativeLifetime.MemberInitializerFailureRestoresNativeValues", "[Bindings][ReloadNativeLifetime]")
{
	FBindFixture_RuntimeReloadNativeLifetimeTests_ReloadNativeLifetime_0 FixtureInstance;
	FixtureInstance.MemberInitializerFailureRestoresNativeValues();
}
TEST_CASE("AngelscriptBind.Bindings.ReloadNativeLifetime.DefaultFailureRestoresNativeValues", "[Bindings][ReloadNativeLifetime]")
{
	FBindFixture_RuntimeReloadNativeLifetimeTests_ReloadNativeLifetime_0 FixtureInstance;
	FixtureInstance.DefaultFailureRestoresNativeValues();
}
TEST_CASE("AngelscriptBind.Bindings.ReloadNativeLifetime.SuccessfulReloadRetainsNativeValues", "[Bindings][ReloadNativeLifetime]")
{
	FBindFixture_RuntimeReloadNativeLifetimeTests_ReloadNativeLifetime_0 FixtureInstance;
	FixtureInstance.SuccessfulReloadRetainsNativeValues();
}

#endif
