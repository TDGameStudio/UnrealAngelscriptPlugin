#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "StructUtils/InstancedStruct.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructInteropOperatorsCoverageTests_UStructInteropOperatorsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructInteropOperatorsCoverage = FBindFixture_RuntimeUStructInteropOperatorsCoverageTests_UStructInteropOperatorsCoverage_0;

	static UClass* CompileStructInteropOperatorsActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructInteropOperatorsActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}


	void FInstancedStructCoverageSemantics()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FInstancedStructPayload
			{
				UPROPERTY()
				int Value = 42;
			}

			UCLASS()
			class AInstancedStructCoverageActor : AActor
			{
				UPROPERTY()
				FInstancedStruct Payload;

				UPROPERTY()
				TArray<FInstancedStruct> Payloads;

				UPROPERTY()
				bool bResetInvalid = false;

				UFUNCTION()
				FInstancedStruct EchoPayload(FInstancedStruct Input)
				{
					return Input;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Payload.Reset();
					Payloads.Add(Payload);
					bResetInvalid = !Payload.IsValid() && Payloads.Num() == 1;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructInteropOperatorsActorClass(Runtime, TEXT("ASCoverageUStructInstancedStructSemantics.as"), Source, TEXT("AInstancedStructCoverageActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FInstancedStruct Coverage fixture should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* PayloadProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Payload"));
		FArrayProperty* PayloadsProperty = FindFProperty<FArrayProperty>(ScriptClass, TEXT("Payloads"));
		ASSERT_THAT(IsNotNull(PayloadProperty, TEXT("FInstancedStruct UPROPERTY should be reflected as a struct property")));
		ASSERT_THAT(IsNotNull(PayloadsProperty, TEXT("TArray<FInstancedStruct> UPROPERTY should be reflected as an array property")));
		if (PayloadProperty == nullptr || PayloadsProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(PayloadProperty->Struct == FInstancedStruct::StaticStruct(), TEXT("Payload should be backed by FInstancedStruct")));
		const FStructProperty* PayloadsInner = CastField<FStructProperty>(PayloadsProperty->Inner);
		ASSERT_THAT(IsNotNull(PayloadsInner, TEXT("TArray<FInstancedStruct> should preserve its struct element type")));
		if (PayloadsInner != nullptr)
		{
			ASSERT_THAT(IsTrue(PayloadsInner->Struct == FInstancedStruct::StaticStruct(), TEXT("TArray<FInstancedStruct> should use FInstancedStruct elements")));
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FInstancedStruct Coverage actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructInteropOperatorsActorPlay(Runtime, *Actor)));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bResetInvalid"), true,
			TEXT("FInstancedStruct Reset and container shape should execute through AS"))));
	}

	void UStructOperatorExpansion()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FExpandedOperatorStruct
			{
				UPROPERTY()
				int Value = 0;

				FExpandedOperatorStruct opSub(const FExpandedOperatorStruct& Other) const
				{
					FExpandedOperatorStruct Result;
					Result.Value = Value - Other.Value;
					return Result;
				}

				FExpandedOperatorStruct opMul(int Scale) const
				{
					FExpandedOperatorStruct Result;
					Result.Value = Value * Scale;
					return Result;
				}

				FExpandedOperatorStruct opDiv(int Divisor) const
				{
					FExpandedOperatorStruct Result;
					Result.Value = Value / Divisor;
					return Result;
				}

				FExpandedOperatorStruct opNeg() const
				{
					FExpandedOperatorStruct Result;
					Result.Value = -Value;
					return Result;
				}

				FExpandedOperatorStruct& opAddAssign(const FExpandedOperatorStruct& Other)
				{
					Value += Other.Value;
					return this;
				}

				FExpandedOperatorStruct& opSubAssign(const FExpandedOperatorStruct& Other)
				{
					Value -= Other.Value;
					return this;
				}

				FExpandedOperatorStruct& opMulAssign(const FExpandedOperatorStruct& Other)
				{
					Value *= Other.Value;
					return this;
				}

				FExpandedOperatorStruct& opDivAssign(const FExpandedOperatorStruct& Other)
				{
					Value /= Other.Value;
					return this;
				}
			}

			UCLASS()
			class AExpandedOperatorActor : AActor
			{
				UPROPERTY()
				int Results = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FExpandedOperatorStruct A;
					A.Value = 12;
					FExpandedOperatorStruct B;
					B.Value = 3;
					FExpandedOperatorStruct C = A - B;
					FExpandedOperatorStruct D = A * 2;
					FExpandedOperatorStruct E = A / 3;
					FExpandedOperatorStruct F = -A;
					C += B;
					C -= B;
					C *= B;
					C /= B;
					Results = C.Value + D.Value + E.Value + F.Value;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructInteropOperatorsActorClass(Runtime, TEXT("ASCoverageUStructOperatorExpansion.as"), Source, TEXT("AExpandedOperatorActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("expanded USTRUCT operator fixture should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("expanded USTRUCT operator actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructInteropOperatorsActorPlay(Runtime, *Actor)));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Results"), 25,
			TEXT("expanded USTRUCT operators should execute and preserve compound assignment semantics"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructInteropOperatorsCoverage.FInstancedStructCoverageSemantics", "[Game][UStructInteropOperatorsCoverage]")
{
	FBindFixture_RuntimeUStructInteropOperatorsCoverageTests_UStructInteropOperatorsCoverage_0 FixtureInstance;
	FixtureInstance.FInstancedStructCoverageSemantics();
}
TEST_CASE("AngelscriptBind.Game.UStructInteropOperatorsCoverage.UStructOperatorExpansion", "[Game][UStructInteropOperatorsCoverage]")
{
	FBindFixture_RuntimeUStructInteropOperatorsCoverageTests_UStructInteropOperatorsCoverage_0 FixtureInstance;
	FixtureInstance.UStructOperatorExpansion();
}


#endif
