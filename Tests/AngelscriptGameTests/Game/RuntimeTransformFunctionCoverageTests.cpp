#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using TransformFunctionCoverage = FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0;

	static asIScriptModule* CompileTransformModule(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		return Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)
			? Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name)) : nullptr;
	}

	static UClass* CompileTransformClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Class)
	{
		FCompileObservation Observation;
		const FName Name(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(Name, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Class) : nullptr;
	}

	static bool DispatchTransformBeginPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Resolve the actor Runtime"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	template<typename T>
	static bool GetStructByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, T& Out)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Struct = FindTypedBoundProperty<T>(Field);
		if (!Test.TestNotNull(Path, Struct)) return false;
		Struct->CopyCompleteValue(&Out, Value);
		return true;
	}

	void FunctionParametersValue()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FTransform AcceptTransform(FTransform t)
		{
			FTransform Modified = t;
			Modified.AddToTranslation(FVector(100, 0, 0));
			return Modified;
		}

		FVector AcceptTwoTransforms(FTransform a, FTransform b)
		{
			FVector PosA = a.TransformPosition(FVector::ZeroVector);
			FVector PosB = b.TransformPosition(FVector::ZeroVector);
			return PosB - PosA;
		}
		)AS");
		asIScriptModule* Module = CompileTransformModule(GlobalRuntime, TEXT("ASCovFTransformFunc_ParamValue"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FTransform source publishes a module")));
		if (!Module) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FTransform value parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FTransform AcceptTransform(FTransform)"));
			FTransform Input(FVector(10, 20, 30));
			Invoker.AddArgStruct(Input);
			FTransform Result = FTransform::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FTransform value parameter"), Result.GetLocation().Equals(FVector(110, 20, 30), 0.01));
			ASSERT_THAT(IsTrue(Input.Equals(FTransform(FVector(10, 20, 30)), 0.01), TEXT("By-value mutation preserves the caller transform")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector AcceptTwoTransforms(FTransform, FTransform)"));
			FTransform A(FVector(100, 0, 0));
			FTransform B(FVector(400, 0, 0));
			Invoker.AddArgStruct(A).AddArgStruct(B);
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("two FTransform value parameters"), Result.Equals(FVector(300, 0, 0), 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &in (const reference).
	// -------------------------------------------------------------------------
	void FunctionParametersIn()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FVector AcceptTransformIn(FTransform&in t)
		{
			return t.GetLocation();
		}
		)AS");
		asIScriptModule* Module = CompileTransformModule(GlobalRuntime, TEXT("ASCovFTransformFunc_ParamIn"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FTransform source publishes a module")));
		if (!Module) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FTransform &in parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector AcceptTransformIn(FTransform&in)"));
			FTransform Input(FVector(50, 100, 150));
			Invoker.AddArgRef(Input);
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FTransform &in parameter"), Result.Equals(FVector(50, 100, 150), 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &out (output parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersOut()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		void WriteTransform(FTransform&out t)
		{
			t = FTransform(FVector(100, 200, 300));
		}

		void WriteMultipleTransforms(FTransform&out a, FTransform&out b)
		{
			a = FTransform(FVector(10, 0, 0));
			b = FTransform(FVector(0, 20, 0));
		}
		)AS");
		asIScriptModule* Module = CompileTransformModule(GlobalRuntime, TEXT("ASCovFTransformFunc_ParamOut"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FTransform source publishes a module")));
		if (!Module) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FTransform &out parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteTransform(FTransform&out)"));
			FTransform OutValue = FTransform::Identity;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestTrue(TEXT("FTransform &out parameter"), OutValue.GetLocation().Equals(FVector(100, 200, 300), 0.01));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteMultipleTransforms(FTransform&out, FTransform&out)"));
			FTransform OutA = FTransform::Identity, OutB = FTransform::Identity;
			Invoker.AddArgRef(OutA).AddArgRef(OutB);
			ASSERT_THAT(IsTrue(Invoker.Execute()));
			TestRunner->TestTrue(TEXT("multiple &out parameter A"), OutA.GetLocation().Equals(FVector(10, 0, 0), 0.01));
			TestRunner->TestTrue(TEXT("multiple &out parameter B"), OutB.GetLocation().Equals(FVector(0, 20, 0), 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &inout (read-write parameter).
	// -------------------------------------------------------------------------
	void FunctionParametersInOut()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		void AssignScaleTransform(FTransform&inout t)
		{
			t = FTransform(t.GetRotation(), t.GetLocation(), FVector(2, 2, 2));
		}

		void AssignTranslateTransform(FTransform&inout t, FVector offset)
		{
			t = FTransform(t.GetRotation(), t.GetLocation() + offset, t.GetScale3D());
		}

		void MutateScaleTransform(FTransform&inout t)
		{
			t.SetScale3D(FVector(2, 2, 2));
		}
		)AS");
		asIScriptModule* Module = CompileTransformModule(GlobalRuntime, TEXT("ASCovFTransformFunc_ParamInOut"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FTransform source publishes a module")));
		if (!Module) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FTransform &inout parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void AssignScaleTransform(FTransform&inout)"));
			FTransform Value(FQuat::Identity, FVector::ZeroVector, FVector(1, 1, 1));
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("FTransform assignment &inout scale should execute")));
			ASSERT_THAT(IsTrue(Value.GetScale3D().Equals(FVector(2, 2, 2), 0.01), TEXT("FTransform &inout assignment should scale caller value")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void AssignTranslateTransform(FTransform&inout, FVector)"));
			FTransform Value(FVector(10, 20, 30));
			FVector Offset(5, 10, 15);
			Invoker.AddArgRef(Value).AddArgStruct(Offset);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("FTransform assignment &inout translation should execute")));
			ASSERT_THAT(IsTrue(Value.GetLocation().Equals(FVector(15, 30, 45), 0.01), TEXT("FTransform &inout assignment should translate caller value")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("void MutateScaleTransform(FTransform&inout)"));
			FTransform Value(FQuat::Identity, FVector::ZeroVector, FVector(1, 1, 1));
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("FTransform mutator &inout scale should execute")));
			ASSERT_THAT(IsTrue(Value.GetScale3D().Equals(FVector(2, 2, 2), 0.01), TEXT("FTransform &inout mutator should scale caller value")));
		}
	}

	// -------------------------------------------------------------------------
	// Function return values.
	// -------------------------------------------------------------------------
	void FunctionReturnValues()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FTransform ReturnIdentity()
		{
			return FTransform::Identity;
		}

		FTransform ReturnCustomTransform()
		{
			return FTransform(FVector(50, 100, 150));
		}

		FTransform ReturnComputedTransform()
		{
			FTransform A = FTransform(FVector(100, 0, 0));
			FTransform B = FTransform(FVector(0, 100, 0));
			return A * B;
		}

		FTransform ReturnInverse()
		{
			FTransform T = FTransform(FVector(10, 20, 30));
			return T.Inverse();
		}
		)AS");
		asIScriptModule* Module = CompileTransformModule(GlobalRuntime, TEXT("ASCovFTransformFunc_Return"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FTransform source publishes a module")));
		if (!Module) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FTransform return value module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FTransform ReturnIdentity()"));
			FTransform Result = FTransform::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FTransform return Identity"), Result.Equals(FTransform::Identity, 0.01));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FTransform ReturnCustomTransform()"));
			FTransform Result = FTransform::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("FTransform return custom"), Result.GetLocation().Equals(FVector(50, 100, 150), 0.01));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FTransform ReturnComputedTransform()"));
			FTransform Result = FTransform::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FTransform A(FVector(100, 0, 0));
			FTransform B(FVector(0, 100, 0));
			FTransform Expected = A * B;
			TestRunner->TestTrue(TEXT("FTransform return computed"), Result.Equals(Expected, 0.01));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FTransform ReturnInverse()"));
			FTransform Result = FTransform::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FTransform T(FVector(10, 20, 30));
			FTransform Expected = T.Inverse();
			TestRunner->TestTrue(TEXT("FTransform return inverse"), Result.Equals(Expected, 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// Function default parameters.
	// -------------------------------------------------------------------------
	void FunctionDefaultParameters()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		FTransform ComposeWithDefault(FTransform a, FTransform b = FTransform::Identity)
		{
			return a * b;
		}

		FTransform ComposeUsingDefault(FTransform a)
		{
			return ComposeWithDefault(a);
		}
		)AS");
		asIScriptModule* Module = CompileTransformModule(GlobalRuntime, TEXT("ASCovFTransformFunc_Default"), GlobalSource);
		ASSERT_THAT(IsNotNull(Module, TEXT("The original FTransform source publishes a module")));
		if (!Module) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FTransform default parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		// Call with all arguments
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FTransform ComposeWithDefault(FTransform, FTransform)"));
			FTransform Arg1(FVector(100, 0, 0));
			FTransform Arg2(FVector(0, 100, 0));
			Invoker.AddArgStruct(Arg1).AddArgStruct(Arg2);
			FTransform Result = FTransform::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FTransform Expected = Arg1 * Arg2;
			TestRunner->TestTrue(TEXT("default parameter when explicitly provided"), Result.Equals(Expected, 0.01));
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FTransform ComposeUsingDefault(FTransform)"));
			FTransform Arg1(FVector(100, 200, 300));
			Invoker.AddArgStruct(Arg1);
			FTransform Result = FTransform::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FTransform Expected = Arg1 * FTransform::Identity;
			TestRunner->TestTrue(TEXT("default parameter used through script call"), Result.Equals(Expected, 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// UFUNCTION parameter and return values.
	// -------------------------------------------------------------------------
	void UFunctionParametersAndReturn()
	{
		FRuntimeLiteralFixture ActorRuntime(*TestRunner);
		const FString ActorSource = TEXT(R"AS(
			UCLASS()
			class ACoverageFTransformFunctionActor : AActor
			{
				UFUNCTION()
				FTransform ComposeTransforms(FTransform a, FTransform b)
				{
					return a * b;
				}

				UFUNCTION()
				FVector GetTransformLocation(FTransform t)
				{
					return t.GetLocation();
				}

				UFUNCTION()
				void WriteTransformOut(FTransform&out result)
				{
					result = FTransform(FVector(10, 20, 30));
				}

				UFUNCTION()
				FVector TransformPoint(FTransform t, FVector point)
				{
					return t.TransformPosition(point);
				}
			}
			)AS");
		UClass* ScriptClass = CompileTransformClass(ActorRuntime, TEXT("ASCoverageFTransformFunctionUFUNCTION.as"), ActorSource, TEXT("ACoverageFTransformFunctionActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FTransform-function UFUNCTION actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FTransform-function UFUNCTION actor should spawn")));
		ASSERT_THAT(IsTrue(DispatchTransformBeginPlay(ActorRuntime, *Actor)));

		// UFUNCTION with FTransform parameters and return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("ComposeTransforms"));
			FTransform T1(FVector(100, 0, 0));
			FTransform T2(FVector(0, 100, 0));
			Invoker.AddParam(T1);
			Invoker.AddParam(T2);
			const FTransform Result = Invoker.CallAndReturn<FTransform>(FTransform::Identity);
			FTransform Expected = T1 * T2;
			TestRunner->TestTrue(TEXT("UFUNCTION FTransform parameters and return"), Result.Equals(Expected, 0.01));
		}

		// UFUNCTION with FTransform parameter and FVector return
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("GetTransformLocation"));
			FTransform T(FVector(50, 100, 150));
			Invoker.AddParam(T);
			const FVector Result = Invoker.CallAndReturn<FVector>(FVector::ZeroVector);
			TestRunner->TestTrue(TEXT("UFUNCTION FTransform to FVector"), Result.Equals(FVector(50, 100, 150), 0.01));
		}

		// UFUNCTION with &out parameter
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteTransformOut"));
			FTransform OutValue = FTransform::Identity;
			Invoker.AddParam(FTransform::Identity);
			ASSERT_THAT(IsTrue(Invoker.Call()));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, OutValue)));
			TestRunner->TestTrue(TEXT("UFUNCTION FTransform &out parameter"), OutValue.GetLocation().Equals(FVector(10, 20, 30), 0.01));
		}

		// UFUNCTION with FTransform and FVector parameters
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("TransformPoint"));
			FTransform T(FVector(100, 0, 0));
			FVector Point(10, 0, 0);
			Invoker.AddParam(T);
			Invoker.AddParam(Point);
			const FVector Result = Invoker.CallAndReturn<FVector>(FVector::ZeroVector);
			FVector Expected = T.TransformPosition(Point);
			TestRunner->TestTrue(TEXT("UFUNCTION FTransform and FVector"), Result.Equals(Expected, 0.01));
		}
	}

	void FunctionConstArrayAndStoredMemberRoundTrip()
	{
		FRuntimeLiteralFixture GlobalRuntime(*TestRunner);
		const FString GlobalSource = TEXT(R"AS(
		TArray<FTransform> MakeTransformArray()
		{
			TArray<FTransform> Values;
			Values.Add(FTransform::Identity);
			Values.Add(FTransform(FVector(10, 20, 30)));
			Values.Add(FTransform(FQuat::Identity, FVector(1, 2, 3), FVector(2, 3, 4)));
			return Values;
		}

		FTransform CombineTransformArray(const TArray<FTransform>&in Values)
		{
			FTransform Result = FTransform::Identity;
			for (int Index = 0; Index < Values.Num(); ++Index)
			{
				Result *= Values[Index];
			}
			return Result;
		}

		int ValidateArrayReturn()
		{
			TArray<FTransform> Values = MakeTransformArray();
			return Values.Num() == 3
				&& Values[0].Equals(FTransform::Identity, 0.001)
				&& Values[1].GetLocation().Equals(FVector(10, 20, 30), 0.001)
				&& Values[2].GetScale3D().Equals(FVector(2, 3, 4), 0.001)
				? 1 : 0;
		}

		int ValidateArrayInput()
		{
			TArray<FTransform> Values;
			Values.Add(FTransform(FVector(1, 0, 0)));
			Values.Add(FTransform(FVector(0, 2, 0)));
			return CombineTransformArray(Values).GetLocation().Equals(FVector(1, 2, 0), 0.001) ? 1 : 0;
		}

		FTransform ReadConstTransform(const FTransform&in Value)
		{
			return Value.Inverse();
		}
		)AS");
		asIScriptModule* Module = CompileTransformModule(GlobalRuntime, TEXT("ASCovFTransformFunc_ArrayGlobal"), GlobalSource);
		if (TestRunner->TestNotNull(TEXT("FTransform array global function module should compile"), Module))
		{
			{
				FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("int ValidateArrayReturn()"));
				ASSERT_THAT(AreEqual(1, Invoker.CallAndReturn<int32>(0), TEXT("TArray<FTransform> return should preserve values inside AS")));
			}
			{
				FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("int ValidateArrayInput()"));
				ASSERT_THAT(AreEqual(1, Invoker.CallAndReturn<int32>(0), TEXT("const TArray<FTransform>&in should pass values inside AS")));
			}
			{
				FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FTransform ReadConstTransform(const FTransform&in)"));
				FTransform Input(FQuat::Identity, FVector(10, 20, 30), FVector(2, 2, 2));
				Invoker.AddArgRef(Input);
				FTransform Result = FTransform::Identity;
				ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("const FTransform&in global function should execute")));
				ASSERT_THAT(IsTrue(Result.Equals(Input.Inverse(), 0.001), TEXT("const FTransform&in global function should read input without mutation")));
				ASSERT_THAT(IsTrue(Input.Equals(FTransform(FQuat::Identity, FVector(10, 20, 30), FVector(2, 2, 2)), 0.001), TEXT("const FTransform&in global function should leave caller value unchanged")));
			}
		}

		FRuntimeLiteralFixture ActorRuntime(*TestRunner);
		const FString ActorSource = TEXT(R"AS(
			UCLASS()
			class ACoverageFTransformFunctionArrayActor : AActor
			{
				UPROPERTY()
				FTransform StoredTransform;

				UPROPERTY()
				TArray<FTransform> StoredTransforms;

				UPROPERTY()
				int LastArrayCount = 0;

				UFUNCTION()
				FTransform StoreAndReturnInverse(FTransform Value)
				{
					StoredTransform = Value;
					return StoredTransform.Inverse();
				}

				UFUNCTION()
				int AcceptTransformArray(const TArray<FTransform>&in Values)
				{
					LastArrayCount = Values.Num();
					StoredTransform = FTransform::Identity;
					for (FTransform Value : Values)
					{
						StoredTransform *= Value;
					}
					return LastArrayCount;
				}

				UFUNCTION()
				TArray<FTransform> MakeTransformArray(FTransform First, FTransform Second)
				{
					TArray<FTransform> Result;
					Result.Add(First);
					Result.Add(Second);
					StoredTransforms = Result;
					return Result;
				}

				UFUNCTION()
				void FillOutTransformArray(TArray<FTransform>&out Result)
				{
					Result.Add(FTransform::Identity);
					Result.Add(FTransform(FQuat::Identity, FVector(30, 60, 90), FVector(2, 2, 2)));
					StoredTransforms = Result;
				}
			}
			)AS");
		UClass* ScriptClass = CompileTransformClass(ActorRuntime, TEXT("ASCoverageFTransformFunctionArrayUFUNCTION.as"), ActorSource, TEXT("ACoverageFTransformFunctionArrayActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FTransform array UFUNCTION actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FTransform array UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DispatchTransformBeginPlay(ActorRuntime, *Actor)));

		{
			const FTransform Input(FQuat::Identity, FVector(10, 20, 30), FVector(2, 2, 2));
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("StoreAndReturnInverse"));
			Invoker.AddParam<FTransform>(Input);
			const FTransform Result = Invoker.CallAndReturn<FTransform>(FTransform::Identity);
			ASSERT_THAT(IsTrue(Result.Equals(Input.Inverse(), 0.001), TEXT("FTransform UFUNCTION return should carry inverse result")));

			FTransform Stored = FTransform::Identity;
			ASSERT_THAT(IsTrue(GetStructByPath<FTransform>(*TestRunner, Actor, TEXT("StoredTransform"), Stored), TEXT("StoredTransform should be readable through reflection")));
			ASSERT_THAT(IsTrue(Stored.Equals(Input, 0.001), TEXT("FTransform UFUNCTION should store value parameter in class member")));
		}
		{
			TArray<FTransform> Values;
			Values.Add(FTransform(FVector(1, 0, 0)));
			Values.Add(FTransform(FVector(0, 2, 0)));

			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AcceptTransformArray"));
			Invoker.AddParam<TArray<FTransform>>(Values);
			const int32 Result = Invoker.CallAndReturn<int32>(INDEX_NONE);
			ASSERT_THAT(AreEqual(2, Result, TEXT("TArray<FTransform> UFUNCTION parameter should report element count")));

			FTransform Stored = FTransform::Identity;
			ASSERT_THAT(IsTrue(GetStructByPath<FTransform>(*TestRunner, Actor, TEXT("StoredTransform"), Stored), TEXT("StoredTransform should be readable after array parameter call")));
			ASSERT_THAT(IsTrue(Stored.Equals(FTransform(FVector(1, 2, 0)), 0.001), TEXT("TArray<FTransform> UFUNCTION parameter should preserve element values")));
		}
		{
			const FTransform First = FTransform::Identity;
			const FTransform Second(FQuat::Identity, FVector(10, 20, 30), FVector(2, 3, 4));
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MakeTransformArray"));
			Invoker.AddParam<FTransform>(First);
			Invoker.AddParam<FTransform>(Second);
			const TArray<FTransform> Result = Invoker.CallAndReturn<TArray<FTransform>>(TArray<FTransform>());
			ASSERT_THAT(AreEqual(2, Result.Num(), TEXT("TArray<FTransform> UFUNCTION return should contain two elements")));
			ASSERT_THAT(IsTrue(Result.IsValidIndex(1), TEXT("TArray<FTransform> UFUNCTION return should expose second element")));
			if (!Result.IsValidIndex(1))
			{
				return;
			}
			ASSERT_THAT(IsTrue(Result[1].Equals(Second, 0.001), TEXT("TArray<FTransform> UFUNCTION return should preserve second transform")));

			int32 StoredCount = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("StoredTransforms"), StoredCount), TEXT("StoredTransforms should expose returned TArray<FTransform> count through reflection")));
			ASSERT_THAT(AreEqual(2, StoredCount, TEXT("StoredTransforms should contain returned elements")));
		}
		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("FillOutTransformArray"));
			Invoker.AddParam<TArray<FTransform>>(TArray<FTransform>());
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("TArray<FTransform>&out UFUNCTION should execute")));

			TArray<FTransform> OutValues;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall<TArray<FTransform>>(0, OutValues), TEXT("TArray<FTransform>&out UFUNCTION should copy output buffer back")));
			ASSERT_THAT(AreEqual(2, OutValues.Num(), TEXT("TArray<FTransform>&out should contain two elements")));
			ASSERT_THAT(IsTrue(OutValues.IsValidIndex(1), TEXT("TArray<FTransform>&out should expose second element")));
			if (!OutValues.IsValidIndex(1))
			{
				return;
			}
			ASSERT_THAT(IsTrue(OutValues[1].Equals(FTransform(FQuat::Identity, FVector(30, 60, 90), FVector(2, 2, 2)), 0.001), TEXT("TArray<FTransform>&out should preserve written transform")));
		}
	}
};

