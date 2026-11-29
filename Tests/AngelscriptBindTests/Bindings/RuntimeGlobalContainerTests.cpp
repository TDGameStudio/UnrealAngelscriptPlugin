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
    enum class EGlobalContainerKind { Array, Map, Set };
    struct FRuntimeContainerGlobalFixture
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString LeafName = TEXT("URuntimeContainerLeaf_") + Id;
        const FString ProbeName = TEXT("URuntimeContainerProbe_") + Id;
        const FString SourceRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/global-containers") / Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UObject> Probe;
        UClass* LeafClass = nullptr;
        FString Error;
        bool Start(bool bNested = false, bool bSourceElement = false, EGlobalContainerKind Kind = EGlobalContainerKind::Array)
        {
            FString Source(TEXT(
                "int Destroyed; class URuntimeContainerLeaf { ~URuntimeContainerLeaf() { Destroyed += 1; } }\n"
                "TArray<UObject> Saved;\n"
                "class URuntimeContainerProbe {\n"
                " UFUNCTION() void Hold(UObject Object) { Saved.Add(Object); }\n"
                " UFUNCTION() void Clear() { Saved.Empty(); }\n"
                " UFUNCTION() int Num() { return Saved.Num(); }\n"
                " UFUNCTION() int ReadDestroyed() { return Destroyed; }\n}\n"));
            if (Kind == EGlobalContainerKind::Map)
            {
                Source.ReplaceInline(TEXT("TArray<UObject> Saved;"), TEXT("TMap<int, UObject> Saved;"));
                Source.ReplaceInline(TEXT("Saved.Add(Object);"), TEXT("Saved.Add(7, Object);"));
            }
            else if (Kind == EGlobalContainerKind::Set)
                Source.ReplaceInline(TEXT("TArray<UObject> Saved;"), TEXT("TSet<UObject> Saved;"));
            if (bNested)
            {
                Source.ReplaceInline(TEXT("TArray<UObject> Saved;"), TEXT("TArray<TArray<UObject>> Saved;"));
                Source.ReplaceInline(TEXT("Saved.Add(Object);"), TEXT("TArray<UObject> Row; Row.Add(Object); Saved.Add(Row);"));
            }
            if (bSourceElement) Source.ReplaceInline(TEXT("UObject"), TEXT("URuntimeContainerLeaf"));
            Source.ReplaceInline(TEXT("URuntimeContainerLeaf"), *LeafName);
            Source.ReplaceInline(TEXT("URuntimeContainerProbe"), *ProbeName);
            if (!IFileManager::Get().MakeDirectory(*SourceRoot, true) || !FFileHelper::SaveStringToFile(Source, *(SourceRoot / TEXT("Containers.as"))))
            { Error = TEXT("Could not write container script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(SourceRoot);
            Request.ScriptPackageName = TEXT("/Script/AngelscriptGlobalContainers_") + Id;
            Runtime.Start(Request); Error = Runtime.GetDiagnostic();
            if (!Runtime.IsReady()) return false;
            LeafClass = Runtime.FindScriptClass(LeafName); UClass* ProbeClass = Runtime.FindScriptClass(ProbeName);
            if (!LeafClass || !ProbeClass) { Error = TEXT("Missing container fixture classes"); return false; }
            Probe.Reset(NewObject<UObject>(GetTransientPackage(), ProbeClass)); return Probe.IsValid();
        }
        bool Hold(UObject* Object)
        {
            UFunction* Function = Probe->FindFunction(TEXT("Hold")); if (!Function) return false;
            struct FParameters { UObject* Object; } Parameters{Object}; Probe->ProcessEvent(Function, &Parameters); return true;
        }
        bool Clear()
        {
            UFunction* Function = Probe->FindFunction(TEXT("Clear")); if (!Function) return false;
            Probe->ProcessEvent(Function, nullptr); return true;
        }
        int32 Read(const TCHAR* Name)
        {
            UFunction* Function = Probe->FindFunction(Name); if (!Function) return MIN_int32;
            struct FParameters { int32 ReturnValue = MIN_int32; } Parameters;
            Probe->ProcessEvent(Function, &Parameters); return Parameters.ReturnValue;
        }
    };
}

