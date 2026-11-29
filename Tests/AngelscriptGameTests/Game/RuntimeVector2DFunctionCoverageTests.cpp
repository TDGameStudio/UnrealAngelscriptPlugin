#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;

struct FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using Vector2DFunctionCoverage = FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0;

	static asIScriptModule* CompileVector2DModule(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		if (!Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)) return nullptr;
		return Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
	}

	bool ExpectVector2DFunctionRejection(const TCHAR* Name, const FString& Source, const TCHAR* Reason)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation);
		TestRunner->AddInfo(FString::Printf(TEXT("OriginalVector2DBoundary %s Compiled=%d"), Name, bCompiled));
		return !bCompiled && Observation.CompiledModuleCount == 0 &&
			Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
			{
				return Diagnostic.bIsError && Diagnostic.Message.Contains(Reason, ESearchCase::CaseSensitive);
			});
	}

	void FunctionParametersValue()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector2D AcceptVector(FVector2D v)
		{
			return v * 2.0;
		}

		float AcceptTwoVectors(FVector2D a, FVector2D b)
		{
			return a.Distance(b);
		}
		)AS");
		asIScriptModule* Module = CompileVector2DModule(Runtime, TEXT("ASCovFVector2DFunc_ParamValue"), Source);
		{
			const FString RejectedSource = TEXT(R"AS(
				float TryStaticDistance(FVector2D A, FVector2D B)
				{
					return FVector2D::Distance(A, B);
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVector2DFunctionRejection(TEXT("ASCovFVector2DFunc_StaticDistanceUnsupported"), RejectedSource, TEXT("unresolved call 'FVector2D::Distance'")), TEXT("FVector2D static Distance should remain an explicit unsupported boundary; use the member method")));
		}

		ASSERT_THAT(IsNotNull(Module, TEXT("FVector2D value parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector2D AcceptVector(FVector2D)"));
			FVector2D Input = FVector2D(5, 10);
			Invoker.AddArgStruct(Input);
			FVector2D Result = FVector2D::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FVector2D value parameter"), Result, FVector2D(10, 20));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float AcceptTwoVectors(FVector2D, FVector2D)"));
			FVector2D A = FVector2D(0, 0);
			FVector2D B = FVector2D(3, 4);
			Invoker.AddArgStruct(A).AddArgStruct(B);
			double Result = Invoker.CallAndReturn<double>(0.0);
			TestRunner->TestTrue(TEXT("two FVector2D value parameters"), FMath::IsNearlyEqual(Result, 5.0, 0.001));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &in (const reference).
	// -------------------------------------------------------------------------
	void FunctionParametersIn()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float AcceptVectorIn(FVector2D&in v)
		{
			return v.Size();
		}
		)AS");
		asIScriptModule* Module = CompileVector2DModule(Runtime, TEXT("ASCovFVector2DFunc_ParamIn"), Source);
		{
			const FString RejectedSource = TEXT(R"AS(
				float TryVectorLength(FVector2D&in v)
				{
					return v.Length();
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVector2DFunctionRejection(TEXT("ASCovFVector2DFunc_ParamInLengthUnsupported"), RejectedSource, TEXT("unresolved-member-call:Length")), TEXT("FVector2D.Length() should remain an explicit unsupported boundary; use Size()")));
		}

		ASSERT_THAT(IsNotNull(Module, TEXT("FVector2D &in parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float AcceptVectorIn(FVector2D&in)"));
			FVector2D Input = FVector2D(3, 4);
			Invoker.AddArgRef(Input);
			double Result = Invoker.CallAndReturn<double>(0.0);
			TestRunner->TestTrue(TEXT("FVector2D &in parameter"), FMath::IsNearlyEqual(Result, 5.0, 0.001));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &out (output parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersOut()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		void WriteVector(FVector2D&out v)
		{
			v = FVector2D(100, 200);
		}

		void WriteMultipleVectors(FVector2D&out a, FVector2D&out b)
		{
			a = FVector2D(1, 0);
			b = FVector2D(0, 1);
		}
		)AS");
		asIScriptModule* Module = CompileVector2DModule(Runtime, TEXT("ASCovFVector2DFunc_ParamOut"), Source);
		ASSERT_THAT(IsNotNull(Module, TEXT("FVector2D &out parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteVector(FVector2D&out)"));
			FVector2D OutValue = FVector2D::ZeroVector;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestEqual(TEXT("FVector2D &out parameter"), OutValue, FVector2D(100, 200));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteMultipleVectors(FVector2D&out, FVector2D&out)"));
			FVector2D OutA = FVector2D::ZeroVector, OutB = FVector2D::ZeroVector;
			Invoker.AddArgRef(OutA).AddArgRef(OutB);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestEqual(TEXT("multiple &out parameter A"), OutA, FVector2D(1, 0));
			TestRunner->TestEqual(TEXT("multiple &out parameter B"), OutB, FVector2D(0, 1));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &inout (read-write parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersInOut()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		void ScaleVector(FVector2D&inout v, float scale)
		{
			v = v * scale;
		}
		)AS");
		asIScriptModule* Module = CompileVector2DModule(Runtime, TEXT("ASCovFVector2DFunc_ParamInOut"), Source);
		ASSERT_THAT(IsNotNull(Module, TEXT("FVector2D &inout parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void ScaleVector(FVector2D&inout, float)"));
			FVector2D Value = FVector2D(10, 20);
			Invoker.AddArgRef(Value).AddArg(3.0);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("FVector2D &inout scale should execute")));
			ASSERT_THAT(IsTrue(Value.Equals(FVector2D(30, 60), 0.001), TEXT("FVector2D &inout parameter should scale vector")));
		}
	}

	// -------------------------------------------------------------------------
	// Function return values.
	// -------------------------------------------------------------------------
	void FunctionReturnValues()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector2D ReturnZeroVector()
		{
			return FVector2D::ZeroVector;
		}

		FVector2D ReturnCustomVector()
		{
			return FVector2D(50, 75);
		}

		FVector2D ReturnComputedVector()
		{
			FVector2D a = FVector2D(10, 20);
			FVector2D b = FVector2D(5, 10);
			return a + b;
		}
		)AS");
		asIScriptModule* Module = CompileVector2DModule(Runtime, TEXT("ASCovFVector2DFunc_Return"), Source);
		ASSERT_THAT(IsNotNull(Module, TEXT("FVector2D return value module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector2D ReturnZeroVector()"));
			FVector2D Result = FVector2D::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FVector2D return ZeroVector"), Result, FVector2D::ZeroVector);
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector2D ReturnCustomVector()"));
			FVector2D Result = FVector2D::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FVector2D return custom"), Result, FVector2D(50, 75));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector2D ReturnComputedVector()"));
			FVector2D Result = FVector2D::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FVector2D return computed"), Result, FVector2D(15, 30));
		}
	}

	// -------------------------------------------------------------------------
	// Function default parameters.
	// -------------------------------------------------------------------------
	void FunctionDefaultParameters()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector2D AddWithDefault(FVector2D a, FVector2D b = FVector2D::UnitVector)
		{
			return a + b;
		}

		FVector2D AddUsingDefault(FVector2D a)
		{
			return AddWithDefault(a);
		}
		)AS");
		asIScriptModule* Module = CompileVector2DModule(Runtime, TEXT("ASCovFVector2DFunc_Default"), Source);
		ASSERT_THAT(IsNotNull(Module, TEXT("FVector2D default parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		// Call with all arguments
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector2D AddWithDefault(FVector2D, FVector2D)"));
			FVector2D Arg1 = FVector2D(10, 20);
			FVector2D Arg2 = FVector2D(5, 10);
			Invoker.AddArgStruct(Arg1).AddArgStruct(Arg2);
			FVector2D Result = FVector2D::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("default parameter when explicitly provided"), Result, FVector2D(15, 30));
		}

		// Call with default (omit second argument)
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector2D AddUsingDefault(FVector2D)"));
			FVector2D Arg1 = FVector2D(10, 20);
			Invoker.AddArgStruct(Arg1);
			FVector2D Result = FVector2D::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("default parameter used through script call"), Result, FVector2D(11, 21));
		}
	}

	// -------------------------------------------------------------------------
	// UFUNCTION parameter and return values.
	// -------------------------------------------------------------------------
	void UFunctionParametersAndReturn()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVector2DFunctionActor : AActor
			{
				UFUNCTION()
				FVector2D AddVectors(FVector2D a, FVector2D b)
				{
					return a + b;
				}

				UFUNCTION()
				float VectorLength(FVector2D v)
				{
					return v.Size();
				}

				UFUNCTION()
				void WriteOut(FVector2D&out result)
				{
					result = FVector2D(99, 88);
				}
			}
			)AS");
		UClass* ScriptClass = CompileVector2DModule(Runtime, TEXT("ASCoverageFVector2DFunctionUFUNCTION"), Source)
			? Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageFVector2DFunctionActor")) : nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector2D-function UFUNCTION actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector2D-function UFUNCTION actor should spawn")));
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(Owner));
		if (!Owner || !Actor) return;
		{
			FAngelscriptEngineScope Scope(*Owner, Actor);
			if (!Actor->HasActorBegunPlay()) Actor->DispatchBeginPlay();
		}
		ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));

		// UFUNCTION with FVector2D parameters and return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AddVectors"));
			Invoker.AddParam(FVector2D(10, 20));
			Invoker.AddParam(FVector2D(5, 10));
			const FVector2D Result = Invoker.CallAndReturn<FVector2D>(FVector2D::ZeroVector);
			TestRunner->TestEqual(TEXT("UFUNCTION FVector2D parameters and return"), Result, FVector2D(15, 30));
		}

		// UFUNCTION with FVector2D parameter and float return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("VectorLength"));
			Invoker.AddParam(FVector2D(3, 4));
			const double Result = Invoker.CallAndReturn<double>();
			TestRunner->TestTrue(TEXT("UFUNCTION FVector2D to float"), FMath::IsNearlyEqual(Result, 5.0, 0.001));
		}

		// UFUNCTION with &out parameter
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteOut"));
			FVector2D OutValue = FVector2D::ZeroVector;
			Invoker.AddParam(FVector2D::ZeroVector);
			ASSERT_THAT(IsTrue(Invoker.Call()));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, OutValue)));
			TestRunner->TestEqual(TEXT("UFUNCTION FVector2D &out parameter"), OutValue, FVector2D(99, 88));
		}
	}
};