TEST_CASE("AngelscriptBind.Game.TransformFunctionCoverage.FunctionParametersValue", "[Game][TransformFunctionCoverage]")
{
	FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersValue();
}
TEST_CASE("AngelscriptBind.Game.TransformFunctionCoverage.FunctionParametersIn", "[Game][TransformFunctionCoverage]")
{
	FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersIn();
}
TEST_CASE("AngelscriptBind.Game.TransformFunctionCoverage.FunctionParametersOut", "[Game][TransformFunctionCoverage]")
{
	FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersOut();
}
TEST_CASE("AngelscriptBind.Game.TransformFunctionCoverage.FunctionParametersInOut", "[Game][TransformFunctionCoverage]")
{
	FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionParametersInOut();
}
TEST_CASE("AngelscriptBind.Game.TransformFunctionCoverage.FunctionReturnValues", "[Game][TransformFunctionCoverage]")
{
	FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionReturnValues();
}
TEST_CASE("AngelscriptBind.Game.TransformFunctionCoverage.FunctionDefaultParameters", "[Game][TransformFunctionCoverage]")
{
	FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionDefaultParameters();
}
TEST_CASE("AngelscriptBind.Game.TransformFunctionCoverage.UFunctionParametersAndReturn", "[Game][TransformFunctionCoverage]")
{
	FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 FixtureInstance;
	FixtureInstance.UFunctionParametersAndReturn();
}
TEST_CASE("AngelscriptBind.Game.TransformFunctionCoverage.FunctionConstArrayAndStoredMemberRoundTrip", "[Game][TransformFunctionCoverage]")
{
	FBindFixture_RuntimeTransformFunctionCoverageTests_TransformFunctionCoverage_0 FixtureInstance;
	FixtureInstance.FunctionConstArrayAndStoredMemberRoundTrip();
}


#endif
