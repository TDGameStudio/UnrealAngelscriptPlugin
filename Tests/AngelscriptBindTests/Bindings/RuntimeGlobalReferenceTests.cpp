#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FRuntimeReferenceGlobalFixture
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString LeafName = TEXT("URuntimeGlobalLeaf_") + Id;
        const FString ProbeName = TEXT("URuntimeGlobalProbe_") + Id;
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/global-references") / Id);
        bool Write(bool Initialize = false) const
        {
            FString Source = TEXT("int Destroyed; class URuntimeGlobalLeaf { UPROPERTY() int Value = 53; ~URuntimeGlobalLeaf() { Destroyed += 1; } }\n");
            Source += Initialize ? TEXT("UObject Saved = NewObject(nullptr, URuntimeGlobalLeaf::StaticClass());\n") : TEXT("UObject Saved;\n");
            Source += TEXT("class URuntimeGlobalProbe {\n"
                " UFUNCTION() void Hold(UObject Object) { Saved = Object; }\n"
                " UFUNCTION() void Clear() { Saved = nullptr; }\n"
                " UFUNCTION() UObject Get() { return Saved; }\n"
                " UFUNCTION() int ReadDestroyed() { return Destroyed; }\n}\n");
            Source.ReplaceInline(TEXT("URuntimeGlobalLeaf"), *LeafName);
            Source.ReplaceInline(TEXT("URuntimeGlobalProbe"), *ProbeName);
            return IFileManager::Get().MakeDirectory(*Root, true) && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("Globals.as")));
        }
        FAngelscriptRuntimeStartupRequest Request() const
        {
            FAngelscriptRuntimeStartupRequest Result{true, true}; Result.SourceRoots.Add(Root);
            Result.ScriptPackageName = TEXT("/Script/AngelscriptGlobalReferences_") + Id; return Result;
        }
    };
    bool HoldGlobal(UObject* Probe, UObject* Target)
    {
        UFunction* Function = Probe ? Probe->FindFunction(TEXT("Hold")) : nullptr;
        if (!Function) return false;
        struct FParameters { UObject* Object; } Parameters{Target};
        Probe->ProcessEvent(Function, &Parameters); return true;
    }
    bool ClearGlobal(UObject* Probe)
    {
        UFunction* Function = Probe ? Probe->FindFunction(TEXT("Clear")) : nullptr;
        if (!Function) return false; Probe->ProcessEvent(Function, nullptr); return true;
    }
    UObject* ReadGlobalObject(UObject* Probe)
    {
        UFunction* Function = Probe ? Probe->FindFunction(TEXT("Get")) : nullptr;
        if (!Function) return nullptr;
        struct FParameters { UObject* ReturnValue = nullptr; } Parameters;
        Probe->ProcessEvent(Function, &Parameters); return Parameters.ReturnValue;
    }
    int32 ReadGlobalDestructionCount(UObject* Probe)
    {
        UFunction* Function = Probe ? Probe->FindFunction(TEXT("ReadDestroyed")) : nullptr;
        if (!Function) return MIN_int32;
        struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
        Probe->ProcessEvent(Function, &Parameters); return Parameters.ReturnValue;
    }
}

