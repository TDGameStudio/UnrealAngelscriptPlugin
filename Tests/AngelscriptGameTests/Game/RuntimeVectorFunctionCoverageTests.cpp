#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;

struct FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using VectorFunctionCoverage = FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0;

	static asIScriptModule* CompileVectorModule(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		if (!Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)) return nullptr;
		return Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
	}

	bool ExpectVectorFunctionRejection(const TCHAR* Name, const FString& Source, const TCHAR* Reason)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation);
		TestRunner->AddInfo(FString::Printf(TEXT("OriginalVectorBoundary %s Compiled=%d"), Name, bCompiled));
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
		FVector AcceptVector(FVector v)
		{
			return v * 2.0;
		}

		float AcceptTwoVectors(FVector a, FVector b)
		{
			return a.Distance(b);
		}
		)AS");
		asIScriptModule* Module = CompileVectorModule(Runtime, TEXT("ASCovFVectorFunc_ParamValue"), Source);
		{
			const FString RejectedSource = TEXT(R"AS(
				float TryStaticDistance(FVector A, FVector B)
				{
					return FVector::Distance(A, B);
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVectorFunctionRejection(TEXT("ASCovFVectorFunc_StaticDistanceUnsupported"), RejectedSource, TEXT("unresolved call 'FVector::Distance'")), TEXT("FVector static Distance should remain an explicit unsupported boundary; use the member method")));
		}

		ASSERT_THAT(IsNotNull(Module, TEXT("FVector value parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector AcceptVector(FVector)"));
			FVector Input = FVector(1, 2, 3);
			Invoker.AddArgStruct(Input);
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FVector value parameter"), Result, FVector(2, 4, 6));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float AcceptTwoVectors(FVector, FVector)"));
			FVector A = FVector(0, 0, 0);
			FVector B = FVector(3, 4, 0);
			Invoker.AddArgStruct(A).AddArgStruct(B);
			double Result = Invoker.CallAndReturn<double>(0.0);
			TestRunner->TestTrue(TEXT("two FVector value parameters"), FMath::IsNearlyEqual(Result, 5.0, 0.001));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &in (const reference).
	// -------------------------------------------------------------------------
	void FunctionParametersIn()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float AcceptVectorIn(FVector&in v)
		{
			return v.Size();
		}
		)AS");
		asIScriptModule* Module = CompileVectorModule(Runtime, TEXT("ASCovFVectorFunc_ParamIn"), Source);
		{
			const FString RejectedSource = TEXT(R"AS(
				float TryVectorLength(FVector&in v)
				{
					return v.Length();
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVectorFunctionRejection(TEXT("ASCovFVectorFunc_ParamInLengthUnsupported"), RejectedSource, TEXT("unresolved-member-call:Length")), TEXT("FVector.Length() should remain an explicit unsupported boundary; use Size()")));
		}

		ASSERT_THAT(IsNotNull(Module, TEXT("FVector &in parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float AcceptVectorIn(FVector&in)"));
			FVector Input = FVector(3, 4, 0);
			Invoker.AddArgRef(Input);
			double Result = Invoker.CallAndReturn<double>(0.0);
			TestRunner->TestTrue(TEXT("FVector &in parameter"), FMath::IsNearlyEqual(Result, 5.0, 0.001));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &out (output parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersOut()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		void WriteVector(FVector&out v)
		{
			v = FVector(10, 20, 30);
		}

		void WriteMultipleVectors(FVector&out a, FVector&out b)
		{
			a = FVector::ForwardVector;
			b = FVector::UpVector;
		}
		)AS");
		asIScriptModule* Module = CompileVectorModule(Runtime, TEXT("ASCovFVectorFunc_ParamOut"), Source);
		ASSERT_THAT(IsNotNull(Module, TEXT("FVector &out parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteVector(FVector&out)"));
			FVector OutValue = FVector::ZeroVector;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestEqual(TEXT("FVector &out parameter"), OutValue, FVector(10, 20, 30));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteMultipleVectors(FVector&out, FVector&out)"));
			FVector OutA = FVector::ZeroVector, OutB = FVector::ZeroVector;
			Invoker.AddArgRef(OutA).AddArgRef(OutB);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestEqual(TEXT("multiple &out parameter A"), OutA, FVector::ForwardVector);
			TestRunner->TestEqual(TEXT("multiple &out parameter B"), OutB, FVector::UpVector);
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &inout (read-write parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersInOut()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		void ScaleVector(FVector&inout v, float scale)
		{
			v = v * scale;
		}
		)AS");
		asIScriptModule* Module = CompileVectorModule(Runtime, TEXT("ASCovFVectorFunc_ParamInOut"), Source);
		ASSERT_THAT(IsNotNull(Module, TEXT("FVector &inout parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void ScaleVector(FVector&inout, float)"));
			FVector Value = FVector(1, 2, 3);
			Invoker.AddArgRef(Value).AddArg(2.0);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("FVector &inout scale should execute")));
			ASSERT_THAT(IsTrue(Value.Equals(FVector(2, 4, 6), 0.001), TEXT("FVector &inout parameter should scale vector")));
		}
	}

	// -------------------------------------------------------------------------
	// Function return values.
	// -------------------------------------------------------------------------
	void FunctionReturnValues()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector ReturnForwardVector()
		{
			return FVector::ForwardVector;
		}

		FVector ReturnCustomVector()
		{
			return FVector(5, 10, 15);
		}

		FVector ReturnComputedVector()
		{
			FVector a = FVector(1, 2, 3);
			FVector b = FVector(4, 5, 6);
			return a + b;
		}
		)AS");
		asIScriptModule* Module = CompileVectorModule(Runtime, TEXT("ASCovFVectorFunc_Return"), Source);
		ASSERT_THAT(IsNotNull(Module, TEXT("FVector return value module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector ReturnForwardVector()"));
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FVector return ForwardVector"), Result, FVector::ForwardVector);
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector ReturnCustomVector()"));
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FVector return custom"), Result, FVector(5, 10, 15));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector ReturnComputedVector()"));
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("FVector return computed"), Result, FVector(5, 7, 9));
		}
	}

	// -------------------------------------------------------------------------
	// Function default parameters.
	// -------------------------------------------------------------------------
	void FunctionDefaultParameters()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector AddWithDefault(FVector a, FVector b = FVector::OneVector)
		{
			return a + b;
		}

		FVector AddUsingDefault(FVector a)
		{
			return AddWithDefault(a);
		}
		)AS");
		asIScriptModule* Module = CompileVectorModule(Runtime, TEXT("ASCovFVectorFunc_Default"), Source);
		ASSERT_THAT(IsNotNull(Module, TEXT("FVector default parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		// Call with all arguments
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector AddWithDefault(FVector, FVector)"));
			FVector Arg1 = FVector(1, 2, 3);
			FVector Arg2 = FVector(4, 5, 6);
			Invoker.AddArgStruct(Arg1).AddArgStruct(Arg2);
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("default parameter when explicitly provided"), Result, FVector(5, 7, 9));
		}

		// Call with default (omit second argument)
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector AddUsingDefault(FVector)"));
			FVector Arg1 = FVector(1, 2, 3);
			Invoker.AddArgStruct(Arg1);
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("default parameter used through script call"), Result, FVector(2, 3, 4));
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
			class ACoverageFVectorFunctionActor : AActor
			{
				UFUNCTION()
				FVector AddVectors(FVector a, FVector b)
				{
					return a + b;
				}

				UFUNCTION()
				float VectorLength(FVector v)
				{
					return v.Size();
				}

				UFUNCTION()
				void WriteOut(FVector&out result)
				{
					result = FVector::UpVector;
				}
			}
			)AS");
		UClass* ScriptClass = CompileVectorModule(Runtime, TEXT("ASCoverageFVectorFunctionUFUNCTION"), Source)
			? Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageFVectorFunctionActor")) : nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector-function UFUNCTION actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector-function UFUNCTION actor should spawn")));
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(Owner));
		if (!Owner || !Actor) return;
		{
			FAngelscriptEngineScope Scope(*Owner, Actor);
			if (!Actor->HasActorBegunPlay()) Actor->DispatchBeginPlay();
		}
		ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));

		// UFUNCTION with FVector parameters and return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AddVectors"));
			Invoker.AddParam(FVector(1, 2, 3));
			Invoker.AddParam(FVector(4, 5, 6));
			const FVector Result = Invoker.CallAndReturn<FVector>(FVector::ZeroVector);
			TestRunner->TestEqual(TEXT("UFUNCTION FVector parameters and return"), Result, FVector(5, 7, 9));
		}

		// UFUNCTION with FVector parameter and float return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("VectorLength"));
			Invoker.AddParam(FVector(3, 4, 0));
			const double Result = Invoker.CallAndReturn<double>();
			TestRunner->TestTrue(TEXT("UFUNCTION FVector to float"), FMath::IsNearlyEqual(Result, 5.0, 0.001));
		}

		// UFUNCTION with &out parameter
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteOut"));
			FVector OutValue = FVector::ZeroVector;
			Invoker.AddParam(FVector::ZeroVector);
			ASSERT_THAT(IsTrue(Invoker.Call()));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, OutValue)));
			TestRunner->TestEqual(TEXT("UFUNCTION FVector &out parameter"), OutValue, FVector::UpVector);
		}
	}
};

