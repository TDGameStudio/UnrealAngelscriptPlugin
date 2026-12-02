#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorComponent.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "GameFramework/HUD.h"
#include "RuntimeStructMemberTestAccess.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

TEST_CLASS_WITH_FLAGS(UClassPropertyAccessCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    static bool CompileUClassPropertyFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& ScriptSource)
    {
        FCompileObservation Observation;
        const FName ActualModuleName(*FPaths::GetBaseFilename(Filename));
        const bool bCompiled = Runtime.Compile(ActualModuleName, Filename, ScriptSource, Observation);
        return Test.TestTrue(*FString::Printf(TEXT("UCLASS coverage module '%s' should compile"), *OriginalModuleName.ToString()), bCompiled);
    }

    using FFunctionInvoker = AngelscriptBoundValueTest::FBoundValueUFunctionInvoker;
	inline void BeginPlayActor(FAngelscriptEngine& Engine, AActor& Actor)
	{
		FAngelscriptEngineScope ActorScope(Engine, &Actor);

		if (!Actor.HasActorBegunPlay())
		{
			Actor.DispatchBeginPlay();
		}
	}

	template <typename ActorType = AActor>
	inline ActorType* SpawnScriptActor(
		FAutomationTestBase& Test,
		FActorTestSpawner& Spawner,
		UClass* ScriptClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), ScriptClass))
		{
			return nullptr;
		}

		return &Spawner.SpawnActorAt<ActorType>(Location, Rotation, SpawnParameters, ScriptClass);
	}

inline bool GetEnumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int64& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FProperty* Prop = Leaf.GetProperty();
	if (const FEnumProperty* EnumProp = CastField<const FEnumProperty>(Prop))
	{
		OutValue = EnumProp->GetUnderlyingProperty()->GetSignedIntPropertyValue(Leaf.GetPropertyAddress());
		return true;
	}
	if (const FByteProperty* ByteProp = CastField<const FByteProperty>(Prop))
	{
		OutValue = static_cast<int64>(ByteProp->GetPropertyValue(Leaf.GetPropertyAddress()));
		return true;
	}

	Test.AddError(FString::Printf(
		TEXT("Property '%.*s' is not an enum-backed property (type=%s)"),
		Path.Len(), Path.GetData(),
		Prop != nullptr ? *Prop->GetClass()->GetName() : TEXT("<null>")));
	return false;
}