struct FBindFixture_RuntimeGlobalReferenceTests_GlobalReferences_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void GlobalReferenceRetainsTargetUntilCleared()
    {
        FRuntimeReferenceGlobalFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Write()));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* LeafClass = Runtime.FindScriptClass(Fixture.LeafName); ASSERT_THAT(IsNotNull(LeafClass));
        UClass* ProbeClass = Runtime.FindScriptClass(Fixture.ProbeName); ASSERT_THAT(IsNotNull(ProbeClass));
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), ProbeClass));
        ASSERT_THAT(IsNull(ReadGlobalObject(Probe.Get())));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), LeafClass);
        TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(HoldGlobal(Probe.Get(), Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsTrue(Weak.IsValid(), TEXT("The runtime global is the target's only retaining reference")));
        ASSERT_THAT(IsTrue(ReadGlobalObject(Probe.Get()) == Weak.Get()));
        ASSERT_THAT(AreEqual(0, ReadGlobalDestructionCount(Probe.Get())));
        ASSERT_THAT(IsTrue(ClearGlobal(Probe.Get())));
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(Weak.IsValid()));
        ASSERT_THAT(AreEqual(1, ReadGlobalDestructionCount(Probe.Get())));
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(AreEqual(1, ReadGlobalDestructionCount(Probe.Get())));
    }
    void InitializerCreatesAReferenceThatSurvivesCollection()
    {
        FRuntimeReferenceGlobalFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Write(true)));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* ProbeClass = Runtime.FindScriptClass(Fixture.ProbeName); ASSERT_THAT(IsNotNull(ProbeClass));
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), ProbeClass));
        TWeakObjectPtr<UObject> Target(ReadGlobalObject(Probe.Get()));
        ASSERT_THAT(IsTrue(Target.IsValid()));
        ASSERT_THAT(IsTrue(Target->GetClass() == Runtime.FindScriptClass(Fixture.LeafName)));
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsTrue(Target.IsValid()));
        ASSERT_THAT(IsTrue(ClearGlobal(Probe.Get()))); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(Target.IsValid()));
    }
    void StoppingRuntimeReleasesItsGlobalReferenceRoot()
    {
        FRuntimeReferenceGlobalFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Write()));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* ProbeClass = Runtime.FindScriptClass(Fixture.ProbeName); ASSERT_THAT(IsNotNull(ProbeClass));
        UClass* LeafClass = Runtime.FindScriptClass(Fixture.LeafName); ASSERT_THAT(IsNotNull(LeafClass));
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), ProbeClass));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), LeafClass); TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(HoldGlobal(Probe.Get(), Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(Weak.IsValid()));
        Runtime.Stop(); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(Weak.IsValid()));
        ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
        Runtime.Stop(); ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
    }
    void StoppingOneOwnerPreservesTheOtherOwnersGlobalRoot()
    {
        FRuntimeReferenceGlobalFixture A, B; ASSERT_THAT(IsTrue(A.Write() && B.Write()));
        FAngelscriptRuntime First, Second; First.Start(A.Request()); Second.Start(B.Request());
        ASSERT_THAT(IsTrue(First.IsReady(), *First.GetDiagnostic())); ASSERT_THAT(IsTrue(Second.IsReady(), *Second.GetDiagnostic()));
        UClass* ProbeAClass = First.FindScriptClass(A.ProbeName); UClass* ProbeBClass = Second.FindScriptClass(B.ProbeName);
        UClass* LeafAClass = First.FindScriptClass(A.LeafName); UClass* LeafBClass = Second.FindScriptClass(B.LeafName);
        ASSERT_THAT(IsNotNull(ProbeAClass)); ASSERT_THAT(IsNotNull(ProbeBClass)); ASSERT_THAT(IsNotNull(LeafAClass)); ASSERT_THAT(IsNotNull(LeafBClass));
        TStrongObjectPtr<UObject> ProbeA(NewObject<UObject>(GetTransientPackage(), ProbeAClass)), ProbeB(NewObject<UObject>(GetTransientPackage(), ProbeBClass));
        UObject* TargetA = NewObject<UObject>(GetTransientPackage(), LeafAClass); UObject* TargetB = NewObject<UObject>(GetTransientPackage(), LeafBClass);
        TWeakObjectPtr<UObject> WeakA(TargetA), WeakB(TargetB);
        ASSERT_THAT(IsTrue(HoldGlobal(ProbeA.Get(), TargetA) && HoldGlobal(ProbeB.Get(), TargetB))); TargetA = nullptr; TargetB = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(WeakA.IsValid() && WeakB.IsValid()));
        First.Stop(); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakA.IsValid())); ASSERT_THAT(IsTrue(WeakB.IsValid()));
        ASSERT_THAT(IsTrue(ReadGlobalObject(ProbeB.Get()) == WeakB.Get()));
        ASSERT_THAT(IsTrue(ClearGlobal(ProbeB.Get()))); CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsFalse(WeakB.IsValid()));
    }
};

TEST_CASE("AngelscriptBind.Bindings.GlobalReferences.GlobalReferenceRetainsTargetUntilCleared", "[Bindings][GlobalReferences]")
{
	FBindFixture_RuntimeGlobalReferenceTests_GlobalReferences_0 FixtureInstance;
	FixtureInstance.GlobalReferenceRetainsTargetUntilCleared();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalReferences.InitializerCreatesAReferenceThatSurvivesCollection", "[Bindings][GlobalReferences]")
{
	FBindFixture_RuntimeGlobalReferenceTests_GlobalReferences_0 FixtureInstance;
	FixtureInstance.InitializerCreatesAReferenceThatSurvivesCollection();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalReferences.StoppingRuntimeReleasesItsGlobalReferenceRoot", "[Bindings][GlobalReferences]")
{
	FBindFixture_RuntimeGlobalReferenceTests_GlobalReferences_0 FixtureInstance;
	FixtureInstance.StoppingRuntimeReleasesItsGlobalReferenceRoot();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalReferences.StoppingOneOwnerPreservesTheOtherOwnersGlobalRoot", "[Bindings][GlobalReferences]")
{
	FBindFixture_RuntimeGlobalReferenceTests_GlobalReferences_0 FixtureInstance;
	FixtureInstance.StoppingOneOwnerPreservesTheOtherOwnersGlobalRoot();
}

#endif