struct FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void GlobalObjectArrayRetainsItsElementsUntilCleared()
    {
        FRuntimeContainerGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* First = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass);
        UObject* Second = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass);
        TWeakObjectPtr<UObject> WeakFirst(First), WeakSecond(Second);
        ASSERT_THAT(IsTrue(Fixture.Hold(First) && Fixture.Hold(Second))); First = nullptr; Second = nullptr;
        ASSERT_THAT(AreEqual(2, Fixture.Read(TEXT("Num"))));
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsTrue(WeakFirst.IsValid() && WeakSecond.IsValid(), TEXT("The global array is the elements' only retaining reference")));
        ASSERT_THAT(AreEqual(0, Fixture.Read(TEXT("ReadDestroyed"))));
        ASSERT_THAT(IsTrue(Fixture.Clear())); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakFirst.IsValid() || WeakSecond.IsValid()));
        ASSERT_THAT(AreEqual(2, Fixture.Read(TEXT("ReadDestroyed"))));
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(AreEqual(2, Fixture.Read(TEXT("ReadDestroyed"))));
    }
    void StoppingRuntimeReleasesItsGlobalArrayElements()
    {
        FRuntimeContainerGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass); TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(Fixture.Hold(Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(Weak.IsValid()));
        Fixture.Runtime.Stop(); CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsFalse(Weak.IsValid()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineReleaseCount()));
    }
    void StoppingOneOwnerPreservesTheOtherOwnersArrayElements()
    {
        FRuntimeContainerGlobalFixture First, Second;
        const bool FirstStarted = First.Start(); ASSERT_THAT(IsTrue(FirstStarted, *First.Error));
        const bool SecondStarted = Second.Start(); ASSERT_THAT(IsTrue(SecondStarted, *Second.Error));
        UObject* FirstTarget = NewObject<UObject>(GetTransientPackage(), First.LeafClass);
        UObject* SecondTarget = NewObject<UObject>(GetTransientPackage(), Second.LeafClass);
        TWeakObjectPtr<UObject> WeakFirst(FirstTarget), WeakSecond(SecondTarget);
        ASSERT_THAT(IsTrue(First.Hold(FirstTarget) && Second.Hold(SecondTarget))); FirstTarget = nullptr; SecondTarget = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(WeakFirst.IsValid() && WeakSecond.IsValid()));
        First.Runtime.Stop(); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakFirst.IsValid())); ASSERT_THAT(IsTrue(WeakSecond.IsValid()));
        ASSERT_THAT(IsTrue(Second.Clear())); CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }
    void NestedObjectArraysRetainTheirElementsUntilCleared()
    {
        FRuntimeContainerGlobalFixture Fixture; const bool Started = Fixture.Start(true);
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass);
        TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(Fixture.Hold(Target))); Target = nullptr;
        ASSERT_THAT(AreEqual(1, Fixture.Read(TEXT("Num"))));
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsTrue(Weak.IsValid(), TEXT("Nested native value arrays retain their UObject elements")));
        ASSERT_THAT(AreEqual(0, Fixture.Read(TEXT("ReadDestroyed"))));
        ASSERT_THAT(IsTrue(Fixture.Clear())); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(Weak.IsValid()));
        ASSERT_THAT(AreEqual(1, Fixture.Read(TEXT("ReadDestroyed"))));
    }
    void SourceClassArrayUsesDefaultEmptyAndReleasesItsElements()
    {
        FRuntimeContainerGlobalFixture Fixture; const bool Started = Fixture.Start(false, true);
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass);
        TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(Fixture.Hold(Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(Weak.IsValid()));
        ASSERT_THAT(IsTrue(Fixture.Clear())); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(Weak.IsValid())); ASSERT_THAT(AreEqual(1, Fixture.Read(TEXT("ReadDestroyed"))));
    }
    void SourceClassNestedArrayUsesDefaultEmptyAndReleasesItsElements()
    {
        FRuntimeContainerGlobalFixture Fixture; const bool Started = Fixture.Start(true, true);
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass);
        TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(Fixture.Hold(Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(Weak.IsValid()));
        ASSERT_THAT(IsTrue(Fixture.Clear())); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(Weak.IsValid())); ASSERT_THAT(AreEqual(1, Fixture.Read(TEXT("ReadDestroyed"))));
    }
    void GlobalObjectMapRetainsElementsUntilCleared()
    {
        FRuntimeContainerGlobalFixture Fixture;
        const bool Started = Fixture.Start(false, false, EGlobalContainerKind::Map); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass); TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(Fixture.Hold(Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(Weak.IsValid()));
        ASSERT_THAT(AreEqual(1, Fixture.Read(TEXT("Num"))));
        ASSERT_THAT(IsTrue(Fixture.Clear()));
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsFalse(Weak.IsValid()));
        ASSERT_THAT(AreEqual(1, Fixture.Read(TEXT("ReadDestroyed"))));
    }
    void StoppingRuntimeReleasesGlobalMapElements()
    {
        FRuntimeContainerGlobalFixture Fixture;
        const bool Started = Fixture.Start(false, false, EGlobalContainerKind::Map); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass); TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(Fixture.Hold(Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(Weak.IsValid()));
        Fixture.Runtime.Stop();
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsFalse(Weak.IsValid()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineReleaseCount()));
    }
    void GlobalObjectSetRetainsElementsUntilCleared()
    {
        FRuntimeContainerGlobalFixture Fixture;
        const bool Started = Fixture.Start(false, false, EGlobalContainerKind::Set); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass); TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(Fixture.Hold(Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(Weak.IsValid()));
        ASSERT_THAT(AreEqual(1, Fixture.Read(TEXT("Num"))));
        ASSERT_THAT(IsTrue(Fixture.Clear()));
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsFalse(Weak.IsValid()));
        ASSERT_THAT(AreEqual(1, Fixture.Read(TEXT("ReadDestroyed"))));
    }
    void StoppingRuntimeReleasesGlobalSetElements()
    {
        FRuntimeContainerGlobalFixture Fixture;
        const bool Started = Fixture.Start(false, false, EGlobalContainerKind::Set); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UObject* Target = NewObject<UObject>(GetTransientPackage(), Fixture.LeafClass); TWeakObjectPtr<UObject> Weak(Target);
        ASSERT_THAT(IsTrue(Fixture.Hold(Target))); Target = nullptr;
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(Weak.IsValid()));
        Fixture.Runtime.Stop();
        CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsFalse(Weak.IsValid()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineReleaseCount()));
    }
};

TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.GlobalObjectArrayRetainsItsElementsUntilCleared", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.GlobalObjectArrayRetainsItsElementsUntilCleared();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.StoppingRuntimeReleasesItsGlobalArrayElements", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.StoppingRuntimeReleasesItsGlobalArrayElements();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.StoppingOneOwnerPreservesTheOtherOwnersArrayElements", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.StoppingOneOwnerPreservesTheOtherOwnersArrayElements();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.NestedObjectArraysRetainTheirElementsUntilCleared", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.NestedObjectArraysRetainTheirElementsUntilCleared();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.SourceClassArrayUsesDefaultEmptyAndReleasesItsElements", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.SourceClassArrayUsesDefaultEmptyAndReleasesItsElements();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.SourceClassNestedArrayUsesDefaultEmptyAndReleasesItsElements", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.SourceClassNestedArrayUsesDefaultEmptyAndReleasesItsElements();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.GlobalObjectMapRetainsElementsUntilCleared", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.GlobalObjectMapRetainsElementsUntilCleared();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.StoppingRuntimeReleasesGlobalMapElements", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.StoppingRuntimeReleasesGlobalMapElements();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.GlobalObjectSetRetainsElementsUntilCleared", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.GlobalObjectSetRetainsElementsUntilCleared();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalContainers.StoppingRuntimeReleasesGlobalSetElements", "[Bindings][GlobalContainers]")
{
	FBindFixture_RuntimeGlobalContainerTests_GlobalContainers_0 FixtureInstance;
	FixtureInstance.StoppingRuntimeReleasesGlobalSetElements();
}

#endif
