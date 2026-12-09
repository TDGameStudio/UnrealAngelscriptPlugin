#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "GameFramework/HUD.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

struct FBindFixture_RuntimeUClassValueContainersCoverageTests_UClassValueContainersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UClassValueContainersCoverage = FBindFixture_RuntimeUClassValueContainersCoverageTests_UClassValueContainersCoverage_0;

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

template <typename KeyType, typename ValuePropertyType, typename ValueType>
bool GetMapValueByPath(
	FAutomationTestBase& Test,
	UObject* Object,
	FStringView Path,
	const KeyType& Key,
	ValueType& OutValue)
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

	const ValuePropertyType* TypedValueProp = CastField<const ValuePropertyType>(MapProp->ValueProp);
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("TMap value property at '%.*s' should be %s"),
				Path.Len(), Path.GetData(), *ValuePropertyType::StaticClass()->GetName()),
			TypedValueProp))
	{
		return false;
	}

	for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
	{
		if (!Helper.IsValidIndex(SparseIndex))
		{
			continue;
		}

		const void* KeyPtr = Helper.GetKeyPtr(SparseIndex);
		if (*static_cast<const KeyType*>(KeyPtr) == Key)
		{
			const void* ValuePtr = Helper.GetValuePtr(SparseIndex);
			OutValue = TypedValueProp->GetPropertyValue(ValuePtr);
			return true;
		}
	}

	Test.AddError(FString::Printf(
		TEXT("TMap at '%.*s' does not contain the requested key"),
		Path.Len(), Path.GetData()));
	return false;
}

