#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "GameFramework/HUD.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "UObject/Class.h"
#include "UObject/PropertyOptional.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

struct FBindFixture_RuntimeUClassOptionalMembersCoverageTests_UClassOptionalMembersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UClassOptionalMembersCoverage = FBindFixture_RuntimeUClassOptionalMembersCoverageTests_UClassOptionalMembersCoverage_0;

    static bool CompileUClassPropertyFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& ScriptSource)
    {
        FCompileObservation Observation;
        const FName ActualModuleName(*FPaths::GetBaseFilename(Filename));
        const bool bCompiled = Runtime.Compile(ActualModuleName, Filename, ScriptSource, Observation);
        return Test.TestTrue(*FString::Printf(TEXT("UCLASS coverage module '%s' should compile"), *OriginalModuleName.ToString()), bCompiled);
    }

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

inline bool GetMapNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FMapProperty* MapProp = CastField<const FMapProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TMap"), Path.Len(), Path.GetData()),
			MapProp))
	{
		return false;
	}

	FScriptMapHelper Helper(MapProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}

inline bool GetSetNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FSetProperty* SetProp = CastField<const FSetProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TSet"), Path.Len(), Path.GetData()),
			SetProp))
	{
		return false;
	}

	FScriptSetHelper Helper(SetProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}

inline bool GetOptionalIsSetByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, bool& OutIsSet)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FOptionalProperty* OptProp = CastField<const FOptionalProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TOptional"), Path.Len(), Path.GetData()),
			OptProp))
	{
		return false;
	}

	OutIsSet = OptProp->IsSet(Leaf.GetPropertyAddress());
	return true;
}

template <typename ValuePropertyType, typename ValueType>
bool GetOptionalValueByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, ValueType& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FOptionalProperty* OptProp = CastField<const FOptionalProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TOptional"), Path.Len(), Path.GetData()),
			OptProp))
	{
		return false;
	}

	if (!Test.TestTrue(
			*FString::Printf(TEXT("TOptional at '%.*s' should be set before reading its inner value"),
				Path.Len(), Path.GetData()),
			OptProp->IsSet(Leaf.GetPropertyAddress())))
	{
		return false;
	}

	const ValuePropertyType* InnerProp = CastField<const ValuePropertyType>(OptProp->GetValueProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("TOptional inner type at '%.*s' should be %s"),
				Path.Len(), Path.GetData(), *ValuePropertyType::StaticClass()->GetName()),
			InnerProp))
	{
		return false;
	}

	const void* ValuePtr = OptProp->GetValuePointerForRead(Leaf.GetPropertyAddress());
	OutValue = InnerProp->GetPropertyValue(ValuePtr);
	return true;
}

