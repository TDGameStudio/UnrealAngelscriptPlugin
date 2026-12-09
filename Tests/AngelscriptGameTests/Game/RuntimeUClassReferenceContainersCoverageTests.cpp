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

struct FBindFixture_RuntimeUClassReferenceContainersCoverageTests_UClassReferenceContainersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UClassReferenceContainersCoverage = FBindFixture_RuntimeUClassReferenceContainersCoverageTests_UClassReferenceContainersCoverage_0;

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

	void UClassReferenceContainerMemberMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_ReferenceContainerMemberMatrix"));

		const FString ScriptSource =
			FString(TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPropertyReferenceContainerObject : UObject
			{
				UPROPERTY()
				int ObjectValue = 0;
			}

			UCLASS()
			class ACoverageUClassPropertyReferenceContainerActor : AActor
			{
				UPROPERTY()
				TArray<AActor> ActorArray;

				UPROPERTY()
				TArray<UCoverageUClassPropertyReferenceContainerObject> ObjectArray;

				UPROPERTY(Instanced)
				TArray<UCoverageUClassPropertyReferenceContainerObject> InstancedObjectArray;

				UPROPERTY()
				TArray<TSubclassOf<AActor>> ActorClassArray;

				UPROPERTY()
				TArray<TWeakObjectPtr<AActor>> WeakActorArray;

				UPROPERTY()
				TArray<TWeakObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> WeakScriptActorArray;

				UPROPERTY()
				TArray<TWeakObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> WeakScriptObjectArray;

				UPROPERTY()
				TArray<TSoftObjectPtr<AActor>> SoftActorArray;

				UPROPERTY()
				TArray<TSoftObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> SoftScriptActorArray;

				UPROPERTY()
				TArray<TSoftObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> SoftScriptObjectArray;

				UPROPERTY()
				TArray<TSoftClassPtr<AActor>> SoftActorClassArray;

				UPROPERTY()
				TArray<TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>> SoftScriptActorClassArray;

				UPROPERTY()
				TSet<AActor> ActorSet;

				UPROPERTY()
				TSet<TSubclassOf<AActor>> ActorClassSet;

				UPROPERTY()
				TMap<FName, AActor> NameToActorMap;

				UPROPERTY()
				TMap<FName, UCoverageUClassPropertyReferenceContainerObject> NameToObjectMap;

				UPROPERTY(Instanced)
				TMap<FName, UCoverageUClassPropertyReferenceContainerObject> NameToInstancedObjectMap;

				UPROPERTY()
				TMap<FName, TSubclassOf<AActor>> NameToClassMap;

				UPROPERTY()
				TMap<int, TWeakObjectPtr<AActor>> IntToWeakActorMap;

				UPROPERTY()
				TMap<FName, TWeakObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToWeakScriptActorMap;

				UPROPERTY()
				TMap<FName, TWeakObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> NameToWeakScriptObjectMap;

				UPROPERTY()
				TMap<int, TSoftObjectPtr<AActor>> IntToSoftActorMap;

				UPROPERTY()
				TMap<FName, TSoftObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToSoftScriptActorMap;

				UPROPERTY()
				TMap<FName, TSoftObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> NameToSoftScriptObjectMap;

				UPROPERTY()
				TMap<FName, TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToSoftScriptClassMap;

				UPROPERTY()
				int ObjectArrayValueSum = 0;

				UPROPERTY()
				int InstancedObjectArrayValueSum = 0;

				UPROPERTY()
				bool bActorSetDeduplicated = false;

				UPROPERTY()
				bool bActorClassSetContainsScriptClass = false;

				UPROPERTY()
				bool bNameToActorFoundSelf = false;

				UPROPERTY()
				bool bNameToObjectFound = false;

				UPROPERTY()
				bool bNameToInstancedObjectFound = false;

				UPROPERTY()
				bool bNameToClassFound = false;

				UPROPERTY()
				bool bNameToWeakFound = false;

				UPROPERTY()
				bool bNameToWeakScriptFound = false;

				UPROPERTY()
				bool bNameToSoftFound = false;

				UPROPERTY()
				bool bNameToSoftScriptFound = false;

				UPROPERTY()
				bool bNameToSoftScriptClassFound = false;
				)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

				UCoverageUClassPropertyReferenceContainerObject MakeObject(FName ObjectName, int Value)
				{
					UCoverageUClassPropertyReferenceContainerObject ObjectValue =
						Cast<UCoverageUClassPropertyReferenceContainerObject>(
							NewObject(this, UCoverageUClassPropertyReferenceContainerObject::StaticClass(), ObjectName));
					ObjectValue.ObjectValue = Value;
					return ObjectValue;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					AActor OtherActor = SpawnActor(AActor::StaticClass());
					UCoverageUClassPropertyReferenceContainerObject FirstObject = MakeObject(FName("ReferenceContainerFirstObject"), 19);
					UCoverageUClassPropertyReferenceContainerObject SecondObject = MakeObject(FName("ReferenceContainerSecondObject"), 23);
					UCoverageUClassPropertyReferenceContainerObject FirstInstancedObject = MakeObject(FName("ReferenceContainerFirstInstancedObject"), 41);
					UCoverageUClassPropertyReferenceContainerObject SecondInstancedObject = MakeObject(FName("ReferenceContainerSecondInstancedObject"), 43);

					ActorArray.Add(this);
					ActorArray.Add(OtherActor);
					ObjectArray.Add(FirstObject);
					ObjectArray.Add(SecondObject);
					InstancedObjectArray.Add(FirstInstancedObject);
					InstancedObjectArray.Add(SecondInstancedObject);
					ActorClassArray.Add(AActor::StaticClass());
					ActorClassArray.Add(ACoverageUClassPropertyReferenceContainerActor::StaticClass());
					WeakActorArray.Add(this);
					WeakActorArray.Add(OtherActor);
					WeakScriptActorArray.Add(this);
					WeakScriptObjectArray.Add(FirstObject);
					SoftActorArray.Add(this);
					SoftActorArray.Add(OtherActor);
					SoftScriptActorArray.Add(this);
					SoftScriptObjectArray.Add(FirstObject);
					SoftActorClassArray.Add(TSoftClassPtr<AActor>(AActor::StaticClass()));
					SoftActorClassArray.Add(TSoftClassPtr<AActor>(ACoverageUClassPropertyReferenceContainerActor::StaticClass()));
					SoftScriptActorClassArray.Add(TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>(ACoverageUClassPropertyReferenceContainerActor::StaticClass()));

					ActorSet.Add(this);
					ActorSet.Add(this);
					ActorSet.Add(OtherActor);
					bActorSetDeduplicated = ActorSet.Num() == 2 && ActorSet.Contains(this) && ActorSet.Contains(OtherActor);
					ActorClassSet.Add(AActor::StaticClass());
					ActorClassSet.Add(ACoverageUClassPropertyReferenceContainerActor::StaticClass());
					bActorClassSetContainsScriptClass = ActorClassSet.Contains(ACoverageUClassPropertyReferenceContainerActor::StaticClass());

					NameToActorMap.Add(FName("Self"), this);
					NameToActorMap.Add(FName("Other"), OtherActor);
					NameToObjectMap.Add(FName("First"), FirstObject);
					NameToObjectMap.Add(FName("Second"), SecondObject);
					NameToInstancedObjectMap.Add(FName("First"), FirstInstancedObject);
					NameToInstancedObjectMap.Add(FName("Second"), SecondInstancedObject);
					NameToClassMap.Add(FName("NativeActor"), AActor::StaticClass());
					NameToClassMap.Add(FName("ScriptActor"), ACoverageUClassPropertyReferenceContainerActor::StaticClass());
					IntToWeakActorMap.Add(1, this);
					IntToWeakActorMap.Add(2, OtherActor);
					NameToWeakScriptActorMap.Add(FName("Self"), this);
					NameToWeakScriptObjectMap.Add(FName("Object"), FirstObject);
					IntToSoftActorMap.Add(1, this);
					IntToSoftActorMap.Add(2, OtherActor);
					NameToSoftScriptActorMap.Add(FName("Self"), this);
					NameToSoftScriptObjectMap.Add(FName("Object"), FirstObject);
					NameToSoftScriptClassMap.Add(FName("ScriptActor"), TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>(ACoverageUClassPropertyReferenceContainerActor::StaticClass()));

					ObjectArrayValueSum = ObjectArray[0].ObjectValue + ObjectArray[1].ObjectValue;
					InstancedObjectArrayValueSum = InstancedObjectArray[0].ObjectValue + InstancedObjectArray[1].ObjectValue;

					AActor FoundActor;
					UCoverageUClassPropertyReferenceContainerObject FoundObject;
					UCoverageUClassPropertyReferenceContainerObject FoundInstancedObject;
					TSubclassOf<AActor> FoundClass;
					TWeakObjectPtr<AActor> FoundWeakActor;
					TWeakObjectPtr<ACoverageUClassPropertyReferenceContainerActor> FoundWeakScriptActor;
					TWeakObjectPtr<UCoverageUClassPropertyReferenceContainerObject> FoundWeakScriptObject;
					TSoftObjectPtr<AActor> FoundSoftActor;
					TSoftObjectPtr<ACoverageUClassPropertyReferenceContainerActor> FoundSoftScriptActor;
					TSoftObjectPtr<UCoverageUClassPropertyReferenceContainerObject> FoundSoftScriptObject;
					TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor> FoundSoftScriptClass;
					bNameToActorFoundSelf = NameToActorMap.Find(FName("Self"), FoundActor) && FoundActor == this;
					bNameToObjectFound = NameToObjectMap.Find(FName("Second"), FoundObject) && FoundObject.ObjectValue == 23;
					bNameToInstancedObjectFound = NameToInstancedObjectMap.Find(FName("Second"), FoundInstancedObject) && FoundInstancedObject.ObjectValue == 43;
					bNameToClassFound = NameToClassMap.Find(FName("ScriptActor"), FoundClass) && FoundClass == ACoverageUClassPropertyReferenceContainerActor::StaticClass();
					bNameToWeakFound = IntToWeakActorMap.Find(2, FoundWeakActor) && FoundWeakActor.IsValid();
					bNameToWeakScriptFound =
						NameToWeakScriptActorMap.Find(FName("Self"), FoundWeakScriptActor) && FoundWeakScriptActor.IsValid()
						&& NameToWeakScriptObjectMap.Find(FName("Object"), FoundWeakScriptObject) && FoundWeakScriptObject.IsValid();
					bNameToSoftFound = IntToSoftActorMap.Find(2, FoundSoftActor) && FoundSoftActor.IsValid();
					bNameToSoftScriptFound =
						NameToSoftScriptActorMap.Find(FName("Self"), FoundSoftScriptActor) && FoundSoftScriptActor.IsValid()
						&& NameToSoftScriptObjectMap.Find(FName("Object"), FoundSoftScriptObject) && FoundSoftScriptObject.IsValid();
					bNameToSoftScriptClassFound =
						NameToSoftScriptClassMap.Find(FName("ScriptActor"), FoundSoftScriptClass)
						&& FoundSoftScriptClass == ACoverageUClassPropertyReferenceContainerActor::StaticClass();
				}
			}
			)AS"));

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyReferenceContainerMemberMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ObjectClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPropertyReferenceContainerObject"));
		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassPropertyReferenceContainerActor"));
		ASSERT_THAT(IsNotNull(ObjectClass, TEXT("reference container object class should be generated")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("reference container actor class should be generated")));
		if (ObjectClass == nullptr || ActorClass == nullptr)
		{
			return;
		}

		FArrayProperty* ActorArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("ActorArray"));
		FArrayProperty* ObjectArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("ObjectArray"));
		FArrayProperty* InstancedObjectArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("InstancedObjectArray"));
		FArrayProperty* ActorClassArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("ActorClassArray"));
		FArrayProperty* WeakActorArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("WeakActorArray"));
		FArrayProperty* WeakScriptActorArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("WeakScriptActorArray"));
		FArrayProperty* WeakScriptObjectArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("WeakScriptObjectArray"));
		FArrayProperty* SoftActorArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("SoftActorArray"));
		FArrayProperty* SoftScriptActorArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("SoftScriptActorArray"));
		FArrayProperty* SoftScriptObjectArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("SoftScriptObjectArray"));
		FArrayProperty* SoftActorClassArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("SoftActorClassArray"));
		FArrayProperty* SoftScriptActorClassArrayProperty = FindFProperty<FArrayProperty>(ActorClass, TEXT("SoftScriptActorClassArray"));
		FSetProperty* ActorSetProperty = FindFProperty<FSetProperty>(ActorClass, TEXT("ActorSet"));
		FSetProperty* ActorClassSetProperty = FindFProperty<FSetProperty>(ActorClass, TEXT("ActorClassSet"));
		FMapProperty* NameToActorMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToActorMap"));
		FMapProperty* NameToObjectMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToObjectMap"));
		FMapProperty* NameToInstancedObjectMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToInstancedObjectMap"));
		FMapProperty* NameToClassMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToClassMap"));
		FMapProperty* IntToWeakActorMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("IntToWeakActorMap"));
		FMapProperty* NameToWeakScriptActorMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToWeakScriptActorMap"));
		FMapProperty* NameToWeakScriptObjectMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToWeakScriptObjectMap"));
		FMapProperty* IntToSoftActorMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("IntToSoftActorMap"));
		FMapProperty* NameToSoftScriptActorMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToSoftScriptActorMap"));
		FMapProperty* NameToSoftScriptObjectMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToSoftScriptObjectMap"));
		FMapProperty* NameToSoftScriptClassMapProperty = FindFProperty<FMapProperty>(ActorClass, TEXT("NameToSoftScriptClassMap"));
		ASSERT_THAT(IsNotNull(ActorArrayProperty, TEXT("TArray<AActor> member should reflect")));
		ASSERT_THAT(IsNotNull(ObjectArrayProperty, TEXT("TArray<script UObject> member should reflect")));
		ASSERT_THAT(IsNotNull(InstancedObjectArrayProperty, TEXT("Instanced TArray<script UObject> member should reflect")));
		ASSERT_THAT(IsNotNull(ActorClassArrayProperty, TEXT("TArray<TSubclassOf<AActor>> member should reflect")));
		ASSERT_THAT(IsNotNull(WeakActorArrayProperty, TEXT("TArray<TWeakObjectPtr<AActor>> member should reflect")));
		ASSERT_THAT(IsNotNull(WeakScriptActorArrayProperty, TEXT("TArray<TWeakObjectPtr<script actor>> member should reflect")));
		ASSERT_THAT(IsNotNull(WeakScriptObjectArrayProperty, TEXT("TArray<TWeakObjectPtr<script UObject>> member should reflect")));
		ASSERT_THAT(IsNotNull(SoftActorArrayProperty, TEXT("TArray<TSoftObjectPtr<AActor>> member should reflect")));
		ASSERT_THAT(IsNotNull(SoftScriptActorArrayProperty, TEXT("TArray<TSoftObjectPtr<script actor>> member should reflect")));
		ASSERT_THAT(IsNotNull(SoftScriptObjectArrayProperty, TEXT("TArray<TSoftObjectPtr<script UObject>> member should reflect")));
		ASSERT_THAT(IsNotNull(SoftActorClassArrayProperty, TEXT("TArray<TSoftClassPtr<AActor>> member should reflect")));
		ASSERT_THAT(IsNotNull(SoftScriptActorClassArrayProperty, TEXT("TArray<TSoftClassPtr<script actor>> member should reflect")));
		ASSERT_THAT(IsNotNull(ActorSetProperty, TEXT("TSet<AActor> member should reflect")));
		ASSERT_THAT(IsNotNull(ActorClassSetProperty, TEXT("TSet<TSubclassOf<AActor>> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToActorMapProperty, TEXT("TMap<FName, AActor> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToObjectMapProperty, TEXT("TMap<FName, script UObject> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToInstancedObjectMapProperty, TEXT("Instanced TMap<FName, script UObject> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToClassMapProperty, TEXT("TMap<FName, TSubclassOf<AActor>> member should reflect")));
		ASSERT_THAT(IsNotNull(IntToWeakActorMapProperty, TEXT("TMap<int, TWeakObjectPtr<AActor>> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToWeakScriptActorMapProperty, TEXT("TMap<FName, TWeakObjectPtr<script actor>> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToWeakScriptObjectMapProperty, TEXT("TMap<FName, TWeakObjectPtr<script UObject>> member should reflect")));
		ASSERT_THAT(IsNotNull(IntToSoftActorMapProperty, TEXT("TMap<int, TSoftObjectPtr<AActor>> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToSoftScriptActorMapProperty, TEXT("TMap<FName, TSoftObjectPtr<script actor>> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToSoftScriptObjectMapProperty, TEXT("TMap<FName, TSoftObjectPtr<script UObject>> member should reflect")));
		ASSERT_THAT(IsNotNull(NameToSoftScriptClassMapProperty, TEXT("TMap<FName, TSoftClassPtr<script actor>> member should reflect")));
		if (ActorArrayProperty == nullptr || ObjectArrayProperty == nullptr || InstancedObjectArrayProperty == nullptr || ActorClassArrayProperty == nullptr
			|| WeakActorArrayProperty == nullptr || WeakScriptActorArrayProperty == nullptr || WeakScriptObjectArrayProperty == nullptr || SoftActorArrayProperty == nullptr
			|| SoftScriptActorArrayProperty == nullptr || SoftScriptObjectArrayProperty == nullptr || SoftActorClassArrayProperty == nullptr || SoftScriptActorClassArrayProperty == nullptr
			|| ActorSetProperty == nullptr || ActorClassSetProperty == nullptr || NameToActorMapProperty == nullptr || NameToObjectMapProperty == nullptr
			|| NameToInstancedObjectMapProperty == nullptr || NameToClassMapProperty == nullptr || IntToWeakActorMapProperty == nullptr
			|| NameToWeakScriptActorMapProperty == nullptr || NameToWeakScriptObjectMapProperty == nullptr || IntToSoftActorMapProperty == nullptr
			|| NameToSoftScriptActorMapProperty == nullptr || NameToSoftScriptObjectMapProperty == nullptr || NameToSoftScriptClassMapProperty == nullptr)
		{
			return;
		}

		const FObjectPropertyBase* ActorArrayInnerProperty = CastField<FObjectPropertyBase>(ActorArrayProperty->Inner);
		const FObjectPropertyBase* ObjectArrayInnerProperty = CastField<FObjectPropertyBase>(ObjectArrayProperty->Inner);
		const FObjectPropertyBase* InstancedObjectArrayInnerProperty = CastField<FObjectPropertyBase>(InstancedObjectArrayProperty->Inner);
		const FClassProperty* ActorClassArrayInnerProperty = CastField<FClassProperty>(ActorClassArrayProperty->Inner);
		const FObjectPropertyBase* NameToInstancedObjectMapValueProperty = CastField<FObjectPropertyBase>(NameToInstancedObjectMapProperty->ValueProp);
		const FWeakObjectProperty* WeakScriptActorArrayInnerProperty = CastField<FWeakObjectProperty>(WeakScriptActorArrayProperty->Inner);
		const FWeakObjectProperty* WeakScriptObjectArrayInnerProperty = CastField<FWeakObjectProperty>(WeakScriptObjectArrayProperty->Inner);
		const FSoftObjectProperty* SoftScriptActorArrayInnerProperty = CastField<FSoftObjectProperty>(SoftScriptActorArrayProperty->Inner);
		const FSoftObjectProperty* SoftScriptObjectArrayInnerProperty = CastField<FSoftObjectProperty>(SoftScriptObjectArrayProperty->Inner);
		const FSoftClassProperty* SoftScriptActorClassArrayInnerProperty = CastField<FSoftClassProperty>(SoftScriptActorClassArrayProperty->Inner);
		const FWeakObjectProperty* NameToWeakScriptActorMapValueProperty = CastField<FWeakObjectProperty>(NameToWeakScriptActorMapProperty->ValueProp);
		const FWeakObjectProperty* NameToWeakScriptObjectMapValueProperty = CastField<FWeakObjectProperty>(NameToWeakScriptObjectMapProperty->ValueProp);
		const FSoftObjectProperty* NameToSoftScriptActorMapValueProperty = CastField<FSoftObjectProperty>(NameToSoftScriptActorMapProperty->ValueProp);
		const FSoftObjectProperty* NameToSoftScriptObjectMapValueProperty = CastField<FSoftObjectProperty>(NameToSoftScriptObjectMapProperty->ValueProp);
		const FSoftClassProperty* NameToSoftScriptClassMapValueProperty = CastField<FSoftClassProperty>(NameToSoftScriptClassMapProperty->ValueProp);
		ASSERT_THAT(IsNotNull(ActorArrayInnerProperty, TEXT("TArray<AActor> inner should be object-backed")));
		ASSERT_THAT(IsNotNull(ObjectArrayInnerProperty, TEXT("TArray<script UObject> inner should be object-backed")));
		ASSERT_THAT(IsNotNull(InstancedObjectArrayInnerProperty, TEXT("Instanced TArray<script UObject> inner should be object-backed")));
		ASSERT_THAT(IsNotNull(ActorClassArrayInnerProperty, TEXT("TArray<TSubclassOf<AActor>> inner should be class-backed")));
		ASSERT_THAT(IsNotNull(CastField<FWeakObjectProperty>(WeakActorArrayProperty->Inner), TEXT("TArray<TWeakObjectPtr<AActor>> inner should be FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(WeakScriptActorArrayInnerProperty, TEXT("TArray<TWeakObjectPtr<script actor>> inner should be FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(WeakScriptObjectArrayInnerProperty, TEXT("TArray<TWeakObjectPtr<script UObject>> inner should be FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(CastField<FSoftObjectProperty>(SoftActorArrayProperty->Inner), TEXT("TArray<TSoftObjectPtr<AActor>> inner should be FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(SoftScriptActorArrayInnerProperty, TEXT("TArray<TSoftObjectPtr<script actor>> inner should be FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(SoftScriptObjectArrayInnerProperty, TEXT("TArray<TSoftObjectPtr<script UObject>> inner should be FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(CastField<FSoftClassProperty>(SoftActorClassArrayProperty->Inner), TEXT("TArray<TSoftClassPtr<AActor>> inner should be FSoftClassProperty")));
		ASSERT_THAT(IsNotNull(SoftScriptActorClassArrayInnerProperty, TEXT("TArray<TSoftClassPtr<script actor>> inner should be FSoftClassProperty")));
		ASSERT_THAT(IsNotNull(CastField<FObjectPropertyBase>(ActorSetProperty->ElementProp), TEXT("TSet<AActor> element should be object-backed")));
		ASSERT_THAT(IsNotNull(CastField<FClassProperty>(ActorClassSetProperty->ElementProp), TEXT("TSet<TSubclassOf<AActor>> element should be FClassProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToActorMapProperty->KeyProp), TEXT("TMap<FName, AActor> key should be FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FObjectPropertyBase>(NameToActorMapProperty->ValueProp), TEXT("TMap<FName, AActor> value should be object-backed")));
		ASSERT_THAT(IsNotNull(CastField<FObjectPropertyBase>(NameToObjectMapProperty->ValueProp), TEXT("TMap<FName, script UObject> value should be object-backed")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToInstancedObjectMapProperty->KeyProp), TEXT("Instanced TMap<FName, script UObject> key should be FNameProperty")));
		ASSERT_THAT(IsNotNull(NameToInstancedObjectMapValueProperty, TEXT("Instanced TMap<FName, script UObject> value should be object-backed")));
		ASSERT_THAT(IsNotNull(CastField<FClassProperty>(NameToClassMapProperty->ValueProp), TEXT("TMap<FName, TSubclassOf<AActor>> value should be FClassProperty")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(IntToWeakActorMapProperty->KeyProp), TEXT("TMap<int, TWeakObjectPtr<AActor>> key should be FIntProperty")));
		ASSERT_THAT(IsNotNull(CastField<FWeakObjectProperty>(IntToWeakActorMapProperty->ValueProp), TEXT("TMap<int, TWeakObjectPtr<AActor>> value should be FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToWeakScriptActorMapProperty->KeyProp), TEXT("TMap<FName, TWeakObjectPtr<script actor>> key should be FNameProperty")));
		ASSERT_THAT(IsNotNull(NameToWeakScriptActorMapValueProperty, TEXT("TMap<FName, TWeakObjectPtr<script actor>> value should be FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToWeakScriptObjectMapProperty->KeyProp), TEXT("TMap<FName, TWeakObjectPtr<script UObject>> key should be FNameProperty")));
		ASSERT_THAT(IsNotNull(NameToWeakScriptObjectMapValueProperty, TEXT("TMap<FName, TWeakObjectPtr<script UObject>> value should be FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(IntToSoftActorMapProperty->KeyProp), TEXT("TMap<int, TSoftObjectPtr<AActor>> key should be FIntProperty")));
		ASSERT_THAT(IsNotNull(CastField<FSoftObjectProperty>(IntToSoftActorMapProperty->ValueProp), TEXT("TMap<int, TSoftObjectPtr<AActor>> value should be FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToSoftScriptActorMapProperty->KeyProp), TEXT("TMap<FName, TSoftObjectPtr<script actor>> key should be FNameProperty")));
		ASSERT_THAT(IsNotNull(NameToSoftScriptActorMapValueProperty, TEXT("TMap<FName, TSoftObjectPtr<script actor>> value should be FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToSoftScriptObjectMapProperty->KeyProp), TEXT("TMap<FName, TSoftObjectPtr<script UObject>> key should be FNameProperty")));
		ASSERT_THAT(IsNotNull(NameToSoftScriptObjectMapValueProperty, TEXT("TMap<FName, TSoftObjectPtr<script UObject>> value should be FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToSoftScriptClassMapProperty->KeyProp), TEXT("TMap<FName, TSoftClassPtr<script actor>> key should be FNameProperty")));
		ASSERT_THAT(IsNotNull(NameToSoftScriptClassMapValueProperty, TEXT("TMap<FName, TSoftClassPtr<script actor>> value should be FSoftClassProperty")));
		if (ActorArrayInnerProperty == nullptr || ObjectArrayInnerProperty == nullptr || InstancedObjectArrayInnerProperty == nullptr
			|| ActorClassArrayInnerProperty == nullptr || NameToInstancedObjectMapValueProperty == nullptr || WeakScriptActorArrayInnerProperty == nullptr
			|| WeakScriptObjectArrayInnerProperty == nullptr || SoftScriptActorArrayInnerProperty == nullptr || SoftScriptObjectArrayInnerProperty == nullptr
			|| SoftScriptActorClassArrayInnerProperty == nullptr || NameToWeakScriptActorMapValueProperty == nullptr || NameToWeakScriptObjectMapValueProperty == nullptr
			|| NameToSoftScriptActorMapValueProperty == nullptr || NameToSoftScriptObjectMapValueProperty == nullptr || NameToSoftScriptClassMapValueProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(AActor::StaticClass(), ActorArrayInnerProperty->PropertyClass, TEXT("TArray<AActor> should preserve AActor element class")));
		ASSERT_THAT(AreEqual(ObjectClass, ObjectArrayInnerProperty->PropertyClass, TEXT("TArray<script UObject> should preserve script object element class")));
		ASSERT_THAT(AreEqual(ObjectClass, InstancedObjectArrayInnerProperty->PropertyClass, TEXT("Instanced TArray<script UObject> should preserve script object element class")));
		ASSERT_THAT(AreEqual(ObjectClass, NameToInstancedObjectMapValueProperty->PropertyClass, TEXT("Instanced TMap<FName, script UObject> should preserve script object value class")));
		ASSERT_THAT(IsTrue(ActorClassArrayInnerProperty->MetaClass != nullptr && ActorClassArrayInnerProperty->MetaClass->IsChildOf(AActor::StaticClass()), TEXT("TArray<TSubclassOf<AActor>> should constrain class elements to actors")));
		ASSERT_THAT(AreEqual(ActorClass, WeakScriptActorArrayInnerProperty->PropertyClass, TEXT("TArray<TWeakObjectPtr<script actor>> should preserve generated actor class")));
		ASSERT_THAT(AreEqual(ObjectClass, WeakScriptObjectArrayInnerProperty->PropertyClass, TEXT("TArray<TWeakObjectPtr<script UObject>> should preserve generated object class")));
		ASSERT_THAT(AreEqual(ActorClass, SoftScriptActorArrayInnerProperty->PropertyClass, TEXT("TArray<TSoftObjectPtr<script actor>> should preserve generated actor class")));
		ASSERT_THAT(AreEqual(ObjectClass, SoftScriptObjectArrayInnerProperty->PropertyClass, TEXT("TArray<TSoftObjectPtr<script UObject>> should preserve generated object class")));
		ASSERT_THAT(AreEqual(ActorClass, SoftScriptActorClassArrayInnerProperty->MetaClass, TEXT("TArray<TSoftClassPtr<script actor>> should constrain to the generated actor class")));
		ASSERT_THAT(AreEqual(ActorClass, NameToWeakScriptActorMapValueProperty->PropertyClass, TEXT("TMap<FName, TWeakObjectPtr<script actor>> should preserve generated actor class")));
		ASSERT_THAT(AreEqual(ObjectClass, NameToWeakScriptObjectMapValueProperty->PropertyClass, TEXT("TMap<FName, TWeakObjectPtr<script UObject>> should preserve generated object class")));
		ASSERT_THAT(AreEqual(ActorClass, NameToSoftScriptActorMapValueProperty->PropertyClass, TEXT("TMap<FName, TSoftObjectPtr<script actor>> should preserve generated actor class")));
		ASSERT_THAT(AreEqual(ObjectClass, NameToSoftScriptObjectMapValueProperty->PropertyClass, TEXT("TMap<FName, TSoftObjectPtr<script UObject>> should preserve generated object class")));
		ASSERT_THAT(AreEqual(ActorClass, NameToSoftScriptClassMapValueProperty->MetaClass, TEXT("TMap<FName, TSoftClassPtr<script actor>> should constrain to the generated actor class")));
		ASSERT_THAT(IsTrue(ActorClass->HasAnyClassFlags(CLASS_HasInstancedReference), TEXT("Instanced containers should mark the generated class as containing instanced references")));
		ASSERT_THAT(IsTrue(InstancedObjectArrayProperty->HasAnyPropertyFlags(CPF_ContainsInstancedReference), TEXT("Instanced object array should mark the container as containing instanced references")));
		ASSERT_THAT(IsTrue(InstancedObjectArrayInnerProperty->HasAllPropertyFlags(CPF_InstancedReference | CPF_ExportObject | CPF_PersistentInstance), TEXT("Instanced object array inner should be an exported persistent instance")));
		ASSERT_THAT(IsTrue(NameToInstancedObjectMapProperty->HasAnyPropertyFlags(CPF_ContainsInstancedReference), TEXT("Instanced object map should mark the container as containing instanced references")));
		ASSERT_THAT(IsTrue(NameToInstancedObjectMapValueProperty->HasAllPropertyFlags(CPF_InstancedReference | CPF_ExportObject | CPF_PersistentInstance), TEXT("Instanced object map value should be an exported persistent instance")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ActorClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("reference container actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ActorArray"), Count), TEXT("TArray<AActor> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<AActor> should hold two actors")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ObjectArray"), Count), TEXT("TArray<script UObject> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<script UObject> should hold two objects")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("InstancedObjectArray"), Count), TEXT("Instanced TArray<script UObject> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("Instanced TArray<script UObject> should hold two objects")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ActorClassArray"), Count), TEXT("TArray<TSubclassOf<AActor>> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<TSubclassOf<AActor>> should hold two classes")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("WeakActorArray"), Count), TEXT("TArray<TWeakObjectPtr<AActor>> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<TWeakObjectPtr<AActor>> should hold two weak refs")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("WeakScriptActorArray"), Count), TEXT("TArray<TWeakObjectPtr<script actor>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TArray<TWeakObjectPtr<script actor>> should hold one weak ref")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("WeakScriptObjectArray"), Count), TEXT("TArray<TWeakObjectPtr<script UObject>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TArray<TWeakObjectPtr<script UObject>> should hold one weak ref")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("SoftActorArray"), Count), TEXT("TArray<TSoftObjectPtr<AActor>> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<TSoftObjectPtr<AActor>> should hold two soft refs")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("SoftScriptActorArray"), Count), TEXT("TArray<TSoftObjectPtr<script actor>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TArray<TSoftObjectPtr<script actor>> should hold one soft ref")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("SoftScriptObjectArray"), Count), TEXT("TArray<TSoftObjectPtr<script UObject>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TArray<TSoftObjectPtr<script UObject>> should hold one soft ref")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("SoftActorClassArray"), Count), TEXT("TArray<TSoftClassPtr<AActor>> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<TSoftClassPtr<AActor>> should hold two soft class refs")));
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("SoftScriptActorClassArray"), Count), TEXT("TArray<TSoftClassPtr<script actor>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TArray<TSoftClassPtr<script actor>> should hold one soft class ref")));

		UObject* ActorArraySelf = nullptr;
		UObject* ActorArrayOther = nullptr;
		UObject* ObjectArrayFirst = nullptr;
		UObject* ObjectArraySecond = nullptr;
		UObject* InstancedObjectArrayFirst = nullptr;
		UObject* InstancedObjectArraySecond = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ActorArray[0]"), ActorArraySelf), TEXT("TArray<AActor>[0] should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ActorArray[1]"), ActorArrayOther), TEXT("TArray<AActor>[1] should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ObjectArray[0]"), ObjectArrayFirst), TEXT("TArray<script UObject>[0] should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ObjectArray[1]"), ObjectArraySecond), TEXT("TArray<script UObject>[1] should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("InstancedObjectArray[0]"), InstancedObjectArrayFirst), TEXT("Instanced TArray<script UObject>[0] should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("InstancedObjectArray[1]"), InstancedObjectArraySecond), TEXT("Instanced TArray<script UObject>[1] should be readable")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), ActorArraySelf, TEXT("TArray<AActor>[0] should store this actor")));
		ASSERT_THAT(IsTrue(ActorArrayOther != nullptr && ActorArrayOther->IsA(AActor::StaticClass()), TEXT("TArray<AActor>[1] should store a spawned actor")));
		ASSERT_THAT(IsTrue(ObjectArrayFirst != nullptr && ObjectArrayFirst->IsA(ObjectClass), TEXT("TArray<script UObject>[0] should store a script object")));
		ASSERT_THAT(IsTrue(ObjectArraySecond != nullptr && ObjectArraySecond->IsA(ObjectClass), TEXT("TArray<script UObject>[1] should store a script object")));
		ASSERT_THAT(IsTrue(InstancedObjectArrayFirst != nullptr && InstancedObjectArrayFirst->IsA(ObjectClass), TEXT("Instanced TArray<script UObject>[0] should store a script object")));
		ASSERT_THAT(IsTrue(InstancedObjectArraySecond != nullptr && InstancedObjectArraySecond->IsA(ObjectClass), TEXT("Instanced TArray<script UObject>[1] should store a script object")));
		FIntProperty* ObjectValueProperty = FindFProperty<FIntProperty>(ObjectClass, TEXT("ObjectValue"));
		ASSERT_THAT(IsNotNull(ObjectValueProperty, TEXT("script object array element class should expose ObjectValue")));
		if (ObjectValueProperty == nullptr || ObjectArraySecond == nullptr || InstancedObjectArraySecond == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(23, ObjectValueProperty->GetPropertyValue_InContainer(ObjectArraySecond), TEXT("TArray<script UObject>[1] field should round-trip")));
		ASSERT_THAT(AreEqual(43, ObjectValueProperty->GetPropertyValue_InContainer(InstancedObjectArraySecond), TEXT("Instanced TArray<script UObject>[1] field should round-trip")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ObjectArrayValueSum"), 42, TEXT("script object array runtime access should sum values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("InstancedObjectArrayValueSum"), 84, TEXT("instanced script object array runtime access should sum values"))));

		UClass* NativeClassValue = nullptr;
		UClass* ScriptClassValue = nullptr;
		ASSERT_THAT(IsTrue(GetClassByPath(*TestRunner, Actor, TEXT("ActorClassArray[0]"), NativeClassValue), TEXT("TArray<TSubclassOf<AActor>>[0] should be readable")));
		ASSERT_THAT(IsTrue(GetClassByPath(*TestRunner, Actor, TEXT("ActorClassArray[1]"), ScriptClassValue), TEXT("TArray<TSubclassOf<AActor>>[1] should be readable")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), NativeClassValue, TEXT("TArray<TSubclassOf<AActor>>[0] should store native AActor")));
		ASSERT_THAT(AreEqual(ActorClass, ScriptClassValue, TEXT("TArray<TSubclassOf<AActor>>[1] should store generated actor class")));

		UObject* WeakActorSelf = nullptr;
		ASSERT_THAT(IsTrue(GetWeakObjectByPath(*TestRunner, Actor, TEXT("WeakActorArray[0]"), WeakActorSelf), TEXT("TArray<TWeakObjectPtr<AActor>>[0] should be readable")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), WeakActorSelf, TEXT("TArray<TWeakObjectPtr<AActor>>[0] should resolve to this actor")));
		UObject* WeakScriptActorSelf = nullptr;
		UObject* WeakScriptObject = nullptr;
		ASSERT_THAT(IsTrue(GetWeakObjectByPath(*TestRunner, Actor, TEXT("WeakScriptActorArray[0]"), WeakScriptActorSelf), TEXT("TArray<TWeakObjectPtr<script actor>>[0] should be readable")));
		ASSERT_THAT(IsTrue(GetWeakObjectByPath(*TestRunner, Actor, TEXT("WeakScriptObjectArray[0]"), WeakScriptObject), TEXT("TArray<TWeakObjectPtr<script UObject>>[0] should be readable")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), WeakScriptActorSelf, TEXT("TArray<TWeakObjectPtr<script actor>>[0] should resolve to this actor")));
		ASSERT_THAT(IsTrue(WeakScriptObject != nullptr && WeakScriptObject->IsA(ObjectClass), TEXT("TArray<TWeakObjectPtr<script UObject>>[0] should resolve to a script object")));

		FSoftObjectPath SoftActorPath;
		ASSERT_THAT(IsTrue(GetSoftObjectPathByPath(*TestRunner, Actor, TEXT("SoftActorArray[0]"), SoftActorPath), TEXT("TArray<TSoftObjectPtr<AActor>>[0] should expose a path")));
		ASSERT_THAT(IsFalse(SoftActorPath.IsNull(), TEXT("TArray<TSoftObjectPtr<AActor>>[0] should not be null")));
		FSoftObjectPath SoftScriptActorPath;
		FSoftObjectPath SoftScriptObjectPath;
		ASSERT_THAT(IsTrue(GetSoftObjectPathByPath(*TestRunner, Actor, TEXT("SoftScriptActorArray[0]"), SoftScriptActorPath), TEXT("TArray<TSoftObjectPtr<script actor>>[0] should expose a path")));
		ASSERT_THAT(IsTrue(GetSoftObjectPathByPath(*TestRunner, Actor, TEXT("SoftScriptObjectArray[0]"), SoftScriptObjectPath), TEXT("TArray<TSoftObjectPtr<script UObject>>[0] should expose a path")));
		ASSERT_THAT(IsFalse(SoftScriptActorPath.IsNull(), TEXT("TArray<TSoftObjectPtr<script actor>>[0] should not be null")));
		ASSERT_THAT(IsFalse(SoftScriptObjectPath.IsNull(), TEXT("TArray<TSoftObjectPtr<script UObject>>[0] should not be null")));

		FSoftObjectPath SoftActorClassPath;
		ASSERT_THAT(IsTrue(GetSoftClassPathByPath(*TestRunner, Actor, TEXT("SoftActorClassArray[1]"), SoftActorClassPath), TEXT("TArray<TSoftClassPtr<AActor>>[1] should expose a path")));
		ASSERT_THAT(IsFalse(SoftActorClassPath.IsNull(), TEXT("TArray<TSoftClassPtr<AActor>>[1] should not be null")));
		FSoftObjectPath SoftScriptActorClassPath;
		ASSERT_THAT(IsTrue(GetSoftClassPathByPath(*TestRunner, Actor, TEXT("SoftScriptActorClassArray[0]"), SoftScriptActorClassPath), TEXT("TArray<TSoftClassPtr<script actor>>[0] should expose a path")));
		ASSERT_THAT(IsFalse(SoftScriptActorClassPath.IsNull(), TEXT("TArray<TSoftClassPtr<script actor>>[0] should not be null")));

		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("ActorSet"), Count), TEXT("TSet<AActor> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<AActor> should deduplicate repeated actor refs")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bActorSetDeduplicated"), true, TEXT("TSet<AActor> should deduplicate object refs at runtime"))));
		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("ActorClassSet"), Count), TEXT("TSet<TSubclassOf<AActor>> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<TSubclassOf<AActor>> should hold two class refs")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bActorClassSetContainsScriptClass"), true, TEXT("TSet<TSubclassOf<AActor>> should support script class lookup at runtime"))));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToActorMap"), Count), TEXT("TMap<FName, AActor> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FName, AActor> should hold two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToObjectMap"), Count), TEXT("TMap<FName, script UObject> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FName, script UObject> should hold two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToInstancedObjectMap"), Count), TEXT("Instanced TMap<FName, script UObject> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("Instanced TMap<FName, script UObject> should hold two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToClassMap"), Count), TEXT("TMap<FName, TSubclassOf<AActor>> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FName, TSubclassOf<AActor>> should hold two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToWeakActorMap"), Count), TEXT("TMap<int, TWeakObjectPtr<AActor>> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int, TWeakObjectPtr<AActor>> should hold two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToWeakScriptActorMap"), Count), TEXT("TMap<FName, TWeakObjectPtr<script actor>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName, TWeakObjectPtr<script actor>> should hold one entry")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToWeakScriptObjectMap"), Count), TEXT("TMap<FName, TWeakObjectPtr<script UObject>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName, TWeakObjectPtr<script UObject>> should hold one entry")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToSoftActorMap"), Count), TEXT("TMap<int, TSoftObjectPtr<AActor>> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int, TSoftObjectPtr<AActor>> should hold two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToSoftScriptActorMap"), Count), TEXT("TMap<FName, TSoftObjectPtr<script actor>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName, TSoftObjectPtr<script actor>> should hold one entry")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToSoftScriptObjectMap"), Count), TEXT("TMap<FName, TSoftObjectPtr<script UObject>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName, TSoftObjectPtr<script UObject>> should hold one entry")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToSoftScriptClassMap"), Count), TEXT("TMap<FName, TSoftClassPtr<script actor>> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName, TSoftClassPtr<script actor>> should hold one entry")));

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToActorFoundSelf"), true, TEXT("TMap<FName, AActor>.Find should return this actor"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToObjectFound"), true, TEXT("TMap<FName, script UObject>.Find should return script object value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToInstancedObjectFound"), true, TEXT("Instanced TMap<FName, script UObject>.Find should return script object value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToClassFound"), true, TEXT("TMap<FName, TSubclassOf<AActor>>.Find should return script class value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToWeakFound"), true, TEXT("TMap<int, TWeakObjectPtr<AActor>>.Find should return a valid weak ref"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToWeakScriptFound"), true, TEXT("script weak object maps should return valid refs"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToSoftFound"), true, TEXT("TMap<int, TSoftObjectPtr<AActor>>.Find should return a valid soft ref"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToSoftScriptFound"), true, TEXT("script soft object maps should return valid refs"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNameToSoftScriptClassFound"), true, TEXT("script soft class map should return a valid class ref"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UClassReferenceContainersCoverage.UClassReferenceContainerMemberMatrix", "[Game][UClassReferenceContainersCoverage]")
{
	FBindFixture_RuntimeUClassReferenceContainersCoverageTests_UClassReferenceContainersCoverage_0 FixtureInstance;
	FixtureInstance.UClassReferenceContainerMemberMatrix();
}


#endif