TEST_CASE("AngelscriptBind.Game.VectorFunctionCoverage.FunctionParametersValue", "[Game][VectorFunctionCoverage]")
{
	FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersValue();
}
TEST_CASE("AngelscriptBind.Game.VectorFunctionCoverage.FunctionParametersIn", "[Game][VectorFunctionCoverage]")
{
	FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersIn();
}
TEST_CASE("AngelscriptBind.Game.VectorFunctionCoverage.FunctionParametersOut", "[Game][VectorFunctionCoverage]")
{
	FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersOut();
}
TEST_CASE("AngelscriptBind.Game.VectorFunctionCoverage.FunctionParametersInOut", "[Game][VectorFunctionCoverage]")
{
	FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersInOut();
}
TEST_CASE("AngelscriptBind.Game.VectorFunctionCoverage.FunctionReturnValues", "[Game][VectorFunctionCoverage]")
{
	FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionReturnValues();
}
TEST_CASE("AngelscriptBind.Game.VectorFunctionCoverage.FunctionDefaultParameters", "[Game][VectorFunctionCoverage]")
{
	FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionDefaultParameters();
}
TEST_CASE("AngelscriptBind.Game.VectorFunctionCoverage.UFunctionParametersAndReturn", "[Game][VectorFunctionCoverage]")
{
	FBindFixture_RuntimeVectorFunctionCoverageTests_VectorFunctionCoverage_0 FixtureInstance;
	FixtureInstance.UFunctionParametersAndReturn();
}


#endif
