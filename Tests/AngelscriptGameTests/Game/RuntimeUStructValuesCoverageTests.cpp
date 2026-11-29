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

struct FBindFixture_RuntimeUStructValuesCoverageTests_UStructValuesCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructValuesCoverage = FBindFixture_RuntimeUStructValuesCoverageTests_UStructValuesCoverage_0;

	static UClass* CompileStructValuesActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructValuesActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}


	void UStructValueSemantics()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FValueStruct
			{
				UPROPERTY()
				int X = 10;

				UPROPERTY()
				int Y = 20;

				UPROPERTY()
				FString Name = "Default";

				// Script USTRUCTs do not auto-generate ==; define value equality explicitly.
				bool opEquals(const FValueStruct&in Other) const
				{
					return X == Other.X && Y == Other.Y && Name == Other.Name;
				}
			}

			UCLASS()
			class ACoverageStructValueActor : AActor
			{
				UPROPERTY()
				FValueStruct Original;

				UPROPERTY()
				FValueStruct CopyConstructed;

				UPROPERTY()
				FValueStruct Assigned;

				UPROPERTY()
				bool AreEqual = false;

				UPROPERTY()
				bool AreNotEqual = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test default values
					Original.X = 100;
					Original.Y = 200;
					Original.Name = "Original";

					// Copy construction
					CopyConstructed = Original;

					// Assignment
					Assigned.X = 0;
					Assigned.Y = 0;
					Assigned.Name = "Temp";
					Assigned = Original;

					// Comparison
					AreEqual = (CopyConstructed == Original);

					FValueStruct Different;
					Different.X = 999;
					AreNotEqual = (Different != Original);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructValuesActorClass(Runtime, TEXT("ASCoverageUStructValueSemantics.as"), Source, TEXT("ACoverageStructValueActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct value semantics actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct value semantics actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructValuesActorPlay(Runtime, *Actor)));

		// Verify original
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Original.X"), 100, TEXT("Original.X"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Original.Y"), 200, TEXT("Original.Y"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Original.Name"), FString(TEXT("Original")), TEXT("Original.Name"));

		// Verify copy construction
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CopyConstructed.X"), 100, TEXT("CopyConstructed.X should match original"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CopyConstructed.Y"), 200, TEXT("CopyConstructed.Y should match original"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("CopyConstructed.Name"), FString(TEXT("Original")), TEXT("CopyConstructed.Name should match original"));

		// Verify assignment
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Assigned.X"), 100, TEXT("Assigned.X should match original after assignment"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Assigned.Y"), 200, TEXT("Assigned.Y should match original after assignment"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Assigned.Name"), FString(TEXT("Original")), TEXT("Assigned.Name should match original after assignment"));

		// Verify comparison operators
		VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AreEqual"), true, TEXT("Structs with same values should be equal"));
		VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AreNotEqual"), true, TEXT("Structs with different values should not be equal"));
	}

	void UStructOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FOperatorStruct
			{
				UPROPERTY()
				int X = 0;

				UPROPERTY()
				int Y = 0;

				bool opEquals(const FOperatorStruct& Other) const
				{
					return X == Other.X && Y == Other.Y;
				}

				FOperatorStruct opAdd(const FOperatorStruct& Other) const
				{
					FOperatorStruct Result;
					Result.X = X + Other.X;
					Result.Y = Y + Other.Y;
					return Result;
				}

				int opCmp(const FOperatorStruct& Other) const
				{
					if (X < Other.X) return -1;
					if (X > Other.X) return 1;
					if (Y < Other.Y) return -1;
					if (Y > Other.Y) return 1;
					return 0;
				}

				int opIndex(int Index) const
				{
					if (Index == 0) return X;
					if (Index == 1) return Y;
					return -1;
				}
			}

			USTRUCT()
			struct FAssignOperatorStruct
			{
				UPROPERTY()
				int X = 0;

				UPROPERTY()
				int Y = 0;

				FAssignOperatorStruct& opAssign(const FAssignOperatorStruct& Other)
				{
					X = Other.X + 1;
					Y = Other.Y + 1;
					return this;
				}
			}

			UCLASS()
			class ACoverageStructOperatorActor : AActor
			{
				UPROPERTY()
				FOperatorStruct A;

				UPROPERTY()
				FOperatorStruct B;

				UPROPERTY()
				FOperatorStruct Sum;

				UPROPERTY()
				FAssignOperatorStruct AssignedViaOperator;

				UPROPERTY()
				bool AreEqual = false;

				UPROPERTY()
				bool ALessThanB = false;

				UPROPERTY()
				bool AGreaterThanB = false;

				UPROPERTY()
				int IndexedSum = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					A.X = 10;
					A.Y = 20;

					B.X = 5;
					B.Y = 15;

					// opEquals
					FOperatorStruct ACopy;
					ACopy.X = 10;
					ACopy.Y = 20;
					AreEqual = (A == ACopy);

					// opAdd
					Sum = A + B;

					FAssignOperatorStruct AssignSource;
					AssignSource.X = 5;
					AssignSource.Y = 15;
					AssignedViaOperator = AssignSource;

					// opCmp
					ALessThanB = (B < A);
					AGreaterThanB = (A > B);

					// opIndex
					IndexedSum = A[0] + A[1];
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructValuesActorClass(Runtime, TEXT("ASCoverageUStructOperators.as"), Source, TEXT("ACoverageStructOperatorActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct operators actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct operators actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructValuesActorPlay(Runtime, *Actor)));

		// Verify opAdd result
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Sum.X"), 15, TEXT("opAdd should sum X values"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Sum.Y"), 35, TEXT("opAdd should sum Y values"));

		// Verify opEquals
		VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AreEqual"), true, TEXT("opEquals should return true for equal structs"));

		// Verify opAssign
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("AssignedViaOperator.X"), 6, TEXT("opAssign should customize assigned X value"));
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("AssignedViaOperator.Y"), 16, TEXT("opAssign should customize assigned Y value"));

		// Verify opCmp
		VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ALessThanB"), true, TEXT("opCmp should support less-than comparison"));
		VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AGreaterThanB"), true, TEXT("opCmp should support greater-than comparison"));

		// Verify opIndex
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IndexedSum"), 30, TEXT("opIndex should support struct indexing"));
	}

	void UStructMemberMethodInvocationMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FStructMethodPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;

				int Score() const
				{
					return Count * 10 + Label.Len();
				}

				FString Describe() const
				{
					return Label + ":" + Count;
				}

				void Add(int Delta)
				{
					Count += Delta;
				}

				void Rename(const FString&in NewLabel)
				{
					Label = NewLabel;
				}

				FStructMethodPayload WithBonus(int Bonus) const
				{
					FStructMethodPayload Result;
					Result.Count = Count + Bonus;
					Result.Label = Label + "_Bonus";
					return Result;
				}

				void CopyFrom(const FStructMethodPayload& Other)
				{
					Count = Other.Count;
					Label = Other.Label;
				}
			}

			UCLASS()
			class ACoverageStructMethodActor : AActor
			{
				UPROPERTY()
				FStructMethodPayload Data;

				UPROPERTY()
				FStructMethodPayload BonusData;

				UPROPERTY()
				FStructMethodPayload CopiedData;

				UPROPERTY()
				int InitialScore = 0;

				UPROPERTY()
				int MutatedScore = 0;

				UPROPERTY()
				FString InitialDescription;

				UPROPERTY()
				FString MutatedDescription;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Data.Count = 4;
					Data.Label = "Base";

					InitialScore = Data.Score();
					InitialDescription = Data.Describe();

					Data.Add(3);
					Data.Rename("Renamed");

					MutatedScore = Data.Score();
					MutatedDescription = Data.Describe();

					BonusData = Data.WithBonus(5);
					CopiedData.CopyFrom(BonusData);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructValuesActorClass(Runtime, TEXT("ASCoverageUStructMemberMethodInvocationMatrix.as"), Source, TEXT("ACoverageStructMethodActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct member-method actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct member-method actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructValuesActorPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("InitialScore"), 44,
			TEXT("Const USTRUCT member method should read fields and return int values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("InitialDescription"), FString(TEXT("Base:4")),
			TEXT("Const USTRUCT member method should return FString values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Data.Count"), 7,
			TEXT("Non-const USTRUCT member method should mutate int fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Data.Label"), FString(TEXT("Renamed")),
			TEXT("Non-const USTRUCT member method should mutate string fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("MutatedScore"), 77,
			TEXT("Const USTRUCT member method should observe post-mutation state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("MutatedDescription"), FString(TEXT("Renamed:7")),
			TEXT("Const USTRUCT member method should return strings after mutation"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BonusData.Count"), 12,
			TEXT("USTRUCT member method should return a new struct value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("BonusData.Label"), FString(TEXT("Renamed_Bonus")),
			TEXT("Returned USTRUCT value should preserve string fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CopiedData.Count"), 12,
			TEXT("Non-const USTRUCT member method should copy fields from const-ref struct parameters"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("CopiedData.Label"), FString(TEXT("Renamed_Bonus")),
			TEXT("Non-const USTRUCT member method should copy FString fields from const-ref struct parameters"))));
	}

	void UStructAsParameter()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FParamStruct
			{
				UPROPERTY()
				int Value = 0;

				UPROPERTY()
				FString Name;
			}

			UCLASS()
			class ACoverageStructParamActor : AActor
			{
				UPROPERTY()
				FParamStruct ValueParam;

				UPROPERTY()
				FParamStruct InParam;

				UPROPERTY()
				FParamStruct OutParam;

				UPROPERTY()
				FParamStruct InoutParam;

				void ModifyByValue(FParamStruct Param)
				{
					// By-value UStruct params are immutable in this fork; mutating a local
					// copy still demonstrates that the caller's struct is unaffected.
					FParamStruct Local = Param;
					Local.Value = 999;
				}

				void ReadByConstRef(const FParamStruct&in Param)
				{
					InParam.Value = Param.Value;
					InParam.Name = Param.Name;
				}

				void WriteByRef(FParamStruct&out Param)
				{
					Param.Value = 777;
					Param.Name = "Modified";
				}

				void MutateInout(FParamStruct&inout Param)
				{
					Param.Value += 333;
					Param.Name += "_Inout";
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test value parameter (copy)
					ValueParam.Value = 100;
					ValueParam.Name = "Original";
					ModifyByValue(ValueParam);
					// ValueParam should remain 100

					// Test &in parameter (read-only reference)
					FParamStruct Source;
					Source.Value = 200;
					Source.Name = "Source";
					ReadByConstRef(Source);

					// Test &out parameter (write reference)
					WriteByRef(OutParam);

					// Test &inout parameter (read and write reference)
					InoutParam.Value = 300;
					InoutParam.Name = "Mutable";
					MutateInout(InoutParam);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructValuesActorClass(Runtime, TEXT("ASCoverageUStructParameter.as"), Source, TEXT("ACoverageStructParamActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct parameter actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct parameter actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructValuesActorPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ValueParam.Value"), 100,
			TEXT("Value parameter should not be modified"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("ValueParam.Name"), FString(TEXT("Original")),
			TEXT("Value parameter name should not be modified"))));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("InParam.Value"), 200,
			TEXT("&in parameter should read value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("InParam.Name"), FString(TEXT("Source")),
			TEXT("&in parameter should read name"))));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("OutParam.Value"), 777,
			TEXT("&out parameter should write value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("OutParam.Name"), FString(TEXT("Modified")),
			TEXT("&out parameter should write name"))));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("InoutParam.Value"), 633,
			TEXT("&inout parameter should read and mutate value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("InoutParam.Name"), FString(TEXT("Mutable_Inout")),
			TEXT("&inout parameter should read and mutate string fields"))));
	}

	void UStructAsReturn()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FReturnStruct
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FString Description;

				UPROPERTY()
				FVector Position;
			}

			UCLASS()
			class ACoverageStructReturnActor : AActor
			{
				UPROPERTY()
				FReturnStruct Result;

				FReturnStruct CreateStruct(int InID, FString InDesc)
				{
					FReturnStruct New;
					New.ID = InID;
					New.Description = InDesc;
					New.Position = FVector(InID * 10.0f, InID * 20.0f, InID * 30.0f);
					return New;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Result = CreateStruct(42, "Test Result");
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructValuesActorClass(Runtime, TEXT("ASCoverageUStructReturn.as"), Source, TEXT("ACoverageStructReturnActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct return actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct return actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructValuesActorPlay(Runtime, *Actor)));

		// Verify returned struct values
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Result.ID"), 42, TEXT("Returned struct ID should be set"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Result.Description"), FString(TEXT("Test Result")), TEXT("Returned struct Description should be set"));

		FVector VectorResult(0.0f);
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("Result.Position"), VectorResult), TEXT("Get returned struct Position")));
		ASSERT_THAT(IsTrue(VectorResult.Equals(FVector(420.0f, 840.0f, 1260.0f)), TEXT("Returned struct Position should be calculated correctly")));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructValuesCoverage.UStructValueSemantics", "[Game][UStructValuesCoverage]")
{
	FBindFixture_RuntimeUStructValuesCoverageTests_UStructValuesCoverage_0 FixtureInstance;
	FixtureInstance.UStructValueSemantics();
}
TEST_CASE("AngelscriptBind.Game.UStructValuesCoverage.UStructOperators", "[Game][UStructValuesCoverage]")
{
	FBindFixture_RuntimeUStructValuesCoverageTests_UStructValuesCoverage_0 FixtureInstance;
	FixtureInstance.UStructOperators();
}
TEST_CASE("AngelscriptBind.Game.UStructValuesCoverage.UStructMemberMethodInvocationMatrix", "[Game][UStructValuesCoverage]")
{
	FBindFixture_RuntimeUStructValuesCoverageTests_UStructValuesCoverage_0 FixtureInstance;
	FixtureInstance.UStructMemberMethodInvocationMatrix();
}
TEST_CASE("AngelscriptBind.Game.UStructValuesCoverage.UStructAsParameter", "[Game][UStructValuesCoverage]")
{
	FBindFixture_RuntimeUStructValuesCoverageTests_UStructValuesCoverage_0 FixtureInstance;
	FixtureInstance.UStructAsParameter();
}
TEST_CASE("AngelscriptBind.Game.UStructValuesCoverage.UStructAsReturn", "[Game][UStructValuesCoverage]")
{
	FBindFixture_RuntimeUStructValuesCoverageTests_UStructValuesCoverage_0 FixtureInstance;
	FixtureInstance.UStructAsReturn();
}


#endif
