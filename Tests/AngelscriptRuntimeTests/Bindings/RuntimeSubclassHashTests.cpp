#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeSubclassHashTests_SubclassHash_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void VerifyClassKeys(bool CurrentScriptClass)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const FString Source = CurrentScriptClass ? TEXT(R"AS(
            UCLASS() class UClassKeyItem : UObject {}
            UCLASS() class UClassKeyProbe : UObject
            {
                UPROPERTY() TSet<TSubclassOf<UClassKeyItem>> Classes;
                UPROPERTY() TMap<TSubclassOf<UClassKeyItem>, int> Values;
                UFUNCTION() int Probe()
                {
                    TSubclassOf<UClassKeyItem> First = UClassKeyItem::StaticClass();
                    TSubclassOf<UClassKeyItem> Copy = First;
                    Classes.Add(First); Classes.Add(Copy);
                    Values.Add(First, 17); Values.Add(Copy, 29);
                    int Value = 0;
                    return Classes.Num() == 1 && Classes.Contains(Copy) &&
                        Values.Num() == 1 && Values.Find(Copy, Value) && Value == 29 ? 91 : -1;
                }
            }
        )AS") : TEXT(R"AS(
            UCLASS() class UClassKeyProbe : UObject
            {
                UPROPERTY() TSet<TSubclassOf<AActor>> Classes;
                UPROPERTY() TMap<TSubclassOf<AActor>, int> Values;
                UFUNCTION() int Probe()
                {
                    TSubclassOf<AActor> First = AActor::StaticClass();
                    TSubclassOf<AActor> Copy = First;
                    TSubclassOf<AActor> Second = APawn::StaticClass();
                    Classes.Add(First); Classes.Add(Copy); Classes.Add(Second);
                    Values.Add(First, 17); Values.Add(Copy, 29); Values.Add(Second, 43);
                    int Value = 0;
                    return Classes.Num() == 2 && Classes.Contains(Copy) && Classes.Contains(Second) &&
                        Values.Num() == 2 && Values.Find(Copy, Value) && Value == 29 ? 91 : -1;
                }
            }
        )AS");
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("ClassKeyProbe"), TEXT("ClassKeyProbe.as"), Source, Observation);
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UClassKeyProbe"));
        UClass* KeyClass = CurrentScriptClass ? Runtime.CompiledOwner->FindScriptClass(TEXT("UClassKeyItem")) : AActor::StaticClass();
        ASSERT_THAT(IsNotNull(Class)); ASSERT_THAT(IsNotNull(KeyClass)); if (!Class || !KeyClass) return;
        auto* Set = FindFProperty<FSetProperty>(Class, TEXT("Classes"));
        auto* Map = FindFProperty<FMapProperty>(Class, TEXT("Values"));
        ASSERT_THAT(IsNotNull(Set)); ASSERT_THAT(IsNotNull(Map)); if (!Set || !Map) return;
        auto* SetKey = CastField<FClassProperty>(Set->ElementProp);
        auto* MapKey = CastField<FClassProperty>(Map->KeyProp);
        ASSERT_THAT(IsNotNull(SetKey)); ASSERT_THAT(IsNotNull(MapKey)); if (!SetKey || !MapKey) return;
        ASSERT_THAT(AreEqual(KeyClass, SetKey->MetaClass.Get()));
        ASSERT_THAT(AreEqual(KeyClass, MapKey->MetaClass.Get()));
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
        AngelscriptBoundValueTest::FBoundValueUFunctionInvoker Invoke(*TestRunner, Instance.Get(), TEXT("Probe"));
        ASSERT_THAT(IsTrue(Invoke.IsValid()));
        ASSERT_THAT(AreEqual(91, Invoke.CallAndReturn<int32>(INDEX_NONE)));
        FScriptSetHelper SetValues(Set, Set->ContainerPtrToValuePtr<void>(Instance.Get()));
        FScriptMapHelper MapValues(Map, Map->ContainerPtrToValuePtr<void>(Instance.Get()));
        ASSERT_THAT(AreEqual(CurrentScriptClass ? 1 : 2, SetValues.Num()));
        ASSERT_THAT(AreEqual(CurrentScriptClass ? 1 : 2, MapValues.Num()));
    }

    void NativeClassKeysDeduplicateAndReplaceByResolvedClass() { VerifyClassKeys(false); }
    void CurrentScriptClassKeysKeepTheirReflectedMetaClass() { VerifyClassKeys(true); }
};

TEST_CASE("AngelscriptBind.Bindings.SubclassHash.NativeClassKeysDeduplicateAndReplaceByResolvedClass", "[Bindings][SubclassHash]")
{
	FBindFixture_RuntimeSubclassHashTests_SubclassHash_0 FixtureInstance;
	FixtureInstance.NativeClassKeysDeduplicateAndReplaceByResolvedClass();
}
TEST_CASE("AngelscriptBind.Bindings.SubclassHash.CurrentScriptClassKeysKeepTheirReflectedMetaClass", "[Bindings][SubclassHash]")
{
	FBindFixture_RuntimeSubclassHashTests_SubclassHash_0 FixtureInstance;
	FixtureInstance.CurrentScriptClassKeysKeepTheirReflectedMetaClass();
}

#endif