template <typename StructType>
bool GetOptionalStructByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, StructType& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FOptionalProperty* OptProp = CastField<const FOptionalProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TOptional"), Path.Len(), Path.GetData()),
			OptProp))
	{
		return false;
	}

	if (!Test.TestTrue(
			*FString::Printf(TEXT("TOptional at '%.*s' should be set before reading its struct value"),
				Path.Len(), Path.GetData()),
			OptProp->IsSet(Leaf.GetPropertyAddress())))
	{
		return false;
	}

	const FStructProperty* InnerStruct = CastField<const FStructProperty>(OptProp->GetValueProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("TOptional inner type at '%.*s' should be a USTRUCT"), Path.Len(), Path.GetData()),
			InnerStruct))
	{
		return false;
	}

	const UScriptStruct* ExpectedStruct = TBaseStructure<StructType>::Get();
	if (!Test.TestTrue(
			*FString::Printf(TEXT("TOptional inner struct at '%.*s' should match expected struct type"),
				Path.Len(), Path.GetData()),
			InnerStruct->Struct != nullptr && ExpectedStruct != nullptr
			&& InnerStruct->Struct->IsChildOf(ExpectedStruct)))
	{
		return false;
	}

	OutValue = *static_cast<const StructType*>(OptProp->GetValuePointerForRead(Leaf.GetPropertyAddress()));
	return true;
}

	void UClassOptionalMemberMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_OptionalMemberMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UENUM(BlueprintType)
			enum EUClassPropertyOptionalState
			{
				Idle,
				Armed,
				Fired
			}

			USTRUCT(BlueprintType)
			struct FUClassPropertyOptionalPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageUClassOptionalMemberActor : AActor
			{
				UPROPERTY()
				TOptional<bool> MaybeBool;

				UPROPERTY()
				TOptional<int> MaybeCount;

				UPROPERTY()
				TOptional<float> MaybeFloat;

				UPROPERTY()
				TOptional<FName> MaybeName;

				UPROPERTY()
				TOptional<EUClassPropertyOptionalState> MaybeState;

				UPROPERTY()
				TOptional<FString> MaybeLabel;

				UPROPERTY()
				TOptional<FVector> MaybeVector;

				UPROPERTY()
				TOptional<FUClassPropertyOptionalPayload> MaybePayload;

				UPROPERTY()
				TOptional<UObject> MaybeObject;

				UPROPERTY()
				TOptional<int> EmptyCount;

				UPROPERTY()
				TOptional<UObject> NullObject;

				UPROPERTY()
				bool bMaybeBoolSet = false;

				UPROPERTY()
				bool bBoolValue = false;

				UPROPERTY()
				bool bMaybeCountSet = false;

				UPROPERTY()
				int CountValue = 0;

				UPROPERTY()
				bool bMaybeFloatSet = false;

				UPROPERTY()
				float FloatValue = 0.0;

				UPROPERTY()
				bool bMaybeNameSet = false;

				UPROPERTY()
				FName NameValue;

				UPROPERTY()
				bool bMaybeStateSet = false;

				UPROPERTY()
				int StateValue = 0;

				UPROPERTY()
				bool bMaybeLabelSet = false;

				UPROPERTY()
				FString LabelValue;

				UPROPERTY()
				bool bMaybeVectorSet = false;

				UPROPERTY()
				FVector VectorValue;

				UPROPERTY()
				bool bMaybePayloadSet = false;

				UPROPERTY()
				int PayloadCountValue = 0;

				UPROPERTY()
				FString PayloadLabelValue;

				UPROPERTY()
				bool bMaybeObjectSet = false;

				UPROPERTY()
				bool bMaybeObjectIsSelf = false;

				UPROPERTY()
				bool bEmptyCountSet = true;

				UPROPERTY()
				bool bNullObjectSet = false;

				UPROPERTY()
				bool bNullObjectValueIsNull = false;

				UObject GetNullObject()
				{
					return nullptr;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					MaybeBool.Set(false);
					MaybeCount.Set(71);
					MaybeFloat.Set(12.5f);
					MaybeName.Set(FName("OptionalName"));
					MaybeState.Set(EUClassPropertyOptionalState::Fired);
					MaybeLabel.Set(FString("OptionalLabel"));
					MaybeVector.Set(FVector(7, 8, 9));
					MaybeObject.Set(this);
					NullObject.Set(GetNullObject());

					FUClassPropertyOptionalPayload Payload;
					Payload.Count = 83;
					Payload.Label = "PayloadLabel";
					MaybePayload.Set(Payload);

					EmptyCount.Reset();

					bMaybeBoolSet = MaybeBool.IsSet();
					bBoolValue = MaybeBool.GetValue();
					bMaybeCountSet = MaybeCount.IsSet();
					CountValue = MaybeCount.GetValue();
					bMaybeFloatSet = MaybeFloat.IsSet();
					FloatValue = MaybeFloat.GetValue();
					bMaybeNameSet = MaybeName.IsSet();
					NameValue = MaybeName.GetValue();
					bMaybeStateSet = MaybeState.IsSet();
					StateValue = int(MaybeState.GetValue());
					bMaybeLabelSet = MaybeLabel.IsSet();
					LabelValue = MaybeLabel.GetValue();
					bMaybeVectorSet = MaybeVector.IsSet();
					VectorValue = MaybeVector.GetValue();
					bMaybePayloadSet = MaybePayload.IsSet();
					PayloadCountValue = MaybePayload.GetValue().Count;
					PayloadLabelValue = MaybePayload.GetValue().Label;
					bMaybeObjectSet = MaybeObject.IsSet();
					bMaybeObjectIsSelf = MaybeObject.GetValue() == this;
					bEmptyCountSet = EmptyCount.IsSet();
					bNullObjectSet = NullObject.IsSet();
					bNullObjectValueIsNull = NullObject.GetValue() == nullptr;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyOptionalMemberMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ScriptClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassOptionalMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("optional member actor should be generated")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FOptionalProperty* MaybeBoolProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybeBool"));
		FOptionalProperty* MaybeCountProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybeCount"));
		FOptionalProperty* MaybeFloatProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybeFloat"));
		FOptionalProperty* MaybeNameProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybeName"));
		FOptionalProperty* MaybeStateProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybeState"));
		FOptionalProperty* MaybeLabelProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybeLabel"));
		FOptionalProperty* MaybeVectorProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybeVector"));
		FOptionalProperty* MaybePayloadProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybePayload"));
		FOptionalProperty* MaybeObjectProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("MaybeObject"));
		FOptionalProperty* EmptyCountProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("EmptyCount"));
		FOptionalProperty* NullObjectProperty = FindFProperty<FOptionalProperty>(ScriptClass, TEXT("NullObject"));
		ASSERT_THAT(IsNotNull(MaybeBoolProperty, TEXT("TOptional<bool> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(MaybeCountProperty, TEXT("TOptional<int> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(MaybeFloatProperty, TEXT("TOptional<float> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(MaybeNameProperty, TEXT("TOptional<FName> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(MaybeStateProperty, TEXT("TOptional<UENUM> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(MaybeLabelProperty, TEXT("TOptional<FString> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(MaybeVectorProperty, TEXT("TOptional<FVector> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(MaybePayloadProperty, TEXT("TOptional<USTRUCT> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(MaybeObjectProperty, TEXT("TOptional<UObject> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(EmptyCountProperty, TEXT("empty TOptional<int> member should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(NullObjectProperty, TEXT("TOptional<UObject> null member should reflect as FOptionalProperty")));
		if (MaybeBoolProperty == nullptr || MaybeCountProperty == nullptr || MaybeFloatProperty == nullptr || MaybeNameProperty == nullptr
			|| MaybeStateProperty == nullptr || MaybeLabelProperty == nullptr || MaybeVectorProperty == nullptr
			|| MaybePayloadProperty == nullptr || MaybeObjectProperty == nullptr || EmptyCountProperty == nullptr || NullObjectProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(CastField<FBoolProperty>(MaybeBoolProperty->GetValueProperty()), TEXT("TOptional<bool> inner should be FBoolProperty")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(MaybeCountProperty->GetValueProperty()), TEXT("TOptional<int> inner should be FIntProperty")));
		ASSERT_THAT(IsNotNull(CastField<FDoubleProperty>(MaybeFloatProperty->GetValueProperty()), TEXT("TOptional<float> inner should be FDoubleProperty in this AS configuration")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(MaybeNameProperty->GetValueProperty()), TEXT("TOptional<FName> inner should be FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FEnumProperty>(MaybeStateProperty->GetValueProperty()), TEXT("TOptional<UENUM> inner should be FEnumProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(MaybeLabelProperty->GetValueProperty()), TEXT("TOptional<FString> inner should be FStrProperty")));
		FStructProperty* VectorInnerProperty = CastField<FStructProperty>(MaybeVectorProperty->GetValueProperty());
		FStructProperty* PayloadInnerProperty = CastField<FStructProperty>(MaybePayloadProperty->GetValueProperty());
		ASSERT_THAT(IsNotNull(VectorInnerProperty, TEXT("TOptional<FVector> inner should be FStructProperty")));
		ASSERT_THAT(IsNotNull(PayloadInnerProperty, TEXT("TOptional<USTRUCT> inner should be FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FObjectPropertyBase>(MaybeObjectProperty->GetValueProperty()), TEXT("TOptional<UObject> inner should be object-backed")));
		ASSERT_THAT(IsNotNull(CastField<FObjectPropertyBase>(NullObjectProperty->GetValueProperty()), TEXT("TOptional<UObject> null inner should be object-backed")));
		if (VectorInnerProperty == nullptr || PayloadInnerProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VectorInnerProperty->Struct != nullptr && VectorInnerProperty->Struct->IsChildOf(TBaseStructure<FVector>::Get()), TEXT("TOptional<FVector> inner should keep FVector identity")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(PayloadInnerProperty->Struct, TEXT("Count")), TEXT("TOptional<USTRUCT> payload should reflect Count")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStrProperty>(PayloadInnerProperty->Struct, TEXT("Label")), TEXT("TOptional<USTRUCT> payload should reflect Label")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("optional member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeBoolSet"), true, TEXT("TOptional<bool> should be set in AS runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bBoolValue"), false, TEXT("TOptional<bool> should preserve false values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeCountSet"), true, TEXT("TOptional<int> should be set in AS runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CountValue"), 71, TEXT("TOptional<int> value should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeFloatSet"), true, TEXT("TOptional<float> should be set in AS runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("FloatValue"), 12.5, TEXT("TOptional<float> value should round-trip through FDoubleProperty"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeNameSet"), true, TEXT("TOptional<FName> should be set in AS runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("NameValue"), FName(TEXT("OptionalName")), TEXT("TOptional<FName> value should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeStateSet"), true, TEXT("TOptional<UENUM> should be set in AS runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StateValue"), 2, TEXT("TOptional<UENUM> value should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeLabelSet"), true, TEXT("TOptional<FString> should be set in AS runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LabelValue"), FString(TEXT("OptionalLabel")), TEXT("TOptional<FString> value should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeVectorSet"), true, TEXT("TOptional<FVector> should be set in AS runtime"))));

		FVector VectorValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("VectorValue"), VectorValue), TEXT("TOptional<FVector> runtime value should be readable")));
		ASSERT_THAT(IsTrue(VectorValue.Equals(FVector(7, 8, 9), 0.001), TEXT("TOptional<FVector> value should round-trip")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybePayloadSet"), true, TEXT("TOptional<USTRUCT> should be set in AS runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("PayloadCountValue"), 83, TEXT("TOptional<USTRUCT> int field should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("PayloadLabelValue"), FString(TEXT("PayloadLabel")), TEXT("TOptional<USTRUCT> string field should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeObjectSet"), true, TEXT("TOptional<UObject> should be set in AS runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMaybeObjectIsSelf"), true, TEXT("TOptional<UObject> should preserve object identity"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bEmptyCountSet"), false, TEXT("empty TOptional<int> should report unset after Reset"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNullObjectSet"), true, TEXT("TOptional<UObject> should treat an explicit null assignment as set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNullObjectValueIsNull"), true, TEXT("TOptional<UObject> should preserve explicit null values"))));

		bool bIsSet = true;
		ASSERT_THAT(IsTrue(GetOptionalIsSetByPath(*TestRunner, Actor, TEXT("MaybeCount"), bIsSet), TEXT("TOptional<int> reflected state should be readable")));
		ASSERT_THAT(IsTrue(bIsSet, TEXT("TOptional<int> reflected state should be set")));
		int32 OptionalCountValue = 0;
		ASSERT_THAT(IsTrue(GetOptionalValueByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("MaybeCount"), OptionalCountValue), TEXT("TOptional<int> reflected value should be readable")));
		ASSERT_THAT(AreEqual(71, OptionalCountValue, TEXT("TOptional<int> reflected value should match AS runtime")));
		ASSERT_THAT(IsTrue(GetOptionalIsSetByPath(*TestRunner, Actor, TEXT("NullObject"), bIsSet), TEXT("TOptional<UObject> null reflected state should be readable")));
		ASSERT_THAT(IsTrue(bIsSet, TEXT("TOptional<UObject> explicit null reflected state should be set")));
		ASSERT_THAT(IsTrue(GetOptionalIsSetByPath(*TestRunner, Actor, TEXT("EmptyCount"), bIsSet), TEXT("empty TOptional<int> reflected state should be readable")));
		ASSERT_THAT(IsFalse(bIsSet, TEXT("empty TOptional<int> reflected state should be unset")));
	}
};

TEST_CASE("AngelscriptBind.Game.UClassOptionalMembersCoverage.UClassOptionalMemberMatrix", "[Game][UClassOptionalMembersCoverage]")
{
	FBindFixture_RuntimeUClassOptionalMembersCoverageTests_UClassOptionalMembersCoverage_0 FixtureInstance;
	FixtureInstance.UClassOptionalMemberMatrix();
}


#endif