TEST_CASE("AngelscriptBind.Game.Vector2DFunctionCoverage.FunctionParametersValue", "[Game][Vector2DFunctionCoverage]")
{
	FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersValue();
}
TEST_CASE("AngelscriptBind.Game.Vector2DFunctionCoverage.FunctionParametersIn", "[Game][Vector2DFunctionCoverage]")
{
	FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersIn();
}
TEST_CASE("AngelscriptBind.Game.Vector2DFunctionCoverage.FunctionParametersOut", "[Game][Vector2DFunctionCoverage]")
{
	FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersOut();
}
TEST_CASE("AngelscriptBind.Game.Vector2DFunctionCoverage.FunctionParametersInOut", "[Game][Vector2DFunctionCoverage]")
{
	FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersInOut();
}
TEST_CASE("AngelscriptBind.Game.Vector2DFunctionCoverage.FunctionReturnValues", "[Game][Vector2DFunctionCoverage]")
{
	FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionReturnValues();
}
TEST_CASE("AngelscriptBind.Game.Vector2DFunctionCoverage.FunctionDefaultParameters", "[Game][Vector2DFunctionCoverage]")
{
	FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionDefaultParameters();
}
TEST_CASE("AngelscriptBind.Game.Vector2DFunctionCoverage.UFunctionParametersAndReturn", "[Game][Vector2DFunctionCoverage]")
{
	FBindFixture_RuntimeVector2DFunctionCoverageTests_Vector2DFunctionCoverage_0 FixtureInstance;
	FixtureInstance.UFunctionParametersAndReturn();
}


#endif
