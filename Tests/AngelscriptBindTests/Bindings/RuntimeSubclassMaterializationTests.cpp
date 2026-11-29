#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeSubclassMaterializationTests_SubclassMaterialization_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void VerifyFreshNativeBase(const TCHAR* BaseName, UClass* ExpectedMetaClass)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const FString Source = FString::Printf(TEXT(R"AS(
            UCLASS()
            class UFreshSubclassProbe : UObject
            {
                UPROPERTY()
                TSubclassOf<%s> Selected = ACharacter::StaticClass();

                UFUNCTION()
                UClass ReadSelected() { return Selected.Get(); }
            }
        )AS"), BaseName);
        for (int32 Generation = 0; Generation < 2; ++Generation)
        {
            FCompileObservation Observation;
            const bool Compiled = Runtime.Compile(TEXT("FreshSubclassProbe"), TEXT("FreshSubclassProbe.as"), Source, Observation);
            ASSERT_THAT(IsTrue(Compiled, Runtime.CompiledOwner ? *Runtime.CompiledOwner->GetDiagnostic() : TEXT("Missing Runtime")));
            if (!Compiled) return;
            UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UFreshSubclassProbe"));
            ASSERT_THAT(IsNotNull(Class));
            if (!Class) return;
            auto* Property = FindFProperty<FClassProperty>(Class, TEXT("Selected"));
            ASSERT_THAT(IsNotNull(Property));
            if (!Property) return;
            ASSERT_THAT(AreEqual(ExpectedMetaClass, Property->MetaClass.Get()));
            ASSERT_THAT(AreEqual(ACharacter::StaticClass(), Cast<UClass>(Property->GetObjectPropertyValue_InContainer(Class->GetDefaultObject()))));

            TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
            ASSERT_THAT(IsNotNull(Instance.Get()));
            UFunction* Function = Class->FindFunctionByName(TEXT("ReadSelected"));
            ASSERT_THAT(IsNotNull(Function));
            if (!Instance || !Function) return;
            const auto* Return = CastField<FObjectPropertyBase>(Function->GetReturnProperty());
            ASSERT_THAT(IsNotNull(Return));
            if (!Return) return;
            FStructOnScope Parameters(Function);
            Instance->ProcessEvent(Function, Parameters.GetStructMemory());
            ASSERT_THAT(AreEqual(ACharacter::StaticClass(), Cast<UClass>(Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory()))));
        }
        Runtime.StopCompiled();
    }

    void PawnSpecializationsRetainTheirMetaClassAndUClassReturn()
    {
        VerifyFreshNativeBase(TEXT("APawn"), APawn::StaticClass());
    }

    void CharacterSpecializationsRetainTheirMetaClassAndUClassReturn()
    {
        VerifyFreshNativeBase(TEXT("ACharacter"), ACharacter::StaticClass());
    }

    void CurrentScriptClassSpecializationRetainsItsPublishedMetaClass()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const FString Source = TEXT(R"AS(
            UCLASS() class UCurrentSubclassItem : UObject {}
            UCLASS() class UCurrentSubclassHolder : UObject
            {
                UPROPERTY() TSubclassOf<UCurrentSubclassItem> Selected;
                UFUNCTION() void Choose() { Selected = UCurrentSubclassItem::StaticClass(); }
                UFUNCTION() UClass ReadSelected() { return Selected.Get(); }
            }
        )AS");
        for (int32 Generation = 0; Generation != 2; ++Generation)
        {
            FCompileObservation Observation;
            const bool Compiled = Runtime.Compile(TEXT("CurrentSubclassProbe"), TEXT("CurrentSubclassProbe.as"), Source, Observation);
            ASSERT_THAT(IsTrue(Compiled)); if (!Compiled) return;
            UClass* Holder = Runtime.CompiledOwner->FindScriptClass(TEXT("UCurrentSubclassHolder"));
            UClass* Item = Runtime.CompiledOwner->FindScriptClass(TEXT("UCurrentSubclassItem"));
            ASSERT_THAT(IsNotNull(Holder)); ASSERT_THAT(IsNotNull(Item)); if (!Holder || !Item) return;
            auto* Property = FindFProperty<FClassProperty>(Holder, TEXT("Selected"));
            ASSERT_THAT(IsNotNull(Property)); if (!Property) return;
            ASSERT_THAT(AreEqual(Item, Property->MetaClass.Get()));
            TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Holder));
            UFunction* Choose = Holder->FindFunctionByName(TEXT("Choose"));
            UFunction* Read = Holder->FindFunctionByName(TEXT("ReadSelected"));
            ASSERT_THAT(IsNotNull(Choose)); ASSERT_THAT(IsNotNull(Read)); if (!Instance || !Choose || !Read) return;
            Instance->ProcessEvent(Choose, nullptr);
            ASSERT_THAT(AreEqual(Item, Cast<UClass>(Property->GetObjectPropertyValue_InContainer(Instance.Get()))));
            FStructOnScope Parameters(Read);
            auto* Return = CastField<FObjectPropertyBase>(Read->GetReturnProperty());
            ASSERT_THAT(IsNotNull(Return)); if (!Return) return;
            Instance->ProcessEvent(Read, Parameters.GetStructMemory());
            ASSERT_THAT(AreEqual(Item, Cast<UClass>(Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory()))));
        }
        Runtime.StopCompiled();
    }
};

TEST_CASE("AngelscriptBind.Bindings.SubclassMaterialization.PawnSpecializationsRetainTheirMetaClassAndUClassReturn", "[Bindings][SubclassMaterialization]")
{
	FBindFixture_RuntimeSubclassMaterializationTests_SubclassMaterialization_0 FixtureInstance;
	FixtureInstance.PawnSpecializationsRetainTheirMetaClassAndUClassReturn();
}
TEST_CASE("AngelscriptBind.Bindings.SubclassMaterialization.CharacterSpecializationsRetainTheirMetaClassAndUClassReturn", "[Bindings][SubclassMaterialization]")
{
	FBindFixture_RuntimeSubclassMaterializationTests_SubclassMaterialization_0 FixtureInstance;
	FixtureInstance.CharacterSpecializationsRetainTheirMetaClassAndUClassReturn();
}
TEST_CASE("AngelscriptBind.Bindings.SubclassMaterialization.CurrentScriptClassSpecializationRetainsItsPublishedMetaClass", "[Bindings][SubclassMaterialization]")
{
	FBindFixture_RuntimeSubclassMaterializationTests_SubclassMaterialization_0 FixtureInstance;
	FixtureInstance.CurrentScriptClassSpecializationRetainsItsPublishedMetaClass();
}


#endif