inline bool GetClassByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UClass*& OutClass)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FClassProperty* ClassProp = CastField<const FClassProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a UClass reference"), Path.Len(), Path.GetData()),
			ClassProp))
	{
		return false;
	}

	OutClass = Cast<UClass>(ClassProp->GetObjectPropertyValue(Leaf.GetPropertyAddress()));
	return true;
}

	TEST_METHOD(UClassAccessAndBlueprintVisibilityMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_AccessAndBlueprintVisibilityMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPropertyAccessBaseObject : UObject
			{
				UPROPERTY(BlueprintReadWrite)
				int PublicReadWriteValue = 3;

				UPROPERTY(BlueprintReadOnly)
				int PublicReadOnlyValue = 5;

				UPROPERTY(BlueprintHidden)
				int PublicHiddenValue = 7;

				UPROPERTY(BlueprintReadWrite)
				protected int ProtectedReadWriteValue = 11;

				UPROPERTY(BlueprintReadOnly)
				protected int ProtectedReadOnlyValue = 13;

				UPROPERTY(BlueprintHidden)
				protected int ProtectedHiddenValue = 17;

				UPROPERTY(BlueprintReadWrite, meta=(AllowPrivateAccess))
				private int PrivateAllowedReadWriteValue = 19;

				UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess))
				private int PrivateAllowedReadOnlyValue = 23;

				UPROPERTY(BlueprintReadWrite)
				private int PrivateHiddenReadWriteValue = 29;

				UPROPERTY(BlueprintHidden)
				private int PrivateExplicitHiddenValue = 31;

				UFUNCTION(BlueprintCallable)
				int ReadBaseAccessSum()
				{
					return PublicReadWriteValue
						+ PublicReadOnlyValue
						+ PublicHiddenValue
						+ ProtectedReadWriteValue
						+ ProtectedReadOnlyValue
						+ ProtectedHiddenValue
						+ PrivateAllowedReadWriteValue
						+ PrivateAllowedReadOnlyValue
						+ PrivateHiddenReadWriteValue
						+ PrivateExplicitHiddenValue;
				}
			}

			UCLASS()
			class UCoverageUClassPropertyAccessLeafObject : UCoverageUClassPropertyAccessBaseObject
			{
				UPROPERTY()
				int ObservedProtectedSum = 0;

				UPROPERTY()
				int ObservedPublicSum = 0;

				UFUNCTION(BlueprintCallable)
				int MutateInheritedVisibleMembers()
				{
					PublicReadWriteValue += 100;
					ProtectedReadWriteValue += 200;
					ObservedPublicSum = PublicReadWriteValue + PublicReadOnlyValue + PublicHiddenValue;
					ObservedProtectedSum = ProtectedReadWriteValue + ProtectedReadOnlyValue + ProtectedHiddenValue;
					return ObservedPublicSum + ObservedProtectedSum;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyAccessAndBlueprintVisibilityMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* BaseClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPropertyAccessBaseObject"));
		UClass* LeafClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPropertyAccessLeafObject"));
		ASSERT_THAT(IsNotNull(BaseClass, TEXT("access matrix base class should be generated")));
		ASSERT_THAT(IsNotNull(LeafClass, TEXT("access matrix leaf class should be generated")));
		if (BaseClass == nullptr || LeafClass == nullptr)
		{
			return;
		}

		FProperty* PublicReadWriteValue = BaseClass->FindPropertyByName(TEXT("PublicReadWriteValue"));
		FProperty* PublicReadOnlyValue = BaseClass->FindPropertyByName(TEXT("PublicReadOnlyValue"));
		FProperty* PublicHiddenValue = BaseClass->FindPropertyByName(TEXT("PublicHiddenValue"));
		FProperty* ProtectedReadWriteValue = BaseClass->FindPropertyByName(TEXT("ProtectedReadWriteValue"));
		FProperty* ProtectedReadOnlyValue = BaseClass->FindPropertyByName(TEXT("ProtectedReadOnlyValue"));
		FProperty* ProtectedHiddenValue = BaseClass->FindPropertyByName(TEXT("ProtectedHiddenValue"));
		FProperty* PrivateAllowedReadWriteValue = BaseClass->FindPropertyByName(TEXT("PrivateAllowedReadWriteValue"));
		FProperty* PrivateAllowedReadOnlyValue = BaseClass->FindPropertyByName(TEXT("PrivateAllowedReadOnlyValue"));
		FProperty* PrivateHiddenReadWriteValue = BaseClass->FindPropertyByName(TEXT("PrivateHiddenReadWriteValue"));
		FProperty* PrivateExplicitHiddenValue = BaseClass->FindPropertyByName(TEXT("PrivateExplicitHiddenValue"));
		ASSERT_THAT(IsNotNull(PublicReadWriteValue, TEXT("public BlueprintReadWrite member should reflect")));
		ASSERT_THAT(IsNotNull(PublicReadOnlyValue, TEXT("public BlueprintReadOnly member should reflect")));
		ASSERT_THAT(IsNotNull(PublicHiddenValue, TEXT("public BlueprintHidden member should reflect")));
		ASSERT_THAT(IsNotNull(ProtectedReadWriteValue, TEXT("protected BlueprintReadWrite member should reflect")));
		ASSERT_THAT(IsNotNull(ProtectedReadOnlyValue, TEXT("protected BlueprintReadOnly member should reflect")));
		ASSERT_THAT(IsNotNull(ProtectedHiddenValue, TEXT("protected BlueprintHidden member should reflect")));
		ASSERT_THAT(IsNotNull(PrivateAllowedReadWriteValue, TEXT("private BlueprintReadWrite AllowPrivateAccess member should reflect")));
		ASSERT_THAT(IsNotNull(PrivateAllowedReadOnlyValue, TEXT("private BlueprintReadOnly AllowPrivateAccess member should reflect")));
		ASSERT_THAT(IsNotNull(PrivateHiddenReadWriteValue, TEXT("private BlueprintReadWrite member without AllowPrivateAccess should reflect")));
		ASSERT_THAT(IsNotNull(PrivateExplicitHiddenValue, TEXT("private BlueprintHidden member should reflect")));
		if (PublicReadWriteValue == nullptr || PublicReadOnlyValue == nullptr || PublicHiddenValue == nullptr
			|| ProtectedReadWriteValue == nullptr || ProtectedReadOnlyValue == nullptr || ProtectedHiddenValue == nullptr
			|| PrivateAllowedReadWriteValue == nullptr || PrivateAllowedReadOnlyValue == nullptr
			|| PrivateHiddenReadWriteValue == nullptr || PrivateExplicitHiddenValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(PublicReadWriteValue->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("public BlueprintReadWrite should be Blueprint-visible")));
		ASSERT_THAT(IsFalse(PublicReadWriteValue->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("public BlueprintReadWrite should remain writable")));
		ASSERT_THAT(IsTrue(PublicReadOnlyValue->HasAllPropertyFlags(CPF_BlueprintVisible | CPF_BlueprintReadOnly), TEXT("public BlueprintReadOnly should be visible and read-only")));
		ASSERT_THAT(IsFalse(PublicHiddenValue->HasAnyPropertyFlags(CPF_BlueprintVisible | CPF_BlueprintReadOnly), TEXT("public BlueprintHidden should clear Blueprint visibility flags")));

		ASSERT_THAT(IsTrue(ProtectedReadWriteValue->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("protected BlueprintReadWrite should be Blueprint-visible")));
		ASSERT_THAT(IsFalse(ProtectedReadWriteValue->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("protected BlueprintReadWrite should remain writable")));
		ASSERT_THAT(IsTrue(ProtectedReadOnlyValue->HasAllPropertyFlags(CPF_BlueprintVisible | CPF_BlueprintReadOnly), TEXT("protected BlueprintReadOnly should be visible and read-only")));
		ASSERT_THAT(IsFalse(ProtectedHiddenValue->HasAnyPropertyFlags(CPF_BlueprintVisible | CPF_BlueprintReadOnly), TEXT("protected BlueprintHidden should clear Blueprint visibility flags")));

		ASSERT_THAT(IsTrue(PrivateAllowedReadWriteValue->HasMetaData(TEXT("AllowPrivateAccess")), TEXT("private BlueprintReadWrite should keep AllowPrivateAccess metadata")));
		ASSERT_THAT(IsTrue(PrivateAllowedReadWriteValue->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("private BlueprintReadWrite with AllowPrivateAccess should be Blueprint-visible")));
		ASSERT_THAT(IsFalse(PrivateAllowedReadWriteValue->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("private BlueprintReadWrite with AllowPrivateAccess should remain writable")));
		ASSERT_THAT(IsTrue(PrivateAllowedReadOnlyValue->HasMetaData(TEXT("AllowPrivateAccess")), TEXT("private BlueprintReadOnly should keep AllowPrivateAccess metadata")));
		ASSERT_THAT(IsTrue(PrivateAllowedReadOnlyValue->HasAllPropertyFlags(CPF_BlueprintVisible | CPF_BlueprintReadOnly), TEXT("private BlueprintReadOnly with AllowPrivateAccess should be visible and read-only")));
		ASSERT_THAT(IsFalse(PrivateHiddenReadWriteValue->HasAnyPropertyFlags(CPF_BlueprintVisible | CPF_BlueprintReadOnly), TEXT("private BlueprintReadWrite without AllowPrivateAccess should remain Blueprint-hidden")));
		ASSERT_THAT(IsFalse(PrivateExplicitHiddenValue->HasAnyPropertyFlags(CPF_BlueprintVisible | CPF_BlueprintReadOnly), TEXT("private BlueprintHidden should remain Blueprint-hidden")));

		UObject* BaseInstance = NewObject<UObject>(GetTransientPackage(), BaseClass, TEXT("CoverageUClassPropertyAccessBaseObject"), RF_Transient);
		UObject* LeafInstance = NewObject<UObject>(GetTransientPackage(), LeafClass, TEXT("CoverageUClassPropertyAccessLeafObject"), RF_Transient);
		ASSERT_THAT(IsNotNull(BaseInstance, TEXT("access matrix base object should instantiate")));
		ASSERT_THAT(IsNotNull(LeafInstance, TEXT("access matrix leaf object should instantiate")));
		if (BaseInstance == nullptr || LeafInstance == nullptr)
		{
			return;
		}

		FFunctionInvoker ReadBaseAccessSumInvoker(*TestRunner, BaseInstance, TEXT("ReadBaseAccessSum"));
		ASSERT_THAT(IsTrue(ReadBaseAccessSumInvoker.IsValid(), TEXT("ReadBaseAccessSum invoker should be valid")));
		if (!ReadBaseAccessSumInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(158, ReadBaseAccessSumInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("declaring class should read all public/protected/private members")));

		FFunctionInvoker MutateInheritedVisibleMembersInvoker(*TestRunner, LeafInstance, TEXT("MutateInheritedVisibleMembers"));
		ASSERT_THAT(IsTrue(MutateInheritedVisibleMembersInvoker.IsValid(), TEXT("MutateInheritedVisibleMembers invoker should be valid")));
		if (!MutateInheritedVisibleMembersInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(356, MutateInheritedVisibleMembersInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("derived class should mutate inherited public/protected writable members")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, LeafInstance, TEXT("ObservedPublicSum"), 115, TEXT("derived object should observe public inherited values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, LeafInstance, TEXT("ObservedProtectedSum"), 241, TEXT("derived object should observe protected inherited values"))));
	}

	TEST_METHOD(UClassNonUPropertyMemberMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_NonUPropertyMemberMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassNonUPropertyMemberActor : AActor
			{
				int RuntimeCounter = 7;
				FString RuntimeLabel = "Seed";
				TArray<int> RuntimeValues;

				UPROPERTY()
				int ReflectedCounter = 0;

				UPROPERTY()
				FString ReflectedLabel;

				UPROPERTY()
				int ReflectedArraySum = 0;

				UPROPERTY()
				int ReflectedFunctionResult = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					RuntimeCounter += 35;
					RuntimeLabel += "_Runtime";
					RuntimeValues.Add(5);
					RuntimeValues.Add(6);
					ReflectedCounter = RuntimeCounter;
					ReflectedLabel = RuntimeLabel;
					ReflectedArraySum = RuntimeValues[0] + RuntimeValues[1];
					ReflectedFunctionResult = ReadRuntimeCounter();
				}

				UFUNCTION()
				int ReadRuntimeCounter()
				{
					return RuntimeCounter;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyNonUPropertyMemberMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ScriptClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassNonUPropertyMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("non-UPROPERTY actor should be generated")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FProperty* RuntimeCounterProperty = ScriptClass->FindPropertyByName(TEXT("RuntimeCounter"));
		FProperty* RuntimeLabelProperty = ScriptClass->FindPropertyByName(TEXT("RuntimeLabel"));
		FProperty* RuntimeValuesProperty = ScriptClass->FindPropertyByName(TEXT("RuntimeValues"));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ScriptClass, TEXT("ReflectedCounter")), TEXT("observable counter should reflect")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStrProperty>(ScriptClass, TEXT("ReflectedLabel")), TEXT("observable label should reflect")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ScriptClass, TEXT("ReflectedArraySum")), TEXT("observable array sum should reflect")));
		ASSERT_THAT(IsNotNull(ScriptClass->FindFunctionByName(TEXT("ReadRuntimeCounter")), TEXT("UFUNCTION should expose access to non-reflected state")));
		if (RuntimeCounterProperty != nullptr)
		{
			ASSERT_THAT(IsFalse(RuntimeCounterProperty->HasAnyPropertyFlags(CPF_Edit | CPF_BlueprintVisible | CPF_SaveGame | CPF_Net), TEXT("plain int member should not inherit explicit UPROPERTY flags")));
		}
		if (RuntimeLabelProperty != nullptr)
		{
			ASSERT_THAT(IsFalse(RuntimeLabelProperty->HasAnyPropertyFlags(CPF_Edit | CPF_BlueprintVisible | CPF_SaveGame | CPF_Net), TEXT("plain FString member should not inherit explicit UPROPERTY flags")));
		}
		if (RuntimeValuesProperty != nullptr)
		{
			ASSERT_THAT(IsFalse(RuntimeValuesProperty->HasAnyPropertyFlags(CPF_Edit | CPF_BlueprintVisible | CPF_SaveGame | CPF_Net), TEXT("plain TArray member should not inherit explicit UPROPERTY flags")));
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("non-UPROPERTY actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ReflectedCounter"), 42, TEXT("plain int member should be usable at runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("ReflectedLabel"), FString(TEXT("Seed_Runtime")), TEXT("plain FString member should be usable at runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ReflectedArraySum"), 11, TEXT("plain TArray member should be usable at runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ReflectedFunctionResult"), 42, TEXT("UFUNCTION should read non-reflected state"))));

		FFunctionInvoker ReadCounterInvoker(*TestRunner, Actor, TEXT("ReadRuntimeCounter"));
		ASSERT_THAT(IsTrue(ReadCounterInvoker.IsValid(), TEXT("ReadRuntimeCounter invoker should be valid")));
		ASSERT_THAT(AreEqual(42, ReadCounterInvoker.CallAndReturn<int32>(), TEXT("reflected UFUNCTION should return the current non-UPROPERTY value")));
	}
};

#endif
