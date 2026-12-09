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

struct FBindFixture_RuntimeUClassPropertyMembersCoverageTests_UClassPropertyMembersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UClassPropertyMembersCoverage = FBindFixture_RuntimeUClassPropertyMembersCoverageTests_UClassPropertyMembersCoverage_0;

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

	void UClassScalarTextStructMemberMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_ScalarTextStructMemberMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UENUM()
			enum EUClassPropertyScalarState
			{
				Idle,
				Armed,
				Fired
			}

			UCLASS()
			class ACoverageUClassScalarTextStructActor : AActor
			{
				UPROPERTY()
				bool bBoolValue = true;

				UPROPERTY()
				int8 Int8Value = -8;

				UPROPERTY()
				int16 Int16Value = -1600;

				UPROPERTY()
				int IntValue = 3200;

				UPROPERTY()
				int64 Int64Value = -6400000000;

				UPROPERTY()
				uint8 UInt8Value = 8;

				UPROPERTY()
				uint16 UInt16Value = 1600;

				UPROPERTY()
				uint UIntValue = 3200;

				UPROPERTY()
				uint64 UInt64Value = 6400000000;

				UPROPERTY()
				float FloatValue = 1.25f;

				UPROPERTY()
				double DoubleValue = 2.5;

				UPROPERTY()
				FString StringValue = "MemberString";

				UPROPERTY()
				FName NameValue = FName("MemberName");

				UPROPERTY()
				FText TextValue;

				UPROPERTY()
				FVector VectorValue = FVector(1, 2, 3);

				UPROPERTY()
				FVector2D Vector2DValue = FVector2D(4, 5);

				UPROPERTY()
				FIntPoint IntPointValue = FIntPoint(6, 7);

				UPROPERTY()
				FRotator RotatorValue = FRotator(10, 20, 30);

				UPROPERTY()
				FQuat QuatValue;

				UPROPERTY()
				FTransform TransformValue;

				UPROPERTY()
				FLinearColor LinearColorValue = FLinearColor(0.1, 0.2, 0.3, 0.4);

				UPROPERTY()
				FColor ColorValue = FColor(10, 20, 30, 40);

				UPROPERTY()
				EUClassPropertyScalarState EnumValue = EUClassPropertyScalarState::Armed;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TextValue = FText::FromString("Member Text");
					QuatValue = FQuat(FRotator(0, 90, 0));
					TransformValue = FTransform(FRotator(0, 45, 0), FVector(3, 4, 5), FVector(2, 2, 2));
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyScalarTextStructMemberMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ScriptClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassScalarTextStructActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scalar/text/struct member actor should be generated")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(FindFProperty<FBoolProperty>(ScriptClass, TEXT("bBoolValue")), TEXT("bool member should reflect as FBoolProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FInt8Property>(ScriptClass, TEXT("Int8Value")), TEXT("int8 member should reflect as FInt8Property")));
		ASSERT_THAT(IsNotNull(FindFProperty<FInt16Property>(ScriptClass, TEXT("Int16Value")), TEXT("int16 member should reflect as FInt16Property")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(ScriptClass, TEXT("IntValue")), TEXT("int member should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FInt64Property>(ScriptClass, TEXT("Int64Value")), TEXT("int64 member should reflect as FInt64Property")));
		ASSERT_THAT(IsNotNull(FindFProperty<FByteProperty>(ScriptClass, TEXT("UInt8Value")), TEXT("uint8 member should reflect as FByteProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FUInt16Property>(ScriptClass, TEXT("UInt16Value")), TEXT("uint16 member should reflect as FUInt16Property")));
		ASSERT_THAT(IsNotNull(FindFProperty<FUInt32Property>(ScriptClass, TEXT("UIntValue")), TEXT("uint member should reflect as FUInt32Property")));
		ASSERT_THAT(IsNotNull(FindFProperty<FUInt64Property>(ScriptClass, TEXT("UInt64Value")), TEXT("uint64 member should reflect as FUInt64Property")));
		ASSERT_THAT(IsNotNull(FindFProperty<FDoubleProperty>(ScriptClass, TEXT("FloatValue")), TEXT("float member should reflect as FDoubleProperty in this AS configuration")));
		ASSERT_THAT(IsNotNull(FindFProperty<FDoubleProperty>(ScriptClass, TEXT("DoubleValue")), TEXT("double member should reflect as FDoubleProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStrProperty>(ScriptClass, TEXT("StringValue")), TEXT("FString member should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FNameProperty>(ScriptClass, TEXT("NameValue")), TEXT("FName member should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FTextProperty>(ScriptClass, TEXT("TextValue")), TEXT("FText member should reflect as FTextProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(ScriptClass, TEXT("VectorValue")), TEXT("FVector member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(ScriptClass, TEXT("Vector2DValue")), TEXT("FVector2D member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(ScriptClass, TEXT("IntPointValue")), TEXT("FIntPoint member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(ScriptClass, TEXT("RotatorValue")), TEXT("FRotator member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(ScriptClass, TEXT("QuatValue")), TEXT("FQuat member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(ScriptClass, TEXT("TransformValue")), TEXT("FTransform member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(ScriptClass, TEXT("LinearColorValue")), TEXT("FLinearColor member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(ScriptClass, TEXT("ColorValue")), TEXT("FColor member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FEnumProperty>(ScriptClass, TEXT("EnumValue")), TEXT("UENUM member should reflect as FEnumProperty")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scalar/text/struct member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bBoolValue"), true, TEXT("bool member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FInt8Property, int8>(*TestRunner, Actor, TEXT("Int8Value"), static_cast<int8>(-8), TEXT("int8 member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FInt16Property, int16>(*TestRunner, Actor, TEXT("Int16Value"), static_cast<int16>(-1600), TEXT("int16 member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntValue"), 3200, TEXT("int member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FInt64Property, int64>(*TestRunner, Actor, TEXT("Int64Value"), static_cast<int64>(-6400000000LL), TEXT("int64 member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FByteProperty, uint8>(*TestRunner, Actor, TEXT("UInt8Value"), static_cast<uint8>(8), TEXT("uint8 member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FUInt16Property, uint16>(*TestRunner, Actor, TEXT("UInt16Value"), static_cast<uint16>(1600), TEXT("uint16 member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FUInt32Property, uint32>(*TestRunner, Actor, TEXT("UIntValue"), static_cast<uint32>(3200), TEXT("uint member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FUInt64Property, uint64>(*TestRunner, Actor, TEXT("UInt64Value"), static_cast<uint64>(6400000000ull), TEXT("uint64 member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("FloatValue"), 1.25, TEXT("float member should round-trip through FDoubleProperty"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), 2.5, TEXT("double member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("StringValue"), FString(TEXT("MemberString")), TEXT("FString member should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("NameValue"), FName(TEXT("MemberName")), TEXT("FName member should round-trip"))));

		FText TextValue;
		ASSERT_THAT(IsTrue(GetTextByPath(*TestRunner, Actor, TEXT("TextValue"), TextValue), TEXT("FText member should be readable")));
		ASSERT_THAT(AreEqual(FString(TEXT("Member Text")), TextValue.ToString(), TEXT("FText member should round-trip")));

		FVector VectorValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("VectorValue"), VectorValue), TEXT("FVector member should be readable")));
		ASSERT_THAT(IsTrue(VectorValue.Equals(FVector(1, 2, 3), 0.001), TEXT("FVector member should round-trip")));

		FVector2D Vector2DValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector2D>(*TestRunner, Actor, TEXT("Vector2DValue"), Vector2DValue), TEXT("FVector2D member should be readable")));
		ASSERT_THAT(IsTrue(Vector2DValue.Equals(FVector2D(4, 5), 0.001), TEXT("FVector2D member should round-trip")));

		FIntPoint IntPointValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FIntPoint>(*TestRunner, Actor, TEXT("IntPointValue"), IntPointValue), TEXT("FIntPoint member should be readable")));
		ASSERT_THAT(AreEqual(FIntPoint(6, 7), IntPointValue, TEXT("FIntPoint member should round-trip")));

		FRotator RotatorValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FRotator>(*TestRunner, Actor, TEXT("RotatorValue"), RotatorValue), TEXT("FRotator member should be readable")));
		ASSERT_THAT(IsTrue(RotatorValue.Equals(FRotator(10, 20, 30), 0.001), TEXT("FRotator member should round-trip")));

		FQuat QuatValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FQuat>(*TestRunner, Actor, TEXT("QuatValue"), QuatValue), TEXT("FQuat member should be readable")));
		ASSERT_THAT(IsTrue(QuatValue.Equals(FQuat(FRotator(0, 90, 0)), 0.001), TEXT("FQuat member should round-trip")));

		FTransform TransformValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FTransform>(*TestRunner, Actor, TEXT("TransformValue"), TransformValue), TEXT("FTransform member should be readable")));
		ASSERT_THAT(IsTrue(TransformValue.Equals(FTransform(FRotator(0, 45, 0), FVector(3, 4, 5), FVector(2, 2, 2)), 0.001), TEXT("FTransform member should round-trip")));

		FLinearColor LinearColorValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FLinearColor>(*TestRunner, Actor, TEXT("LinearColorValue"), LinearColorValue), TEXT("FLinearColor member should be readable")));
		ASSERT_THAT(IsTrue(LinearColorValue.Equals(FLinearColor(0.1f, 0.2f, 0.3f, 0.4f), 0.001f), TEXT("FLinearColor member should round-trip")));

		FColor ColorValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FColor>(*TestRunner, Actor, TEXT("ColorValue"), ColorValue), TEXT("FColor member should be readable")));
		ASSERT_THAT(AreEqual(FColor(10, 20, 30, 40), ColorValue, TEXT("FColor member should round-trip")));

		int64 EnumValue = INDEX_NONE;
		ASSERT_THAT(IsTrue(GetEnumByPath(*TestRunner, Actor, TEXT("EnumValue"), EnumValue), TEXT("UENUM member should be readable")));
		ASSERT_THAT(AreEqual(1LL, EnumValue, TEXT("UENUM member should round-trip the Armed value")));
	}

	void UClassReferenceMemberMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_ReferenceMemberMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPropertyReferenceObject : UObject
			{
				UPROPERTY()
				int ObjectValue = 17;
			}

			UCLASS()
			class UCoverageUClassPropertyReferenceComponent : UActorComponent
			{
				UPROPERTY()
				int ComponentValue = 23;
			}

			UCLASS()
			class ACoverageUClassPropertyReferenceActor : AActor
			{
				UPROPERTY()
				UObject ObjectRef;

				UPROPERTY()
				TObjectPtr<UObject> SmartObjectRef;

				UPROPERTY()
				TObjectPtr<UCoverageUClassPropertyReferenceObject> SmartScriptObjectRef;

				UPROPERTY(Instanced)
				UCoverageUClassPropertyReferenceObject InstancedObjectRef;

				UPROPERTY()
				UCoverageUClassPropertyReferenceObject ScriptObjectRef;

				UPROPERTY()
				AActor ActorRef;

				UPROPERTY()
				TObjectPtr<AActor> SmartActorRef;

				UPROPERTY()
				ACoverageUClassPropertyReferenceActor ScriptActorRef;

				UPROPERTY()
				UActorComponent ComponentRef;

				UPROPERTY()
				TObjectPtr<UCoverageUClassPropertyReferenceComponent> SmartScriptComponentRef;

				UPROPERTY()
				UCoverageUClassPropertyReferenceComponent ScriptComponentRef;

				UPROPERTY()
				TSubclassOf<AActor> ActorClassRef;

				UPROPERTY()
				TSubclassOf<ACoverageUClassPropertyReferenceActor> ScriptActorClassRef;

				UPROPERTY()
				TWeakObjectPtr<AActor> WeakActorRef;

				UPROPERTY()
				TWeakObjectPtr<ACoverageUClassPropertyReferenceActor> WeakScriptActorRef;

				UPROPERTY()
				TWeakObjectPtr<UCoverageUClassPropertyReferenceObject> WeakScriptObjectRef;

				UPROPERTY()
				TSoftObjectPtr<AActor> SoftActorRef;

				UPROPERTY()
				TSoftObjectPtr<ACoverageUClassPropertyReferenceActor> SoftScriptActorRef;

				UPROPERTY()
				TSoftObjectPtr<UCoverageUClassPropertyReferenceObject> SoftScriptObjectRef;

				UPROPERTY()
				TSoftClassPtr<AActor> SoftActorClassRef;

				UPROPERTY()
				TSoftClassPtr<ACoverageUClassPropertyReferenceActor> SoftScriptActorClassRef;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ScriptObjectRef = Cast<UCoverageUClassPropertyReferenceObject>(
						NewObject(this, UCoverageUClassPropertyReferenceObject::StaticClass(), FName("CoverageUClassPropertyReferenceObject")));
					InstancedObjectRef = Cast<UCoverageUClassPropertyReferenceObject>(
						NewObject(this, UCoverageUClassPropertyReferenceObject::StaticClass(), FName("CoverageUClassPropertyInstancedObject")));
					ObjectRef = ScriptObjectRef;
					SmartObjectRef = ScriptObjectRef;
					SmartScriptObjectRef = ScriptObjectRef;
					ActorRef = this;
					SmartActorRef = this;
					ScriptActorRef = this;
					ScriptComponentRef = Cast<UCoverageUClassPropertyReferenceComponent>(
						NewObject(this, UCoverageUClassPropertyReferenceComponent::StaticClass(), FName("CoverageUClassPropertyReferenceComponent"), true));
					ComponentRef = ScriptComponentRef;
					SmartScriptComponentRef = ScriptComponentRef;
					ActorClassRef = ACoverageUClassPropertyReferenceActor::StaticClass();
					ScriptActorClassRef = ACoverageUClassPropertyReferenceActor::StaticClass();
					WeakActorRef = this;
					WeakScriptActorRef = this;
					WeakScriptObjectRef = ScriptObjectRef;
					SoftActorRef = this;
					SoftScriptActorRef = this;
					SoftScriptObjectRef = ScriptObjectRef;
					SoftActorClassRef = ACoverageUClassPropertyReferenceActor::StaticClass();
					SoftScriptActorClassRef = ACoverageUClassPropertyReferenceActor::StaticClass();
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyReferenceMemberMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ObjectClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPropertyReferenceObject"));
		UClass* ComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPropertyReferenceComponent"));
		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassPropertyReferenceActor"));
		ASSERT_THAT(IsNotNull(ObjectClass, TEXT("reference UObject class should be generated")));
		ASSERT_THAT(IsNotNull(ComponentClass, TEXT("reference component class should be generated")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("reference actor class should be generated")));
		if (ObjectClass == nullptr || ComponentClass == nullptr || ActorClass == nullptr)
		{
			return;
		}

		FObjectPropertyBase* ObjectRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("ObjectRef"));
		FObjectPropertyBase* SmartObjectRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("SmartObjectRef"));
		FObjectPropertyBase* SmartScriptObjectRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("SmartScriptObjectRef"));
		FObjectPropertyBase* InstancedObjectRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("InstancedObjectRef"));
		FObjectPropertyBase* ScriptObjectRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("ScriptObjectRef"));
		FObjectPropertyBase* ActorRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("ActorRef"));
		FObjectPropertyBase* SmartActorRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("SmartActorRef"));
		FObjectPropertyBase* ScriptActorRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("ScriptActorRef"));
		FObjectPropertyBase* ComponentRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("ComponentRef"));
		FObjectPropertyBase* SmartScriptComponentRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("SmartScriptComponentRef"));
		FObjectPropertyBase* ScriptComponentRefProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("ScriptComponentRef"));
		FClassProperty* ActorClassRefProperty = FindFProperty<FClassProperty>(ActorClass, TEXT("ActorClassRef"));
		FClassProperty* ScriptActorClassRefProperty = FindFProperty<FClassProperty>(ActorClass, TEXT("ScriptActorClassRef"));
		FWeakObjectProperty* WeakActorRefProperty = FindFProperty<FWeakObjectProperty>(ActorClass, TEXT("WeakActorRef"));
		FWeakObjectProperty* WeakScriptActorRefProperty = FindFProperty<FWeakObjectProperty>(ActorClass, TEXT("WeakScriptActorRef"));
		FWeakObjectProperty* WeakScriptObjectRefProperty = FindFProperty<FWeakObjectProperty>(ActorClass, TEXT("WeakScriptObjectRef"));
		FSoftObjectProperty* SoftActorRefProperty = FindFProperty<FSoftObjectProperty>(ActorClass, TEXT("SoftActorRef"));
		FSoftObjectProperty* SoftScriptActorRefProperty = FindFProperty<FSoftObjectProperty>(ActorClass, TEXT("SoftScriptActorRef"));
		FSoftObjectProperty* SoftScriptObjectRefProperty = FindFProperty<FSoftObjectProperty>(ActorClass, TEXT("SoftScriptObjectRef"));
		FSoftClassProperty* SoftActorClassRefProperty = FindFProperty<FSoftClassProperty>(ActorClass, TEXT("SoftActorClassRef"));
		FSoftClassProperty* SoftScriptActorClassRefProperty = FindFProperty<FSoftClassProperty>(ActorClass, TEXT("SoftScriptActorClassRef"));

		ASSERT_THAT(IsNotNull(ObjectRefProperty, TEXT("UObject reference member should reflect")));
		ASSERT_THAT(IsNotNull(SmartObjectRefProperty, TEXT("TObjectPtr<UObject> reference member should reflect")));
		ASSERT_THAT(IsNotNull(SmartScriptObjectRefProperty, TEXT("TObjectPtr<script UObject> reference member should reflect")));
		ASSERT_THAT(IsNotNull(InstancedObjectRefProperty, TEXT("Instanced UObject reference member should reflect")));
		ASSERT_THAT(IsNotNull(ScriptObjectRefProperty, TEXT("script UObject reference member should reflect")));
		ASSERT_THAT(IsNotNull(ActorRefProperty, TEXT("AActor reference member should reflect")));
		ASSERT_THAT(IsNotNull(SmartActorRefProperty, TEXT("TObjectPtr<AActor> reference member should reflect")));
		ASSERT_THAT(IsNotNull(ScriptActorRefProperty, TEXT("script actor reference member should reflect")));
		ASSERT_THAT(IsNotNull(ComponentRefProperty, TEXT("UActorComponent reference member should reflect")));
		ASSERT_THAT(IsNotNull(SmartScriptComponentRefProperty, TEXT("TObjectPtr<script component> reference member should reflect")));
		ASSERT_THAT(IsNotNull(ScriptComponentRefProperty, TEXT("script component reference member should reflect")));
		ASSERT_THAT(IsNotNull(ActorClassRefProperty, TEXT("TSubclassOf<AActor> member should reflect as FClassProperty")));
		ASSERT_THAT(IsNotNull(ScriptActorClassRefProperty, TEXT("TSubclassOf<script actor> member should reflect as FClassProperty")));
		ASSERT_THAT(IsNotNull(WeakActorRefProperty, TEXT("TWeakObjectPtr<AActor> member should reflect as FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(WeakScriptActorRefProperty, TEXT("TWeakObjectPtr<script actor> member should reflect as FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(WeakScriptObjectRefProperty, TEXT("TWeakObjectPtr<script UObject> member should reflect as FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(SoftActorRefProperty, TEXT("TSoftObjectPtr<AActor> member should reflect as FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(SoftScriptActorRefProperty, TEXT("TSoftObjectPtr<script actor> member should reflect as FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(SoftScriptObjectRefProperty, TEXT("TSoftObjectPtr<script UObject> member should reflect as FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(SoftActorClassRefProperty, TEXT("TSoftClassPtr<AActor> member should reflect as FSoftClassProperty")));
		ASSERT_THAT(IsNotNull(SoftScriptActorClassRefProperty, TEXT("TSoftClassPtr<script actor> member should reflect as FSoftClassProperty")));
		if (ObjectRefProperty == nullptr || SmartObjectRefProperty == nullptr || SmartScriptObjectRefProperty == nullptr || InstancedObjectRefProperty == nullptr
			|| ScriptObjectRefProperty == nullptr || ActorRefProperty == nullptr || SmartActorRefProperty == nullptr || ScriptActorRefProperty == nullptr
			|| ComponentRefProperty == nullptr || SmartScriptComponentRefProperty == nullptr || ScriptComponentRefProperty == nullptr || ActorClassRefProperty == nullptr
			|| ScriptActorClassRefProperty == nullptr || WeakActorRefProperty == nullptr || WeakScriptActorRefProperty == nullptr
			|| WeakScriptObjectRefProperty == nullptr || SoftActorRefProperty == nullptr || SoftScriptActorRefProperty == nullptr
			|| SoftScriptObjectRefProperty == nullptr || SoftActorClassRefProperty == nullptr || SoftScriptActorClassRefProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(UObject::StaticClass(), ObjectRefProperty->PropertyClass, TEXT("UObject member should preserve UObject as its property class")));
		ASSERT_THAT(AreEqual(UObject::StaticClass(), SmartObjectRefProperty->PropertyClass, TEXT("TObjectPtr<UObject> member should preserve UObject as its property class")));
		ASSERT_THAT(AreEqual(ObjectClass, SmartScriptObjectRefProperty->PropertyClass, TEXT("TObjectPtr<script UObject> member should preserve generated object class")));
		ASSERT_THAT(AreEqual(ObjectClass, InstancedObjectRefProperty->PropertyClass, TEXT("Instanced script UObject member should preserve generated object class")));
		ASSERT_THAT(AreEqual(ObjectClass, ScriptObjectRefProperty->PropertyClass, TEXT("script UObject member should preserve generated object class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), ActorRefProperty->PropertyClass, TEXT("AActor member should preserve AActor as its property class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), SmartActorRefProperty->PropertyClass, TEXT("TObjectPtr<AActor> member should preserve AActor as its property class")));
		ASSERT_THAT(AreEqual(ActorClass, ScriptActorRefProperty->PropertyClass, TEXT("script actor member should preserve generated actor class")));
		ASSERT_THAT(AreEqual(UActorComponent::StaticClass(), ComponentRefProperty->PropertyClass, TEXT("component member should preserve UActorComponent as its property class")));
		ASSERT_THAT(AreEqual(ComponentClass, SmartScriptComponentRefProperty->PropertyClass, TEXT("TObjectPtr<script component> member should preserve generated component class")));
		ASSERT_THAT(AreEqual(ComponentClass, ScriptComponentRefProperty->PropertyClass, TEXT("script component member should preserve generated component class")));
		ASSERT_THAT(IsTrue(SmartObjectRefProperty->HasAnyPropertyFlags(CPF_TObjectPtr), TEXT("TObjectPtr<UObject> should preserve CPF_TObjectPtr")));
		ASSERT_THAT(IsTrue(SmartScriptObjectRefProperty->HasAnyPropertyFlags(CPF_TObjectPtr), TEXT("TObjectPtr<script UObject> should preserve CPF_TObjectPtr")));
		ASSERT_THAT(IsTrue(SmartActorRefProperty->HasAnyPropertyFlags(CPF_TObjectPtr), TEXT("TObjectPtr<AActor> should preserve CPF_TObjectPtr")));
		ASSERT_THAT(IsTrue(SmartScriptComponentRefProperty->HasAnyPropertyFlags(CPF_TObjectPtr), TEXT("TObjectPtr<script component> should preserve CPF_TObjectPtr")));
		ASSERT_THAT(IsTrue(InstancedObjectRefProperty->HasAllPropertyFlags(CPF_InstancedReference | CPF_ExportObject | CPF_PersistentInstance), TEXT("Instanced UObject member should be an exported persistent instance")));
		ASSERT_THAT(IsTrue(ActorClassRefProperty->MetaClass != nullptr && ActorClassRefProperty->MetaClass->IsChildOf(AActor::StaticClass()), TEXT("TSubclassOf<AActor> should constrain to actors")));
		ASSERT_THAT(AreEqual(ActorClass, ScriptActorClassRefProperty->MetaClass, TEXT("TSubclassOf<script actor> should constrain to the generated actor class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), WeakActorRefProperty->PropertyClass, TEXT("TWeakObjectPtr<AActor> should preserve AActor as its property class")));
		ASSERT_THAT(AreEqual(ActorClass, WeakScriptActorRefProperty->PropertyClass, TEXT("TWeakObjectPtr<script actor> should preserve generated actor class")));
		ASSERT_THAT(AreEqual(ObjectClass, WeakScriptObjectRefProperty->PropertyClass, TEXT("TWeakObjectPtr<script UObject> should preserve generated object class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), SoftActorRefProperty->PropertyClass, TEXT("TSoftObjectPtr<AActor> should preserve AActor as its property class")));
		ASSERT_THAT(AreEqual(ActorClass, SoftScriptActorRefProperty->PropertyClass, TEXT("TSoftObjectPtr<script actor> should preserve generated actor class")));
		ASSERT_THAT(AreEqual(ObjectClass, SoftScriptObjectRefProperty->PropertyClass, TEXT("TSoftObjectPtr<script UObject> should preserve generated object class")));
		ASSERT_THAT(IsTrue(SoftActorClassRefProperty->MetaClass != nullptr && SoftActorClassRefProperty->MetaClass->IsChildOf(AActor::StaticClass()), TEXT("TSoftClassPtr<AActor> should constrain to actors")));
		ASSERT_THAT(AreEqual(ActorClass, SoftScriptActorClassRefProperty->MetaClass, TEXT("TSoftClassPtr<script actor> should constrain to the generated actor class")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ActorClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("reference member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		UObject* ObjectRef = nullptr;
		UObject* SmartObjectRef = nullptr;
		UObject* SmartScriptObjectRef = nullptr;
		UObject* InstancedObjectRef = nullptr;
		UObject* ScriptObjectRef = nullptr;
		UObject* ActorRef = nullptr;
		UObject* SmartActorRef = nullptr;
		UObject* ScriptActorRef = nullptr;
		UObject* ComponentRef = nullptr;
		UObject* SmartScriptComponentRef = nullptr;
		UObject* ScriptComponentRef = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ObjectRef"), ObjectRef), TEXT("UObject member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("SmartObjectRef"), SmartObjectRef), TEXT("TObjectPtr<UObject> member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("SmartScriptObjectRef"), SmartScriptObjectRef), TEXT("TObjectPtr<script UObject> member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("InstancedObjectRef"), InstancedObjectRef), TEXT("Instanced UObject member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ScriptObjectRef"), ScriptObjectRef), TEXT("script UObject member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ActorRef"), ActorRef), TEXT("AActor member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("SmartActorRef"), SmartActorRef), TEXT("TObjectPtr<AActor> member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ScriptActorRef"), ScriptActorRef), TEXT("script actor member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ComponentRef"), ComponentRef), TEXT("component member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("SmartScriptComponentRef"), SmartScriptComponentRef), TEXT("TObjectPtr<script component> member should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ScriptComponentRef"), ScriptComponentRef), TEXT("script component member should be readable")));
		ASSERT_THAT(IsNotNull(ObjectRef, TEXT("UObject member should store a script object")));
		ASSERT_THAT(AreEqual(ObjectRef, ScriptObjectRef, TEXT("base UObject and script UObject members should point at the same object")));
		ASSERT_THAT(AreEqual(ObjectRef, SmartObjectRef, TEXT("TObjectPtr<UObject> and UObject members should point at the same object")));
		ASSERT_THAT(AreEqual(ObjectRef, SmartScriptObjectRef, TEXT("TObjectPtr<script UObject> and UObject members should point at the same object")));
		ASSERT_THAT(IsNotNull(InstancedObjectRef, TEXT("Instanced UObject member should store a script object")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), ActorRef, TEXT("AActor member should store this actor")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), SmartActorRef, TEXT("TObjectPtr<AActor> member should store this actor")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), ScriptActorRef, TEXT("script actor member should store this actor")));
		ASSERT_THAT(IsNotNull(ComponentRef, TEXT("component member should store a script component")));
		ASSERT_THAT(AreEqual(ComponentRef, SmartScriptComponentRef, TEXT("TObjectPtr<script component> and component members should point at the same component")));
		ASSERT_THAT(AreEqual(ComponentRef, ScriptComponentRef, TEXT("base component and script component members should point at the same component")));

		UClass* ActorClassRef = nullptr;
		UClass* ScriptActorClassRef = nullptr;
		ASSERT_THAT(IsTrue(GetClassByPath(*TestRunner, Actor, TEXT("ActorClassRef"), ActorClassRef), TEXT("TSubclassOf<AActor> member should be readable")));
		ASSERT_THAT(IsTrue(GetClassByPath(*TestRunner, Actor, TEXT("ScriptActorClassRef"), ScriptActorClassRef), TEXT("TSubclassOf<script actor> member should be readable")));
		ASSERT_THAT(AreEqual(ActorClass, ActorClassRef, TEXT("TSubclassOf<AActor> member should store the generated actor class")));
		ASSERT_THAT(AreEqual(ActorClass, ScriptActorClassRef, TEXT("TSubclassOf<script actor> member should store the generated actor class")));

		UObject* WeakActorRef = nullptr;
		ASSERT_THAT(IsTrue(GetWeakObjectByPath(*TestRunner, Actor, TEXT("WeakActorRef"), WeakActorRef), TEXT("TWeakObjectPtr member should be readable")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), WeakActorRef, TEXT("TWeakObjectPtr member should resolve to this actor")));
		UObject* WeakScriptActorRef = nullptr;
		UObject* WeakScriptObjectRef = nullptr;
		ASSERT_THAT(IsTrue(GetWeakObjectByPath(*TestRunner, Actor, TEXT("WeakScriptActorRef"), WeakScriptActorRef), TEXT("TWeakObjectPtr<script actor> member should be readable")));
		ASSERT_THAT(IsTrue(GetWeakObjectByPath(*TestRunner, Actor, TEXT("WeakScriptObjectRef"), WeakScriptObjectRef), TEXT("TWeakObjectPtr<script UObject> member should be readable")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), WeakScriptActorRef, TEXT("TWeakObjectPtr<script actor> member should resolve to this actor")));
		ASSERT_THAT(AreEqual(ObjectRef, WeakScriptObjectRef, TEXT("TWeakObjectPtr<script UObject> member should resolve to the script object")));

		FSoftObjectPath SoftActorPath;
		ASSERT_THAT(IsTrue(GetSoftObjectPathByPath(*TestRunner, Actor, TEXT("SoftActorRef"), SoftActorPath), TEXT("TSoftObjectPtr member should expose a path")));
		ASSERT_THAT(IsFalse(SoftActorPath.IsNull(), TEXT("TSoftObjectPtr member should not be null after assignment")));
		FSoftObjectPath SoftScriptActorPath;
		FSoftObjectPath SoftScriptObjectPath;
		ASSERT_THAT(IsTrue(GetSoftObjectPathByPath(*TestRunner, Actor, TEXT("SoftScriptActorRef"), SoftScriptActorPath), TEXT("TSoftObjectPtr<script actor> member should expose a path")));
		ASSERT_THAT(IsTrue(GetSoftObjectPathByPath(*TestRunner, Actor, TEXT("SoftScriptObjectRef"), SoftScriptObjectPath), TEXT("TSoftObjectPtr<script UObject> member should expose a path")));
		ASSERT_THAT(IsFalse(SoftScriptActorPath.IsNull(), TEXT("TSoftObjectPtr<script actor> member should not be null after assignment")));
		ASSERT_THAT(IsFalse(SoftScriptObjectPath.IsNull(), TEXT("TSoftObjectPtr<script UObject> member should not be null after assignment")));

		FSoftObjectPath SoftActorClassPath;
		ASSERT_THAT(IsTrue(GetSoftClassPathByPath(*TestRunner, Actor, TEXT("SoftActorClassRef"), SoftActorClassPath), TEXT("TSoftClassPtr member should expose a path")));
		ASSERT_THAT(IsFalse(SoftActorClassPath.IsNull(), TEXT("TSoftClassPtr member should not be null after assignment")));
		FSoftObjectPath SoftScriptActorClassPath;
		ASSERT_THAT(IsTrue(GetSoftClassPathByPath(*TestRunner, Actor, TEXT("SoftScriptActorClassRef"), SoftScriptActorClassPath), TEXT("TSoftClassPtr<script actor> member should expose a path")));
		ASSERT_THAT(IsFalse(SoftScriptActorClassPath.IsNull(), TEXT("TSoftClassPtr<script actor> member should not be null after assignment")));
	}
};

TEST_CASE("AngelscriptBind.Game.UClassPropertyMembersCoverage.UClassScalarTextStructMemberMatrix", "[Game][UClassPropertyMembersCoverage]")
{
	FBindFixture_RuntimeUClassPropertyMembersCoverageTests_UClassPropertyMembersCoverage_0 FixtureInstance;
	FixtureInstance.UClassScalarTextStructMemberMatrix();
}
TEST_CASE("AngelscriptBind.Game.UClassPropertyMembersCoverage.UClassReferenceMemberMatrix", "[Game][UClassPropertyMembersCoverage]")
{
	FBindFixture_RuntimeUClassPropertyMembersCoverageTests_UClassPropertyMembersCoverage_0 FixtureInstance;
	FixtureInstance.UClassReferenceMemberMatrix();
}


#endif
