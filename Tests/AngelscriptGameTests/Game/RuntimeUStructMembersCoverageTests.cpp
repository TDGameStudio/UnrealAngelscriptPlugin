#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptStructMemberAccess;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructMembersCoverageTests_UStructMembersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructMembersCoverage = FBindFixture_RuntimeUStructMembersCoverageTests_UStructMembersCoverage_0;

	static UClass* CompileStructMembersActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructMembersActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	using FScriptFloatProperty = FDoubleProperty;

	using FScriptFloatValue = double;


	void UStructMembers()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FComplexStruct
			{
				UPROPERTY(EditAnywhere)
				int IntValue = 0;

				UPROPERTY(EditAnywhere)
				float FloatValue = 0.0f;

				UPROPERTY(EditAnywhere)
				bool BoolValue = false;

				UPROPERTY(EditAnywhere, BlueprintReadWrite)
				FString StringValue;

				UPROPERTY(EditAnywhere, BlueprintReadWrite)
				FName NameValue;

				UPROPERTY(EditAnywhere)
				FVector VectorValue;

				UPROPERTY()
				AActor ActorRef;

				UPROPERTY()
				TArray<int> IntArray;

				UPROPERTY()
				TArray<FString> StringArray;
			}

			UCLASS()
			class ACoverageStructMemberActor : AActor
			{
				UPROPERTY()
				FComplexStruct Data;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Data.IntValue = 42;
					Data.FloatValue = 3.14f;
					Data.BoolValue = true;
					Data.StringValue = "Hello";
					Data.NameValue = FName("TestName");
					Data.VectorValue = FVector(1.0f, 2.0f, 3.0f);
					Data.ActorRef = this;
					Data.IntArray.Add(10);
					Data.IntArray.Add(20);
					Data.StringArray.Add("First");
					Data.StringArray.Add("Second");
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructMembersActorClass(Runtime, TEXT("ASCoverageUStructMembers.as"), Source, TEXT("ACoverageStructMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct members actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct members actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructMembersActorPlay(Runtime, *Actor)));

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Data.IntValue"), 42, TEXT("Struct int member"));
		VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("Data.FloatValue"), 3.14, TEXT("Struct float member"));
		VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("Data.BoolValue"), true, TEXT("Struct bool member"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Data.StringValue"), FString(TEXT("Hello")), TEXT("Struct FString member"));
		VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("Data.NameValue"), FName(TEXT("TestName")), TEXT("Struct FName member"));

		// Verify FVector
		FVector VectorResult(0.0f);
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("Data.VectorValue"), VectorResult), TEXT("Get FVector from struct")));
		ASSERT_THAT(IsTrue(VectorResult.Equals(FVector(1.0f, 2.0f, 3.0f)), TEXT("Struct FVector member should match")));

		// Verify AActor reference
		UObject* ActorRefObj = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("Data.ActorRef"), ActorRefObj), TEXT("Get AActor ref from struct")));
		AActor* ActorRef = Cast<AActor>(ActorRefObj);
		ASSERT_THAT(AreEqual(Actor, ActorRef, TEXT("Struct AActor reference should point to self")));

		// Verify TArray<int>
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Data.IntArray[0]"), 10, TEXT("Struct TArray<int>[0]"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Data.IntArray[1]"), 20, TEXT("Struct TArray<int>[1]"));

		// Verify TArray<FString>
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Data.StringArray[0]"), FString(TEXT("First")), TEXT("Struct TArray<FString>[0]"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Data.StringArray[1]"), FString(TEXT("Second")), TEXT("Struct TArray<FString>[1]"));
	}

	void UStructExtendedMemberTypeMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class UCoverageStructMemberObject : UObject
			{
				UPROPERTY()
				int Value = 17;
			}

			USTRUCT(BlueprintType)
			struct FStructExtendedMemberData
			{
				UPROPERTY()
				double DoubleValue = 0.0;

				UPROPERTY()
				FText TextValue;

				UPROPERTY()
				FRotator RotatorValue;

				UPROPERTY()
				FQuat QuatValue;

				UPROPERTY()
				FTransform TransformValue;

				UPROPERTY()
				UCoverageStructMemberObject ObjectRef;

				UPROPERTY()
				TSubclassOf<AActor> ActorClass;

				UPROPERTY()
				TWeakObjectPtr<AActor> WeakActor;

				UPROPERTY()
				TSoftObjectPtr<AActor> SoftActor;

				UPROPERTY()
				TSoftClassPtr<AActor> SoftActorClass;
			}

			UCLASS()
			class ACoverageStructExtendedMemberActor : AActor
			{
				UPROPERTY()
				FStructExtendedMemberData Data;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Data.DoubleValue = 6.25;
					Data.TextValue = FText::FromString("Struct extended text");
					Data.RotatorValue = FRotator(10, 20, 30);
					Data.QuatValue = FQuat(FRotator(0, 90, 0));
					Data.TransformValue = FTransform(FRotator(0, 45, 0), FVector(3, 4, 5), FVector(2, 2, 2));
					Data.ObjectRef = Cast<UCoverageStructMemberObject>(NewObject(this, UCoverageStructMemberObject::StaticClass()));
					Data.ActorClass = ACoverageStructExtendedMemberActor::StaticClass();
					Data.WeakActor = this;
					Data.SoftActor = this;
					Data.SoftActorClass = ACoverageStructExtendedMemberActor::StaticClass();
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructMembersActorClass(Runtime, TEXT("ASCoverageUStructExtendedMemberTypeMatrix.as"), Source, TEXT("ACoverageStructExtendedMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct extended member actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Data should reflect as FStructProperty")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr)
		{
			return;
		}

		UScriptStruct* DataStruct = DataProperty->Struct;
		ASSERT_THAT(IsNotNull(FindFProperty<FDoubleProperty>(DataStruct, TEXT("DoubleValue")), TEXT("double member should reflect as FDoubleProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FTextProperty>(DataStruct, TEXT("TextValue")), TEXT("FText member should reflect as FTextProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(DataStruct, TEXT("RotatorValue")), TEXT("FRotator member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(DataStruct, TEXT("QuatValue")), TEXT("FQuat member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(DataStruct, TEXT("TransformValue")), TEXT("FTransform member should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FObjectProperty>(DataStruct, TEXT("ObjectRef")), TEXT("UObject member should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FClassProperty>(DataStruct, TEXT("ActorClass")), TEXT("TSubclassOf member should reflect as FClassProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FWeakObjectProperty>(DataStruct, TEXT("WeakActor")), TEXT("TWeakObjectPtr member should reflect as FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FSoftObjectProperty>(DataStruct, TEXT("SoftActor")), TEXT("TSoftObjectPtr member should reflect as FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(FindFProperty<FSoftClassProperty>(DataStruct, TEXT("SoftActorClass")), TEXT("TSoftClassPtr member should reflect as FSoftClassProperty")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct extended member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructMembersActorPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("Data.DoubleValue"), 6.25, TEXT("double member should round-trip"))));
		FText TextValue;
		ASSERT_THAT(IsTrue(GetTextByPath(*TestRunner, Actor, TEXT("Data.TextValue"), TextValue), TEXT("FText member should be readable")));
		ASSERT_THAT(AreEqual(FString(TEXT("Struct extended text")), TextValue.ToString(), TEXT("FText member should round-trip")));

		FRotator RotatorValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FRotator>(*TestRunner, Actor, TEXT("Data.RotatorValue"), RotatorValue), TEXT("FRotator member should be readable")));
		ASSERT_THAT(IsTrue(RotatorValue.Equals(FRotator(10, 20, 30), 0.001), TEXT("FRotator member should round-trip")));

		FQuat QuatValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FQuat>(*TestRunner, Actor, TEXT("Data.QuatValue"), QuatValue), TEXT("FQuat member should be readable")));
		ASSERT_THAT(IsTrue(QuatValue.Equals(FQuat(FRotator(0, 90, 0)), 0.001), TEXT("FQuat member should round-trip")));

		FTransform TransformValue;
		ASSERT_THAT(IsTrue(GetStructByPath<FTransform>(*TestRunner, Actor, TEXT("Data.TransformValue"), TransformValue), TEXT("FTransform member should be readable")));
		ASSERT_THAT(IsTrue(TransformValue.Equals(FTransform(FRotator(0, 45, 0), FVector(3, 4, 5), FVector(2, 2, 2)), 0.001), TEXT("FTransform member should round-trip")));

		UObject* ObjectRef = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("Data.ObjectRef"), ObjectRef), TEXT("UObject member should be readable")));
		ASSERT_THAT(IsNotNull(ObjectRef, TEXT("UObject member should store NewObject result")));

		UObject* WeakObject = nullptr;
		ASSERT_THAT(IsTrue(GetWeakObjectByPath(*TestRunner, Actor, TEXT("Data.WeakActor"), WeakObject), TEXT("TWeakObjectPtr member should be readable")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), WeakObject, TEXT("TWeakObjectPtr member should resolve to the actor")));

		FSoftObjectPath SoftActorPath;
		ASSERT_THAT(IsTrue(GetSoftObjectPathByPath(*TestRunner, Actor, TEXT("Data.SoftActor"), SoftActorPath), TEXT("TSoftObjectPtr member should expose a path")));
		ASSERT_THAT(IsFalse(SoftActorPath.IsNull(), TEXT("TSoftObjectPtr member should not be null after assignment")));

		FSoftObjectPath SoftActorClassPath;
		ASSERT_THAT(IsTrue(GetSoftClassPathByPath(*TestRunner, Actor, TEXT("Data.SoftActorClass"), SoftActorClassPath), TEXT("TSoftClassPtr member should expose a path")));
		ASSERT_THAT(IsFalse(SoftActorClassPath.IsNull(), TEXT("TSoftClassPtr member should not be null after assignment")));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructMembersCoverage.UStructMembers", "[Game][UStructMembersCoverage]")
{
	FBindFixture_RuntimeUStructMembersCoverageTests_UStructMembersCoverage_0 FixtureInstance;
	FixtureInstance.UStructMembers();
}
TEST_CASE("AngelscriptBind.Game.UStructMembersCoverage.UStructExtendedMemberTypeMatrix", "[Game][UStructMembersCoverage]")
{
	FBindFixture_RuntimeUStructMembersCoverageTests_UStructMembersCoverage_0 FixtureInstance;
	FixtureInstance.UStructExtendedMemberTypeMatrix();
}


#endif