template <typename ElementType>
bool SetContainsByPath(
	FAutomationTestBase& Test,
	UObject* Object,
	FStringView Path,
	const ElementType& Element)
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
	for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
	{
		if (!Helper.IsValidIndex(SparseIndex))
		{
			continue;
		}

		const void* ElementPtr = Helper.GetElementPtr(SparseIndex);
		if (*static_cast<const ElementType*>(ElementPtr) == Element)
		{
			return true;
		}
	}
	return false;
}

	void UClassContainerMemberMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_ContainerMemberMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassContainerTargetActor : AActor
			{
			}

			UCLASS()
			class ACoverageUClassContainerMemberActor : AActor
			{
				UPROPERTY()
				TArray<int> IntArray;

				UPROPERTY()
				TArray<bool> BoolArray;

				UPROPERTY()
				TArray<double> DoubleArray;

				UPROPERTY()
				TArray<FString> StringArray;

				UPROPERTY()
				TArray<FName> NameArray;

				UPROPERTY()
				TArray<FText> TextArray;

				UPROPERTY()
				TArray<FVector> VectorArray;

				UPROPERTY()
				TArray<AActor> ActorArray;

				UPROPERTY()
				TSet<int> IntSet;

				UPROPERTY()
				TSet<FString> StringSet;

				UPROPERTY()
				TSet<FName> NameSet;

				UPROPERTY()
				TSet<FVector> VectorSet;

				UPROPERTY()
				TMap<int, FString> IntToStringMap;

				UPROPERTY()
				TMap<int, FName> IntToNameMap;

				UPROPERTY()
				TMap<int, FText> IntToTextMap;

				UPROPERTY()
				TMap<FName, int> NameToIntMap;

				UPROPERTY()
				TMap<FString, int> StringToIntMap;

				UPROPERTY()
				TMap<FString, FName> StringToNameMap;

				UPROPERTY()
				TMap<FString, FText> StringToTextMap;

				UPROPERTY()
				TMap<FName, FString> NameToStringMap;

				UPROPERTY()
				TMap<FName, FText> NameToTextMap;

				UPROPERTY()
				TMap<FName, FName> NameToNameMap;

				UPROPERTY()
				TMap<int, FVector> IntToVectorMap;

				UPROPERTY()
				double VectorMapSecondZ = 0.0;

				UPROPERTY()
				double VectorMapFirstX = 0.0;

				UPROPERTY()
				double VectorMapSecondY = 0.0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					IntArray.Add(7);
					IntArray.Add(11);
					BoolArray.Add(true);
					BoolArray.Add(false);
					DoubleArray.Add(2.25);
					DoubleArray.Add(4.5);
					StringArray.Add("First");
					StringArray.Add("Second");
					NameArray.Add(FName("NameArrayFirst"));
					NameArray.Add(FName("NameArraySecond"));
					TextArray.Add(FText::FromString("TextFirst"));
					TextArray.Add(FText::FromString("TextSecond"));
					VectorArray.Add(FVector(1, 2, 3));
					VectorArray.Add(FVector(4, 5, 6));
					ActorArray.Add(this);
					ActorArray.Add(SpawnActor(ACoverageUClassContainerTargetActor::StaticClass()));
					IntSet.Add(13);
					IntSet.Add(17);
					StringSet.Add("SetAlpha");
					StringSet.Add("SetAlpha");
					StringSet.Add("SetBeta");
					NameSet.Add(FName("FirstName"));
					NameSet.Add(FName("SecondName"));
					VectorSet.Add(FVector::ForwardVector);
					VectorSet.Add(FVector::RightVector);
					IntToStringMap.Add(19, "Nineteen");
					IntToStringMap.Add(23, "TwentyThree");
					IntToNameMap.Add(53, FName("FiftyThreeName"));
					IntToNameMap.Add(59, FName("FiftyNineName"));
					IntToTextMap.Add(37, FText::FromString("ThirtySevenText"));
					IntToTextMap.Add(41, FText::FromString("FortyOneText"));
					NameToIntMap.Add(FName("Alpha"), 29);
					NameToIntMap.Add(FName("Beta"), 31);
					StringToIntMap.Add("ScoreA", 43);
					StringToIntMap.Add("ScoreB", 47);
					StringToNameMap.Add("StringNameKey", FName("StringNameValue"));
					StringToTextMap.Add("StringTextKey", FText::FromString("String Text Value"));
					NameToStringMap.Add(FName("NameStringKey"), "Name String Value");
					NameToTextMap.Add(FName("NameTextKey"), FText::FromString("Name Text Value"));
					NameToNameMap.Add(FName("OuterName"), FName("InnerName"));
					IntToVectorMap.Add(1, FVector::ForwardVector);
					IntToVectorMap.Add(2, FVector(6, 7, 8));
					VectorMapFirstX = IntToVectorMap[1].X;
					VectorMapSecondY = IntToVectorMap[2].Y;
					VectorMapSecondZ = IntToVectorMap[2].Z;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyContainerMemberMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* TargetActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassContainerTargetActor"));
		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassContainerMemberActor"));
		ASSERT_THAT(IsNotNull(TargetActorClass, TEXT("container target actor class should be generated")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("container member actor class should be generated")));
		if (TargetActorClass == nullptr || ActorClass == nullptr)
		{
			return;
		}

		FArrayProperty* IntArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("IntArray"));
		FArrayProperty* BoolArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("BoolArray"));
		FArrayProperty* DoubleArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("DoubleArray"));
		FArrayProperty* StringArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("StringArray"));
		FArrayProperty* NameArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("NameArray"));
		FArrayProperty* TextArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("TextArray"));
		FArrayProperty* VectorArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("VectorArray"));
		FArrayProperty* ActorArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("ActorArray"));
		FSetProperty* IntSetProperty = FindFProperty<FSetProperty>(ActorClass, TEXT("IntSet"));
		FSetProperty* StringSetProperty = FindFProperty<FSetProperty>(ActorClass, TEXT("StringSet"));
		FSetProperty* NameSetProperty = FindFProperty<FSetProperty>(ActorClass, TEXT("NameSet"));
		FSetProperty* VectorSetProperty = FindFProperty<FSetProperty>(ActorClass, TEXT("VectorSet"));
		FMapProperty* IntToStringMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("IntToStringMap"));
		FMapProperty* IntToNameMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("IntToNameMap"));
		FMapProperty* IntToTextMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("IntToTextMap"));
		FMapProperty* NameToIntMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToIntMap"));
		FMapProperty* StringToIntMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("StringToIntMap"));
		FMapProperty* StringToNameMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("StringToNameMap"));
		FMapProperty* StringToTextMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("StringToTextMap"));
		FMapProperty* NameToStringMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToStringMap"));
		FMapProperty* NameToTextMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToTextMap"));
		FMapProperty* NameToNameMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToNameMap"));
		FMapProperty* IntToVectorMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("IntToVectorMap"));

		ASSERT_THAT(IsNotNull(IntArrayProperty, TEXT("TArray<int> member should reflect")));
		ASSERT_THAT(IsNotNull(BoolArrayProperty, TEXT("TArray<bool> member should reflect")));
		ASSERT_THAT(IsNotNull(DoubleArrayProperty, TEXT("TArray<double> member should reflect")));
		ASSERT_THAT(IsNotNull(StringArrayProperty, TEXT("TArray<FString> member should reflect")));
		ASSERT_THAT(IsNotNull(NameArrayProperty, TEXT("TArray<FName> member should reflect")));
		ASSERT_THAT(IsNotNull(TextArrayProperty, TEXT("TArray<FText> member should reflect")));
		ASSERT_THAT(IsNotNull(VectorArrayProperty, TEXT("TArray<FVector> member should reflect")));
		ASSERT_THAT(IsNotNull(ActorArrayProperty, TEXT("TArray<AActor> member should reflect")));
		ASSERT_THAT(IsNotNull(IntSetProperty, TEXT("TSet<int> member should reflect")));
		ASSERT_THAT(IsNotNull(StringSetProperty, TEXT("TSet<FString> member should reflect")));
		ASSERT_THAT(IsNotNull(NameSetProperty, TEXT("TSet<FName> member should reflect")));
		ASSERT_THAT(IsNotNull(VectorSetProperty, TEXT("TSet<FVector> member should reflect")));
		ASSERT_THAT(IsNotNull(IntToStringMapProperty, TEXT("TMap<int, FString> member should reflect")));
		ASSERT_THAT(IsNotNull(IntToNameMapProperty, TEXT("TMap<int, FName> member should reflect")));
		ASSERT_THAT(IsNotNull(IntToTextMapProperty, TEXT("TMap<int, FText> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToIntMapProperty, TEXT("TMap<FName, int> member should reflect")));
		ASSERT_THAT(IsNotNull(StringToIntMapProperty, TEXT("TMap<FString, int> member should reflect")));
		ASSERT_THAT(IsNotNull(StringToNameMapProperty, TEXT("TMap<FString, FName> member should reflect")));
		ASSERT_THAT(IsNotNull(StringToTextMapProperty, TEXT("TMap<FString, FText> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToStringMapProperty, TEXT("TMap<FName, FString> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToTextMapProperty, TEXT("TMap<FName, FText> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToNameMapProperty, TEXT("TMap<FName, FName> member should reflect")));
		ASSERT_THAT(IsNotNull(IntToVectorMapProperty, TEXT("TMap<int, FVector> member should reflect")));
		if (IntArrayProperty == nullptr || BoolArrayProperty == nullptr || DoubleArrayProperty == nullptr || StringArrayProperty == nullptr || NameArrayProperty == nullptr
			|| TextArrayProperty == nullptr || VectorArrayProperty == nullptr || ActorArrayProperty == nullptr || IntSetProperty == nullptr
			|| StringSetProperty == nullptr || NameSetProperty == nullptr || VectorSetProperty == nullptr || IntToStringMapProperty == nullptr
			|| IntToNameMapProperty == nullptr || IntToTextMapProperty == nullptr || NameToIntMapProperty == nullptr || StringToIntMapProperty == nullptr
			|| StringToNameMapProperty == nullptr || StringToTextMapProperty == nullptr || NameToStringMapProperty == nullptr || NameToTextMapProperty == nullptr
			|| NameToNameMapProperty == nullptr || IntToVectorMapProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(IntArrayProperty->Inner->IsA<FIntProperty>(), TEXT("TArray<int> should use FIntProperty inner")));
		ASSERT_THAT(IsTrue(BoolArrayProperty->Inner->IsA<FBoolProperty>(), TEXT("TArray<bool> should use FBoolProperty inner")));
		ASSERT_THAT(IsTrue(DoubleArrayProperty->Inner->IsA<FDoubleProperty>(), TEXT("TArray<double> should use FDoubleProperty inner")));
		ASSERT_THAT(IsTrue(StringArrayProperty->Inner->IsA<FStrProperty>(), TEXT("TArray<FString> should use FStrProperty inner")));
		ASSERT_THAT(IsTrue(NameArrayProperty->Inner->IsA<FNameProperty>(), TEXT("TArray<FName> should use FNameProperty inner")));
		ASSERT_THAT(IsTrue(TextArrayProperty->Inner->IsA<FTextProperty>(), TEXT("TArray<FText> should use FTextProperty inner")));
		ASSERT_THAT(IsTrue(VectorArrayProperty->Inner->IsA<FStructProperty>(), TEXT("TArray<FVector> should use FStructProperty inner")));
		ASSERT_THAT(IsTrue(ActorArrayProperty->Inner->IsA<FObjectPropertyBase>(), TEXT("TArray<AActor> should use object inner")));
		ASSERT_THAT(IsTrue(IntSetProperty->ElementProp->IsA<FIntProperty>(), TEXT("TSet<int> should use FIntProperty element")));
		ASSERT_THAT(IsTrue(StringSetProperty->ElementProp->IsA<FStrProperty>(), TEXT("TSet<FString> should use FStrProperty element")));
		ASSERT_THAT(IsTrue(NameSetProperty->ElementProp->IsA<FNameProperty>(), TEXT("TSet<FName> should use FNameProperty element")));
		ASSERT_THAT(IsTrue(VectorSetProperty->ElementProp->IsA<FStructProperty>(), TEXT("TSet<FVector> should use FStructProperty element")));
		ASSERT_THAT(IsTrue(IntToStringMapProperty->KeyProp->IsA<FIntProperty>(), TEXT("TMap<int, FString> should use FIntProperty key")));
		ASSERT_THAT(IsTrue(IntToStringMapProperty->ValueProp->IsA<FStrProperty>(), TEXT("TMap<int, FString> should use FStrProperty value")));
		ASSERT_THAT(IsTrue(IntToNameMapProperty->KeyProp->IsA<FIntProperty>(), TEXT("TMap<int, FName> should use FIntProperty key")));
		ASSERT_THAT(IsTrue(IntToNameMapProperty->ValueProp->IsA<FNameProperty>(), TEXT("TMap<int, FName> should use FNameProperty value")));
		ASSERT_THAT(IsTrue(IntToTextMapProperty->KeyProp->IsA<FIntProperty>(), TEXT("TMap<int, FText> should use FIntProperty key")));
		ASSERT_THAT(IsTrue(IntToTextMapProperty->ValueProp->IsA<FTextProperty>(), TEXT("TMap<int, FText> should use FTextProperty value")));
		ASSERT_THAT(IsTrue(NameToIntMapProperty->KeyProp->IsA<FNameProperty>(), TEXT("TMap<FName, int> should use FNameProperty key")));
		ASSERT_THAT(IsTrue(NameToIntMapProperty->ValueProp->IsA<FIntProperty>(), TEXT("TMap<FName, int> should use FIntProperty value")));
		ASSERT_THAT(IsTrue(StringToIntMapProperty->KeyProp->IsA<FStrProperty>(), TEXT("TMap<FString, int> should use FStrProperty key")));
		ASSERT_THAT(IsTrue(StringToIntMapProperty->ValueProp->IsA<FIntProperty>(), TEXT("TMap<FString, int> should use FIntProperty value")));
		ASSERT_THAT(IsTrue(StringToNameMapProperty->KeyProp->IsA<FStrProperty>(), TEXT("TMap<FString, FName> should use FStrProperty key")));
		ASSERT_THAT(IsTrue(StringToNameMapProperty->ValueProp->IsA<FNameProperty>(), TEXT("TMap<FString, FName> should use FNameProperty value")));
		ASSERT_THAT(IsTrue(StringToTextMapProperty->KeyProp->IsA<FStrProperty>(), TEXT("TMap<FString, FText> should use FStrProperty key")));
		ASSERT_THAT(IsTrue(StringToTextMapProperty->ValueProp->IsA<FTextProperty>(), TEXT("TMap<FString, FText> should use FTextProperty value")));
		ASSERT_THAT(IsTrue(NameToStringMapProperty->KeyProp->IsA<FNameProperty>(), TEXT("TMap<FName, FString> should use FNameProperty key")));
		ASSERT_THAT(IsTrue(NameToStringMapProperty->ValueProp->IsA<FStrProperty>(), TEXT("TMap<FName, FString> should use FStrProperty value")));
		ASSERT_THAT(IsTrue(NameToTextMapProperty->KeyProp->IsA<FNameProperty>(), TEXT("TMap<FName, FText> should use FNameProperty key")));
		ASSERT_THAT(IsTrue(NameToTextMapProperty->ValueProp->IsA<FTextProperty>(), TEXT("TMap<FName, FText> should use FTextProperty value")));
		ASSERT_THAT(IsTrue(NameToNameMapProperty->KeyProp->IsA<FNameProperty>(), TEXT("TMap<FName, FName> should use FNameProperty key")));
		ASSERT_THAT(IsTrue(NameToNameMapProperty->ValueProp->IsA<FNameProperty>(), TEXT("TMap<FName, FName> should use FNameProperty value")));
		ASSERT_THAT(IsTrue(IntToVectorMapProperty->KeyProp->IsA<FIntProperty>(), TEXT("TMap<int, FVector> should use FIntProperty key")));
		ASSERT_THAT(IsTrue(IntToVectorMapProperty->ValueProp->IsA<FStructProperty>(), TEXT("TMap<int, FVector> should use FStructProperty value")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ActorClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("container member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("IntArray"), Count), TEXT("TArray<int> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<int> should hold two values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntArray[0]"), 7, TEXT("TArray<int>[0] should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntArray[1]"), 11, TEXT("TArray<int>[1] should round-trip"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("BoolArray"), Count), TEXT("TArray<bool> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<bool> should hold two values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolArray[0]"), true, TEXT("TArray<bool>[0] should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolArray[1]"), false, TEXT("TArray<bool>[1] should round-trip"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("DoubleArray"), Count), TEXT("TArray<double> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<double> should hold two values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleArray[0]"), 2.25, TEXT("TArray<double>[0] should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleArray[1]"), 4.5, TEXT("TArray<double>[1] should round-trip"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("StringArray"), Count), TEXT("TArray<FString> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<FString> should hold two values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("StringArray[0]"), FString(TEXT("First")), TEXT("TArray<FString>[0] should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("StringArray[1]"), FString(TEXT("Second")), TEXT("TArray<FString>[1] should round-trip"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("NameArray"), Count), TEXT("TArray<FName> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<FName> should hold two values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("NameArray[0]"), FName(TEXT("NameArrayFirst")), TEXT("TArray<FName>[0] should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("NameArray[1]"), FName(TEXT("NameArraySecond")), TEXT("TArray<FName>[1] should round-trip"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("TextArray"), Count), TEXT("TArray<FText> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<FText> should hold two values")));
		FText TextValue;
		ASSERT_THAT(IsTrue(GetTextByPath(*TestRunner, Actor, TEXT("TextArray[0]"), TextValue), TEXT("TArray<FText>[0] should be readable")));
		ASSERT_THAT(AreEqual(FString(TEXT("TextFirst")), TextValue.ToString(), TEXT("TArray<FText>[0] should round-trip")));
		ASSERT_THAT(IsTrue(GetTextByPath(*TestRunner, Actor, TEXT("TextArray[1]"), TextValue), TEXT("TArray<FText>[1] should be readable")));
		ASSERT_THAT(AreEqual(FString(TEXT("TextSecond")), TextValue.ToString(), TEXT("TArray<FText>[1] should round-trip")));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("VectorArray"), Count), TEXT("TArray<FVector> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<FVector> should hold two values")));
		FVector VectorValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("VectorArray[0]"), VectorValue), TEXT("TArray<FVector>[0] should be readable")));
		ASSERT_THAT(IsTrue(VectorValue.Equals(FVector(1, 2, 3), 0.001), TEXT("TArray<FVector>[0] should round-trip")));
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("VectorArray[1]"), VectorValue), TEXT("TArray<FVector>[1] should be readable")));
		ASSERT_THAT(IsTrue(VectorValue.Equals(FVector(4, 5, 6), 0.001), TEXT("TArray<FVector>[1] should round-trip")));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ActorArray"), Count), TEXT("TArray<AActor> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<AActor> should hold two values")));
		UObject* ActorArrayFirst = nullptr;
		UObject* ActorArraySecond = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ActorArray[0]"), ActorArrayFirst), TEXT("TArray<AActor>[0] should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ActorArray[1]"), ActorArraySecond), TEXT("TArray<AActor>[1] should be readable")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), ActorArrayFirst, TEXT("TArray<AActor>[0] should store this actor")));
		ASSERT_THAT(IsTrue(ActorArraySecond != nullptr && ActorArraySecond->IsA(TargetActorClass), TEXT("TArray<AActor>[1] should store the spawned target actor")));

		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("IntSet"), Count), TEXT("TSet<int> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<int> should hold two values")));
		ASSERT_THAT(IsTrue(SetContainsByPath<int32>(*TestRunner, Actor, TEXT("IntSet"), 13), TEXT("TSet<int> should contain 13")));
		ASSERT_THAT(IsTrue(SetContainsByPath<int32>(*TestRunner, Actor, TEXT("IntSet"), 17), TEXT("TSet<int> should contain 17")));

		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("StringSet"), Count), TEXT("TSet<FString> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<FString> should deduplicate repeated values")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FString>(*TestRunner, Actor, TEXT("StringSet"), FString(TEXT("SetAlpha"))), TEXT("TSet<FString> should contain SetAlpha")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FString>(*TestRunner, Actor, TEXT("StringSet"), FString(TEXT("SetBeta"))), TEXT("TSet<FString> should contain SetBeta")));

		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("NameSet"), Count), TEXT("TSet<FName> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<FName> should hold two values")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FName>(*TestRunner, Actor, TEXT("NameSet"), FName(TEXT("FirstName"))), TEXT("TSet<FName> should contain FirstName")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FName>(*TestRunner, Actor, TEXT("NameSet"), FName(TEXT("SecondName"))), TEXT("TSet<FName> should contain SecondName")));

		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("VectorSet"), Count), TEXT("TSet<FVector> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<FVector> should hold two values")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FVector>(*TestRunner, Actor, TEXT("VectorSet"), FVector::ForwardVector), TEXT("TSet<FVector> should contain ForwardVector")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FVector>(*TestRunner, Actor, TEXT("VectorSet"), FVector::RightVector), TEXT("TSet<FVector> should contain RightVector")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToStringMap"), Count), TEXT("TMap<int, FString> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int, FString> should hold two values")));
		FString StringMapValue;
		ASSERT_THAT(IsTrue(GetMapValueByPath<int32, FStrProperty, FString>(*TestRunner, Actor, TEXT("IntToStringMap"), 19, StringMapValue), TEXT("TMap<int, FString> should contain key 19")));
		ASSERT_THAT(AreEqual(FString(TEXT("Nineteen")), StringMapValue, TEXT("TMap<int, FString>[19] should round-trip")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<int32, FStrProperty, FString>(*TestRunner, Actor, TEXT("IntToStringMap"), 23, StringMapValue), TEXT("TMap<int, FString> should contain key 23")));
		ASSERT_THAT(AreEqual(FString(TEXT("TwentyThree")), StringMapValue, TEXT("TMap<int, FString>[23] should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToNameMap"), Count), TEXT("TMap<int, FName> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int, FName> should hold two values")));
		FName NameMapValue;
		ASSERT_THAT(IsTrue(GetMapValueByPath<int32, FNameProperty, FName>(*TestRunner, Actor, TEXT("IntToNameMap"), 53, NameMapValue), TEXT("TMap<int, FName> should contain key 53")));
		ASSERT_THAT(AreEqual(FName(TEXT("FiftyThreeName")), NameMapValue, TEXT("TMap<int, FName>[53] should round-trip")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<int32, FNameProperty, FName>(*TestRunner, Actor, TEXT("IntToNameMap"), 59, NameMapValue), TEXT("TMap<int, FName> should contain key 59")));
		ASSERT_THAT(AreEqual(FName(TEXT("FiftyNineName")), NameMapValue, TEXT("TMap<int, FName>[59] should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToTextMap"), Count), TEXT("TMap<int, FText> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int, FText> should hold two values")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<int32, FTextProperty, FText>(*TestRunner, Actor, TEXT("IntToTextMap"), 37, TextValue), TEXT("TMap<int, FText> should contain key 37")));
		ASSERT_THAT(AreEqual(FString(TEXT("ThirtySevenText")), TextValue.ToString(), TEXT("TMap<int, FText>[37] should round-trip")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<int32, FTextProperty, FText>(*TestRunner, Actor, TEXT("IntToTextMap"), 41, TextValue), TEXT("TMap<int, FText> should contain key 41")));
		ASSERT_THAT(AreEqual(FString(TEXT("FortyOneText")), TextValue.ToString(), TEXT("TMap<int, FText>[41] should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToIntMap"), Count), TEXT("TMap<FName, int> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FName, int> should hold two values")));
		int32 IntMapValue = 0;
		ASSERT_THAT(IsTrue(GetMapValueByPath<FName, FIntProperty, int32>(*TestRunner, Actor, TEXT("NameToIntMap"), FName(TEXT("Alpha")), IntMapValue), TEXT("TMap<FName, int> should contain key Alpha")));
		ASSERT_THAT(AreEqual(29, IntMapValue, TEXT("TMap<FName, int>[Alpha] should round-trip")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<FName, FIntProperty, int32>(*TestRunner, Actor, TEXT("NameToIntMap"), FName(TEXT("Beta")), IntMapValue), TEXT("TMap<FName, int> should contain key Beta")));
		ASSERT_THAT(AreEqual(31, IntMapValue, TEXT("TMap<FName, int>[Beta] should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StringToIntMap"), Count), TEXT("TMap<FString, int> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FString, int> should hold two values")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<FString, FIntProperty, int32>(*TestRunner, Actor, TEXT("StringToIntMap"), FString(TEXT("ScoreA")), IntMapValue), TEXT("TMap<FString, int> should contain key ScoreA")));
		ASSERT_THAT(AreEqual(43, IntMapValue, TEXT("TMap<FString, int>[ScoreA] should round-trip")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<FString, FIntProperty, int32>(*TestRunner, Actor, TEXT("StringToIntMap"), FString(TEXT("ScoreB")), IntMapValue), TEXT("TMap<FString, int> should contain key ScoreB")));
		ASSERT_THAT(AreEqual(47, IntMapValue, TEXT("TMap<FString, int>[ScoreB] should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StringToNameMap"), Count), TEXT("TMap<FString, FName> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FString, FName> should hold one value")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<FString, FNameProperty, FName>(*TestRunner, Actor, TEXT("StringToNameMap"), FString(TEXT("StringNameKey")), NameMapValue), TEXT("TMap<FString, FName> should contain StringNameKey")));
		ASSERT_THAT(AreEqual(FName(TEXT("StringNameValue")), NameMapValue, TEXT("TMap<FString, FName> value should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StringToTextMap"), Count), TEXT("TMap<FString, FText> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FString, FText> should hold one value")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<FString, FTextProperty, FText>(*TestRunner, Actor, TEXT("StringToTextMap"), FString(TEXT("StringTextKey")), TextValue), TEXT("TMap<FString, FText> should contain StringTextKey")));
		ASSERT_THAT(AreEqual(FString(TEXT("String Text Value")), TextValue.ToString(), TEXT("TMap<FString, FText> value should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToStringMap"), Count), TEXT("TMap<FName, FString> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName, FString> should hold one value")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<FName, FStrProperty, FString>(*TestRunner, Actor, TEXT("NameToStringMap"), FName(TEXT("NameStringKey")), StringMapValue), TEXT("TMap<FName, FString> should contain NameStringKey")));
		ASSERT_THAT(AreEqual(FString(TEXT("Name String Value")), StringMapValue, TEXT("TMap<FName, FString> value should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToTextMap"), Count), TEXT("TMap<FName, FText> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName, FText> should hold one value")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<FName, FTextProperty, FText>(*TestRunner, Actor, TEXT("NameToTextMap"), FName(TEXT("NameTextKey")), TextValue), TEXT("TMap<FName, FText> should contain NameTextKey")));
		ASSERT_THAT(AreEqual(FString(TEXT("Name Text Value")), TextValue.ToString(), TEXT("TMap<FName, FText> value should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToNameMap"), Count), TEXT("TMap<FName, FName> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName, FName> should hold one value")));
		ASSERT_THAT(IsTrue(GetMapValueByPath<FName, FNameProperty, FName>(*TestRunner, Actor, TEXT("NameToNameMap"), FName(TEXT("OuterName")), NameMapValue), TEXT("TMap<FName, FName> should contain OuterName")));
		ASSERT_THAT(AreEqual(FName(TEXT("InnerName")), NameMapValue, TEXT("TMap<FName, FName> value should round-trip")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToVectorMap"), Count), TEXT("TMap<int, FVector> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int, FVector> should hold two values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorMapFirstX"), 1.0, TEXT("TMap<int, FVector> key 1 X should round-trip through runtime map access"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorMapSecondY"), 7.0, TEXT("TMap<int, FVector> key 2 Y should round-trip through runtime map access"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorMapSecondZ"), 8.0, TEXT("TMap<int, FVector> runtime index read should round-trip"))));
	}

	void UClassEnumContainerMemberMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_EnumContainerMemberMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UENUM(BlueprintType)
			enum EUClassPropertyContainerState
			{
				Idle,
				Armed,
				Fired
			}

			UCLASS()
			class ACoverageUClassEnumContainerMemberActor : AActor
			{
				UPROPERTY()
				TArray<EUClassPropertyContainerState> StateArray;

				UPROPERTY()
				TSet<EUClassPropertyContainerState> StateSet;

				UPROPERTY()
				TMap<EUClassPropertyContainerState, int> StateToScore;

				UPROPERTY()
				TMap<int, EUClassPropertyContainerState> ScoreToState;

				UPROPERTY()
				bool bSetContainsArmed = false;

				UPROPERTY()
				int ArmedScore = 0;

				UPROPERTY()
				bool bScoreToStateFired = false;

				UPROPERTY()
				int ArraySecondValue = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					StateArray.Add(EUClassPropertyContainerState::Idle);
					StateArray.Add(EUClassPropertyContainerState::Fired);
					StateArray.Add(EUClassPropertyContainerState::Armed);
					ArraySecondValue = int(StateArray[1]);

					StateSet.Add(EUClassPropertyContainerState::Idle);
					StateSet.Add(EUClassPropertyContainerState::Armed);
					StateSet.Add(EUClassPropertyContainerState::Armed);
					bSetContainsArmed = StateSet.Contains(EUClassPropertyContainerState::Armed);

					StateToScore.Add(EUClassPropertyContainerState::Idle, 10);
					StateToScore.Add(EUClassPropertyContainerState::Armed, 20);
					StateToScore.Find(EUClassPropertyContainerState::Armed, ArmedScore);

					ScoreToState.Add(1, EUClassPropertyContainerState::Idle);
					ScoreToState.Add(2, EUClassPropertyContainerState::Fired);
					bScoreToStateFired = ScoreToState[2] == EUClassPropertyContainerState::Fired;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyEnumContainerMemberMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ScriptClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassEnumContainerMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("enum container member actor should be generated")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FArrayProperty* StateArrayProperty = FindFProperty<FArrayProperty>(ScriptClass, TEXT("StateArray"));
		FSetProperty* StateSetProperty = FindFProperty<FSetProperty>(ScriptClass, TEXT("StateSet"));
		FMapProperty* StateToScoreProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StateToScore"));
		FMapProperty* ScoreToStateProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("ScoreToState"));
		ASSERT_THAT(IsNotNull(StateArrayProperty, TEXT("TArray<UENUM> member should reflect")));
		ASSERT_THAT(IsNotNull(StateSetProperty, TEXT("TSet<UENUM> member should reflect")));
		ASSERT_THAT(IsNotNull(StateToScoreProperty, TEXT("TMap<UENUM,int> member should reflect")));
		ASSERT_THAT(IsNotNull(ScoreToStateProperty, TEXT("TMap<int,UENUM> member should reflect")));
		if (StateArrayProperty == nullptr || StateSetProperty == nullptr || StateToScoreProperty == nullptr || ScoreToStateProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(CastField<FEnumProperty>(StateArrayProperty->Inner), TEXT("TArray<UENUM> inner should be FEnumProperty")));
		ASSERT_THAT(IsNotNull(CastField<FEnumProperty>(StateSetProperty->ElementProp), TEXT("TSet<UENUM> element should be FEnumProperty")));
		ASSERT_THAT(IsNotNull(CastField<FEnumProperty>(StateToScoreProperty->KeyProp), TEXT("TMap<UENUM,int> key should be FEnumProperty")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(StateToScoreProperty->ValueProp), TEXT("TMap<UENUM,int> value should be FIntProperty")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(ScoreToStateProperty->KeyProp), TEXT("TMap<int,UENUM> key should be FIntProperty")));
		ASSERT_THAT(IsNotNull(CastField<FEnumProperty>(ScoreToStateProperty->ValueProp), TEXT("TMap<int,UENUM> value should be FEnumProperty")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("enum container member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("StateArray"), Count), TEXT("TArray<UENUM> count should be readable")));
		ASSERT_THAT(AreEqual(3, Count, TEXT("TArray<UENUM> should hold three entries")));
		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("StateSet"), Count), TEXT("TSet<UENUM> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<UENUM> should deduplicate duplicate entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StateToScore"), Count), TEXT("TMap<UENUM,int> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<UENUM,int> should hold two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("ScoreToState"), Count), TEXT("TMap<int,UENUM> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int,UENUM> should hold two entries")));

		int64 EnumValue = INDEX_NONE;
		ASSERT_THAT(IsTrue(GetEnumByPath(*TestRunner, Actor, TEXT("StateArray[1]"), EnumValue), TEXT("TArray<UENUM>[1] should be readable")));
		ASSERT_THAT(AreEqual(2LL, EnumValue, TEXT("TArray<UENUM>[1] should preserve Fired")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ArraySecondValue"), 2, TEXT("AS runtime should read enum array values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSetContainsArmed"), true, TEXT("AS runtime should find enum set values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ArmedScore"), 20, TEXT("AS runtime should find enum-keyed map values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bScoreToStateFired"), true, TEXT("AS runtime should read enum map values"))));
	}

	void UClassScriptStructMemberContainerMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_ScriptStructMemberContainerMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FUClassPropertyStructPayload
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				UPROPERTY()
				FString Label;

				bool opEquals(const FUClassPropertyStructPayload& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 613) + Tag.GetHash();
				}
			}

			UCLASS()
			class ACoverageUClassScriptStructMemberActor : AActor
			{
				UPROPERTY()
				FUClassPropertyStructPayload DirectPayload;

				UPROPERTY()
				TArray<FUClassPropertyStructPayload> PayloadArray;

				UPROPERTY()
				TMap<int, FUClassPropertyStructPayload> PayloadMap;

				FUClassPropertyStructPayload MakePayload(int ID, FName Tag, FString Label)
				{
					FUClassPropertyStructPayload Payload;
					Payload.ID = ID;
					Payload.Tag = Tag;
					Payload.Label = Label;
					return Payload;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					DirectPayload = MakePayload(11, FName("Direct"), "DirectLabel");
					PayloadArray.Add(MakePayload(21, FName("ArrayA"), "ArrayLabelA"));
					PayloadArray.Add(MakePayload(22, FName("ArrayB"), "ArrayLabelB"));
					PayloadMap.Add(31, MakePayload(31, FName("MapA"), "MapLabelA"));
					PayloadMap.Add(32, MakePayload(32, FName("MapB"), "MapLabelB"));
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyScriptStructMemberContainerMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ScriptClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassScriptStructMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("script USTRUCT member actor should be generated")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DirectPayloadProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("DirectPayload"));
		FArrayProperty* PayloadArrayProperty = FindFProperty<FArrayProperty>(ScriptClass, TEXT("PayloadArray"));
		FMapProperty* PayloadMapProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("PayloadMap"));
		ASSERT_THAT(IsNotNull(DirectPayloadProperty, TEXT("script USTRUCT direct member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(PayloadArrayProperty, TEXT("TArray<script USTRUCT> member should reflect as FArrayProperty")));
		ASSERT_THAT(IsNotNull(PayloadMapProperty, TEXT("TMap<int, script USTRUCT> member should reflect as FMapProperty")));
		if (DirectPayloadProperty == nullptr || PayloadArrayProperty == nullptr || PayloadMapProperty == nullptr)
		{
			return;
		}

		FStructProperty* ArrayInnerProperty = CastField<FStructProperty>(PayloadArrayProperty->Inner);
		FStructProperty* MapValueProperty = CastField<FStructProperty>(PayloadMapProperty->ValueProp);
		ASSERT_THAT(IsNotNull(ArrayInnerProperty, TEXT("TArray<script USTRUCT> inner should be FStructProperty")));
		ASSERT_THAT(IsNotNull(MapValueProperty, TEXT("TMap<int, script USTRUCT> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(PayloadMapProperty->KeyProp), TEXT("TMap<int, script USTRUCT> key should be FIntProperty")));
		if (ArrayInnerProperty == nullptr || MapValueProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(DirectPayloadProperty->Struct, ArrayInnerProperty->Struct, TEXT("direct and array script USTRUCT members should share type identity")));
		ASSERT_THAT(AreEqual(DirectPayloadProperty->Struct, MapValueProperty->Struct, TEXT("direct and map-value script USTRUCT members should share type identity")));
		UScriptStruct::ICppStructOps* StructOps = DirectPayloadProperty->Struct != nullptr ? DirectPayloadProperty->Struct->GetCppStructOps() : nullptr;
		ASSERT_THAT(IsNotNull(StructOps, TEXT("hashable script USTRUCT member should expose CppStructOps")));
		if (StructOps == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructOps->HasGetTypeHash(), TEXT("hashable script USTRUCT member should expose GetTypeHash for set membership")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("script USTRUCT member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DirectPayload.ID"), 11, TEXT("direct script USTRUCT int member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("DirectPayload.Tag"), FName(TEXT("Direct")), TEXT("direct script USTRUCT FName member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("DirectPayload.Label"), FString(TEXT("DirectLabel")), TEXT("direct script USTRUCT FString member should round-trip"))));

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("PayloadArray"), Count), TEXT("TArray<script USTRUCT> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<script USTRUCT> should hold two values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("PayloadArray[0].ID"), 21, TEXT("TArray<script USTRUCT>[0].ID should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("PayloadArray[1].Tag"), FName(TEXT("ArrayB")), TEXT("TArray<script USTRUCT>[1].Tag should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("PayloadArray[1].Label"), FString(TEXT("ArrayLabelB")), TEXT("TArray<script USTRUCT>[1].Label should round-trip"))));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("PayloadMap"), Count), TEXT("TMap<int, script USTRUCT> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int, script USTRUCT> should hold two values")));
		FPropertyBindingPathIndirection MapLeaf;
		ASSERT_THAT(IsTrue(ResolvePathOnObject(*TestRunner, Actor, TEXT("PayloadMap"), MapLeaf), TEXT("PayloadMap path should resolve")));
		if (MapLeaf.GetPropertyAddress() == nullptr)
		{
			return;
		}
		FScriptMapHelper MapHelper(PayloadMapProperty, MapLeaf.GetPropertyAddress());
		const void* MapValueAddress = nullptr;
		for (int32 SparseIndex = 0; SparseIndex < MapHelper.GetMaxIndex(); ++SparseIndex)
		{
			if (!MapHelper.IsValidIndex(SparseIndex))
			{
				continue;
			}

			if (*reinterpret_cast<const int32*>(MapHelper.GetKeyPtr(SparseIndex)) == 32)
			{
				MapValueAddress = MapHelper.GetValuePtr(SparseIndex);
				break;
			}
		}
		ASSERT_THAT(IsNotNull(MapValueAddress, TEXT("TMap<int, script USTRUCT> should contain key 32")));
		if (MapValueAddress == nullptr || MapValueProperty->Struct == nullptr)
		{
			return;
		}

		FIntProperty* IDProperty = FindFProperty<FIntProperty>(MapValueProperty->Struct, TEXT("ID"));
		FNameProperty* TagProperty = FindFProperty<FNameProperty>(MapValueProperty->Struct, TEXT("Tag"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(MapValueProperty->Struct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(IDProperty, TEXT("script USTRUCT map value should expose ID")));
		ASSERT_THAT(IsNotNull(TagProperty, TEXT("script USTRUCT map value should expose Tag")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("script USTRUCT map value should expose Label")));
		if (IDProperty == nullptr || TagProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(32, IDProperty->GetPropertyValue_InContainer(MapValueAddress), TEXT("TMap<int, script USTRUCT> should preserve ID")));
		ASSERT_THAT(AreEqual(FName(TEXT("MapB")), TagProperty->GetPropertyValue_InContainer(MapValueAddress), TEXT("TMap<int, script USTRUCT> should preserve Tag")));
		ASSERT_THAT(AreEqual(FString(TEXT("MapLabelB")), LabelProperty->GetPropertyValue_InContainer(MapValueAddress), TEXT("TMap<int, script USTRUCT> should preserve Label")));
	}
};

TEST_CASE("AngelscriptBind.Game.UClassValueContainersCoverage.UClassContainerMemberMatrix", "[Game][UClassValueContainersCoverage]")
{
	FBindFixture_RuntimeUClassValueContainersCoverageTests_UClassValueContainersCoverage_0 FixtureInstance;
	FixtureInstance.UClassContainerMemberMatrix();
}
TEST_CASE("AngelscriptBind.Game.UClassValueContainersCoverage.UClassEnumContainerMemberMatrix", "[Game][UClassValueContainersCoverage]")
{
	FBindFixture_RuntimeUClassValueContainersCoverageTests_UClassValueContainersCoverage_0 FixtureInstance;
	FixtureInstance.UClassEnumContainerMemberMatrix();
}
TEST_CASE("AngelscriptBind.Game.UClassValueContainersCoverage.UClassScriptStructMemberContainerMatrix", "[Game][UClassValueContainersCoverage]")
{
	FBindFixture_RuntimeUClassValueContainersCoverageTests_UClassValueContainersCoverage_0 FixtureInstance;
	FixtureInstance.UClassScriptStructMemberContainerMatrix();
}


#endif
