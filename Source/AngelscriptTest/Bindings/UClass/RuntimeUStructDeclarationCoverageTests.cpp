#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;

TEST_CLASS_WITH_FLAGS(UStructDeclarationCoverage, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	static UClass* CompileStructDeclarationActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructDeclarationActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}


	TEST_METHOD(UStructBasicDeclaration)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			// USTRUCT() - minimal declaration
			USTRUCT()
			struct FSimpleStruct
			{
				UPROPERTY()
				int Value = 42;
			}

			// Plain struct without USTRUCT (script-only)
			struct FPlainStruct
			{
				int X = 10;
				int Y = 20;
			}

			// Nested struct
			USTRUCT()
			struct FNestedOuter
			{
				UPROPERTY()
				int OuterValue = 100;

				UPROPERTY()
				FSimpleStruct InnerStruct;
			}

			UCLASS()
			class ACoverageStructBasicActor : AActor
			{
				UPROPERTY()
				FSimpleStruct SimpleData;

				UPROPERTY()
				FNestedOuter NestedData;

				FPlainStruct PlainData;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					SimpleData.Value = 99;
					NestedData.OuterValue = 200;
					NestedData.InnerStruct.Value = 300;
					PlainData.X = 50;
					PlainData.Y = 75;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructDeclarationActorClass(Runtime, TEXT("ASCoverageUStructBasicDecl.as"), Source, TEXT("ACoverageStructBasicActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct basic declaration actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct basic declaration actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructDeclarationActorPlay(Runtime, *Actor)));

		// Verify USTRUCT members
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("SimpleData.Value"), 99, TEXT("FSimpleStruct.Value should be set"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.OuterValue"), 200, TEXT("FNestedOuter.OuterValue should be set"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.InnerStruct.Value"), 300, TEXT("Nested FSimpleStruct.Value should be set"));
	}

	TEST_METHOD(UStructNamespacedDeclarationAndReflection)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			namespace CoverageStructNS
			{
				USTRUCT(BlueprintType)
				struct FNamespacedStruct
				{
					UPROPERTY()
					int Count = 0;

					UPROPERTY()
					FString Label;
				}
			}

			UCLASS()
			class ACoverageStructNamespacedActor : AActor
			{
				UPROPERTY()
				CoverageStructNS::FNamespacedStruct Data;

				UPROPERTY()
				CoverageStructNS::FNamespacedStruct LastAccepted;

				UFUNCTION(BlueprintCallable)
				void Accept(CoverageStructNS::FNamespacedStruct Payload)
				{
					LastAccepted = Payload;
				}

				UFUNCTION(BlueprintCallable)
				CoverageStructNS::FNamespacedStruct MakePayload(int InCount, const FString&in InLabel)
				{
					CoverageStructNS::FNamespacedStruct Result;
					Result.Count = InCount;
					Result.Label = InLabel;
					return Result;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Data = MakePayload(31, "Namespaced");
					Accept(Data);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructDeclarationActorClass(Runtime, TEXT("ASCoverageUStructNamespacedDeclarationAndReflection.as"), Source, TEXT("ACoverageStructNamespacedActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct namespaced actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		FStructProperty* LastAcceptedProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("LastAccepted"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Namespaced USTRUCT property should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(LastAcceptedProperty, TEXT("Second namespaced USTRUCT property should reflect as FStructProperty")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr || LastAcceptedProperty == nullptr || LastAcceptedProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(DataProperty->Struct, LastAcceptedProperty->Struct,
			TEXT("Namespaced USTRUCT properties should share the same generated UScriptStruct")));

		UFunction* AcceptFunction = ScriptClass->FindFunctionByName(TEXT("Accept"));
		UFunction* MakePayloadFunction = ScriptClass->FindFunctionByName(TEXT("MakePayload"));
		ASSERT_THAT(IsNotNull(AcceptFunction, TEXT("Namespaced USTRUCT parameter function should reflect")));
		ASSERT_THAT(IsNotNull(MakePayloadFunction, TEXT("Namespaced USTRUCT return function should reflect")));
		if (AcceptFunction == nullptr || MakePayloadFunction == nullptr)
		{
			return;
		}

		FStructProperty* AcceptPayloadProperty = FindFProperty<FStructProperty>(AcceptFunction, TEXT("Payload"));
		FStructProperty* ReturnPayloadProperty = CastField<FStructProperty>(MakePayloadFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(AcceptPayloadProperty, TEXT("Namespaced USTRUCT UFUNCTION parameter should reflect")));
		ASSERT_THAT(IsNotNull(ReturnPayloadProperty, TEXT("Namespaced USTRUCT UFUNCTION return should reflect")));
		if (AcceptPayloadProperty == nullptr || AcceptPayloadProperty->Struct == nullptr
			|| ReturnPayloadProperty == nullptr || ReturnPayloadProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(DataProperty->Struct, AcceptPayloadProperty->Struct,
			TEXT("Namespaced USTRUCT property and parameter should share generated type identity")));
		ASSERT_THAT(AreEqual(DataProperty->Struct, ReturnPayloadProperty->Struct,
			TEXT("Namespaced USTRUCT property and return value should share generated type identity")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct namespaced actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructDeclarationActorPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Data.Count"), 31,
			TEXT("Namespaced USTRUCT return should initialize int fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Data.Label"), FString(TEXT("Namespaced")),
			TEXT("Namespaced USTRUCT return should initialize string fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastAccepted.Count"), 31,
			TEXT("Namespaced USTRUCT parameter should copy int fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastAccepted.Label"), FString(TEXT("Namespaced")),
			TEXT("Namespaced USTRUCT parameter should copy string fields"))));
	}

	TEST_METHOD(UStructSpecifiers)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FBlueprintTypeStruct
			{
				UPROPERTY()
				int Value = 10;
			}

			UCLASS()
			class ACoverageStructSpecifierActor : AActor
			{
				UPROPERTY()
				FBlueprintTypeStruct BPData;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BPData.Value = 100;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructDeclarationActorClass(Runtime, TEXT("ASCoverageUStructSpecifiers.as"), Source, TEXT("ACoverageStructSpecifierActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct specifier actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* BPDataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("BPData"));
		ASSERT_THAT(IsNotNull(BPDataProperty, TEXT("BlueprintType struct property should reflect as FStructProperty")));
		if (BPDataProperty == nullptr || BPDataProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(FString(TEXT("true")), BPDataProperty->Struct->GetMetaData(TEXT("BlueprintType")),
			TEXT("USTRUCT(BlueprintType) should persist BlueprintType metadata on the generated UScriptStruct")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct specifier actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructDeclarationActorPlay(Runtime, *Actor)));

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BPData.Value"), 100, TEXT("BlueprintType struct should work"));
	}

	TEST_METHOD(UStructNested)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FInnerStruct
			{
				UPROPERTY()
				int InnerValue = 0;

				UPROPERTY()
				FString InnerName;
			}

			USTRUCT()
			struct FMiddleStruct
			{
				UPROPERTY()
				int MiddleValue = 0;

				UPROPERTY()
				FInnerStruct InnerData;

				UPROPERTY()
				TArray<FInnerStruct> InnerArray;
			}

			USTRUCT()
			struct FOuterStruct
			{
				UPROPERTY()
				int OuterValue = 0;

				UPROPERTY()
				FMiddleStruct MiddleData;

				UPROPERTY()
				FInnerStruct DirectInner;

				UPROPERTY()
				TArray<FMiddleStruct> MiddleArray;
			}

			UCLASS()
			class ACoverageStructNestedActor : AActor
			{
				UPROPERTY()
				FOuterStruct NestedData;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Set outer level
					NestedData.OuterValue = 100;

					// Set middle level
					NestedData.MiddleData.MiddleValue = 200;

					// Set inner level (through middle)
					NestedData.MiddleData.InnerData.InnerValue = 300;
					NestedData.MiddleData.InnerData.InnerName = "DeepInner";

					// Set direct inner
					NestedData.DirectInner.InnerValue = 400;
					NestedData.DirectInner.InnerName = "DirectInner";

					// Set array of inner structs in middle
					FInnerStruct Inner1;
					Inner1.InnerValue = 301;
					Inner1.InnerName = "Inner1";
					NestedData.MiddleData.InnerArray.Add(Inner1);

					FInnerStruct Inner2;
					Inner2.InnerValue = 302;
					Inner2.InnerName = "Inner2";
					NestedData.MiddleData.InnerArray.Add(Inner2);

					// Set array of middle structs
					FMiddleStruct Middle1;
					Middle1.MiddleValue = 201;
					Middle1.InnerData.InnerValue = 311;
					Middle1.InnerData.InnerName = "MiddleArray1Inner";
					NestedData.MiddleArray.Add(Middle1);

					FMiddleStruct Middle2;
					Middle2.MiddleValue = 202;
					Middle2.InnerData.InnerValue = 312;
					Middle2.InnerData.InnerName = "MiddleArray2Inner";
					NestedData.MiddleArray.Add(Middle2);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructDeclarationActorClass(Runtime, TEXT("ASCoverageUStructNested.as"), Source, TEXT("ACoverageStructNestedActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct nested actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct nested actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructDeclarationActorPlay(Runtime, *Actor)));

		// Verify outer level
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.OuterValue"), 100, TEXT("Outer level value"));

		// Verify middle level
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.MiddleData.MiddleValue"), 200, TEXT("Middle level value"));

		// Verify inner level (3 levels deep)
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.MiddleData.InnerData.InnerValue"), 300, TEXT("Inner level value (3 deep)"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("NestedData.MiddleData.InnerData.InnerName"), FString(TEXT("DeepInner")), TEXT("Inner level name (3 deep)"));

		// Verify direct inner (2 levels deep)
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.DirectInner.InnerValue"), 400, TEXT("Direct inner value"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("NestedData.DirectInner.InnerName"), FString(TEXT("DirectInner")), TEXT("Direct inner name"));

		// Verify array of inner structs in middle
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.MiddleData.InnerArray[0].InnerValue"), 301, TEXT("InnerArray[0].InnerValue"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("NestedData.MiddleData.InnerArray[0].InnerName"), FString(TEXT("Inner1")), TEXT("InnerArray[0].InnerName"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.MiddleData.InnerArray[1].InnerValue"), 302, TEXT("InnerArray[1].InnerValue"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("NestedData.MiddleData.InnerArray[1].InnerName"), FString(TEXT("Inner2")), TEXT("InnerArray[1].InnerName"));

		// Verify array of middle structs with nested inner structs
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.MiddleArray[0].MiddleValue"), 201, TEXT("MiddleArray[0].MiddleValue"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.MiddleArray[0].InnerData.InnerValue"), 311, TEXT("MiddleArray[0].InnerData.InnerValue"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("NestedData.MiddleArray[0].InnerData.InnerName"), FString(TEXT("MiddleArray1Inner")), TEXT("MiddleArray[0].InnerData.InnerName"));

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.MiddleArray[1].MiddleValue"), 202, TEXT("MiddleArray[1].MiddleValue"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NestedData.MiddleArray[1].InnerData.InnerValue"), 312, TEXT("MiddleArray[1].InnerData.InnerValue"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("NestedData.MiddleArray[1].InnerData.InnerName"), FString(TEXT("MiddleArray2Inner")), TEXT("MiddleArray[1].InnerData.InnerName"));
	}
};

#endif
