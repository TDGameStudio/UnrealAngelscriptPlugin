#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructInvocationCoverageTests_UStructInvocationCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructInvocationCoverage = FBindFixture_RuntimeUStructInvocationCoverageTests_UStructInvocationCoverage_0;

	static UClass* CompileStructInvocationActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	using FFunctionInvoker = AngelscriptBoundValueTest::FBoundValueUFunctionInvoker;


	void UStructUFunctionParameterInvocation()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FInvokedStructParam
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageStructUFunctionParamActor : AActor
			{
				UPROPERTY()
				FInvokedStructParam LastValue;

				UPROPERTY()
				FInvokedStructParam LastConstRef;

				UPROPERTY()
				FInvokedStructParam LastOut;

				UPROPERTY()
				FInvokedStructParam LastInout;

				UFUNCTION(BlueprintCallable)
				void AcceptStructValue(FInvokedStructParam Param)
				{
					LastValue.Count = Param.Count + 1;
					LastValue.Label = Param.Label + "_Value";
				}

				UFUNCTION(BlueprintCallable)
				void AcceptStructConstRef(const FInvokedStructParam&in Param)
				{
					LastConstRef.Count = Param.Count + 2;
					LastConstRef.Label = Param.Label + "_Ref";
				}

				UFUNCTION(BlueprintCallable)
				void FillStructOut(FInvokedStructParam&out Param)
				{
					Param.Count = 55;
					Param.Label = "OutValue";
					LastOut = Param;
				}

				UFUNCTION(BlueprintCallable)
				int MutateStructInout(FInvokedStructParam&inout Param)
				{
					Param.Count += 3;
					Param.Label += "_Inout";
					LastInout = Param;
					return Param.Count;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructInvocationActorClass(Runtime, TEXT("ASCoverageUStructUFunctionParameterInvocation.as"), Source, TEXT("ACoverageStructUFunctionParamActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct UFUNCTION parameter actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct UFUNCTION parameter actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FStructProperty* LastValueProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("LastValue"));
		ASSERT_THAT(IsNotNull(LastValueProperty, TEXT("LastValue should reflect the AS struct type")));
		if (LastValueProperty == nullptr || LastValueProperty->Struct == nullptr)
		{
			return;
		}

		FIntProperty* CountProperty = FindFProperty<FIntProperty>(LastValueProperty->Struct, TEXT("Count"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(LastValueProperty->Struct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(CountProperty, TEXT("FInvokedStructParam.Count should reflect")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("FInvokedStructParam.Label should reflect")));
		if (CountProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}

		FFunctionInvoker ValueInvoker(*TestRunner, Actor, TEXT("AcceptStructValue"));
		ASSERT_THAT(IsTrue(ValueInvoker.IsValid(), TEXT("AcceptStructValue should be invokable")));
		if (!ValueInvoker.IsValid())
		{
			return;
		}

		FProperty* ValueParamProperty = nullptr;
		void* ValueParamSlot = nullptr;
		ASSERT_THAT(IsTrue(ValueInvoker.AddParamSlot(ValueParamProperty, ValueParamSlot),
			TEXT("AcceptStructValue should expose a mutable struct parameter slot")));
		FStructProperty* ValueStructParamProperty = CastField<FStructProperty>(ValueParamProperty);
		ASSERT_THAT(IsNotNull(ValueStructParamProperty,
			TEXT("AcceptStructValue parameter should reflect as FStructProperty")));
		if (ValueParamSlot == nullptr || ValueStructParamProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(LastValueProperty->Struct, ValueStructParamProperty->Struct,
			TEXT("AcceptStructValue should use the generated AS struct type")));
		if (ValueStructParamProperty->Struct != LastValueProperty->Struct)
		{
			return;
		}

		CountProperty->SetPropertyValue_InContainer(ValueParamSlot, 10);
		LabelProperty->SetPropertyValue_InContainer(ValueParamSlot, FString(TEXT("Incoming")));
		ASSERT_THAT(IsTrue(ValueInvoker.Call(), TEXT("AcceptStructValue should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastValue.Count"), 11,
			TEXT("Value UFUNCTION struct parameter should cross the runtime call boundary"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastValue.Label"), FString(TEXT("Incoming_Value")),
			TEXT("Value UFUNCTION struct string field should cross the runtime call boundary"))));

		FFunctionInvoker ConstRefInvoker(*TestRunner, Actor, TEXT("AcceptStructConstRef"));
		ASSERT_THAT(IsTrue(ConstRefInvoker.IsValid(), TEXT("AcceptStructConstRef should be invokable")));
		if (!ConstRefInvoker.IsValid())
		{
			return;
		}

		FProperty* ConstRefParamProperty = nullptr;
		void* ConstRefParamSlot = nullptr;
		ASSERT_THAT(IsTrue(ConstRefInvoker.AddParamSlot(ConstRefParamProperty, ConstRefParamSlot),
			TEXT("AcceptStructConstRef should expose a mutable struct parameter slot")));
		FStructProperty* ConstRefStructParamProperty = CastField<FStructProperty>(ConstRefParamProperty);
		ASSERT_THAT(IsNotNull(ConstRefStructParamProperty,
			TEXT("AcceptStructConstRef parameter should reflect as FStructProperty")));
		if (ConstRefParamSlot == nullptr || ConstRefStructParamProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(LastValueProperty->Struct, ConstRefStructParamProperty->Struct,
			TEXT("AcceptStructConstRef should use the generated AS struct type")));
		if (ConstRefStructParamProperty->Struct != LastValueProperty->Struct)
		{
			return;
		}

		CountProperty->SetPropertyValue_InContainer(ConstRefParamSlot, 20);
		LabelProperty->SetPropertyValue_InContainer(ConstRefParamSlot, FString(TEXT("Borrowed")));
		ASSERT_THAT(IsTrue(ConstRefInvoker.Call(), TEXT("AcceptStructConstRef should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastConstRef.Count"), 22,
			TEXT("const ref UFUNCTION struct parameter should cross the runtime call boundary"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastConstRef.Label"), FString(TEXT("Borrowed_Ref")),
			TEXT("const ref UFUNCTION struct string field should cross the runtime call boundary"))));

		FFunctionInvoker OutInvoker(*TestRunner, Actor, TEXT("FillStructOut"));
		ASSERT_THAT(IsTrue(OutInvoker.IsValid(), TEXT("FillStructOut should be invokable")));
		if (!OutInvoker.IsValid())
		{
			return;
		}

		FProperty* OutParamProperty = nullptr;
		void* OutParamSlot = nullptr;
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutParamProperty, OutParamSlot),
			TEXT("FillStructOut should expose a mutable output struct parameter slot")));
		FStructProperty* OutStructParamProperty = CastField<FStructProperty>(OutParamProperty);
		ASSERT_THAT(IsNotNull(OutStructParamProperty,
			TEXT("FillStructOut parameter should reflect as FStructProperty")));
		if (OutParamSlot == nullptr || OutStructParamProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(LastValueProperty->Struct, OutStructParamProperty->Struct,
			TEXT("FillStructOut should use the generated AS struct type")));
		if (OutStructParamProperty->Struct != LastValueProperty->Struct)
		{
			return;
		}
		ASSERT_THAT(IsTrue(OutInvoker.Call(), TEXT("FillStructOut should execute through reflection")));

		ASSERT_THAT(AreEqual(55, CountProperty->GetPropertyValue_InContainer(OutParamSlot),
			TEXT("UFUNCTION &out struct parameter should write back into the caller buffer")));
		ASSERT_THAT(AreEqual(FString(TEXT("OutValue")), LabelProperty->GetPropertyValue_InContainer(OutParamSlot),
			TEXT("UFUNCTION &out struct FString field should write back into the caller buffer")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastOut.Count"), 55,
			TEXT("Out parameter should also update script-side state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastOut.Label"), FString(TEXT("OutValue")),
			TEXT("Out parameter string should also update script-side state"))));

		FFunctionInvoker InoutInvoker(*TestRunner, Actor, TEXT("MutateStructInout"));
		ASSERT_THAT(IsTrue(InoutInvoker.IsValid(), TEXT("MutateStructInout should be invokable")));
		if (!InoutInvoker.IsValid())
		{
			return;
		}

		FProperty* InoutParamProperty = nullptr;
		void* InoutParamSlot = nullptr;
		ASSERT_THAT(IsTrue(InoutInvoker.AddParamSlot(InoutParamProperty, InoutParamSlot),
			TEXT("MutateStructInout should expose a mutable inout struct parameter slot")));
		FStructProperty* InoutStructParamProperty = CastField<FStructProperty>(InoutParamProperty);
		ASSERT_THAT(IsNotNull(InoutStructParamProperty,
			TEXT("MutateStructInout parameter should reflect as FStructProperty")));
		if (InoutParamSlot == nullptr || InoutStructParamProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(LastValueProperty->Struct, InoutStructParamProperty->Struct,
			TEXT("MutateStructInout should use the generated AS struct type")));
		if (InoutStructParamProperty->Struct != LastValueProperty->Struct)
		{
			return;
		}

		CountProperty->SetPropertyValue_InContainer(InoutParamSlot, 70);
		LabelProperty->SetPropertyValue_InContainer(InoutParamSlot, FString(TEXT("Mutable")));
		const int32 InoutReturn = InoutInvoker.CallAndReturn<int32>(0);
		ASSERT_THAT(AreEqual(73, InoutReturn, TEXT("UFUNCTION &inout struct return should see mutated value")));
		ASSERT_THAT(AreEqual(73, CountProperty->GetPropertyValue_InContainer(InoutParamSlot),
			TEXT("UFUNCTION &inout struct parameter should write Count back into the caller buffer")));
		ASSERT_THAT(AreEqual(FString(TEXT("Mutable_Inout")), LabelProperty->GetPropertyValue_InContainer(InoutParamSlot),
			TEXT("UFUNCTION &inout struct parameter should write Label back into the caller buffer")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastInout.Count"), 73,
			TEXT("Inout parameter should update script-side state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastInout.Label"), FString(TEXT("Mutable_Inout")),
			TEXT("Inout parameter string should update script-side state"))));
	}

	void UStructUFunctionReturnInvocation()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FReturnedStructPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;

				UPROPERTY()
				FVector Location;
			}

			UCLASS()
			class ACoverageStructUFunctionReturnActor : AActor
			{
				UPROPERTY()
				FReturnedStructPayload LastReturned;

				UFUNCTION(BlueprintCallable)
				FReturnedStructPayload MakePayload(int BaseValue, const FString& Label)
				{
					FReturnedStructPayload Payload;
					Payload.Count = BaseValue + 7;
					Payload.Label = Label + "_Returned";
					Payload.Location = FVector(BaseValue, BaseValue + 1, BaseValue + 2);
					LastReturned = Payload;
					return Payload;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructInvocationActorClass(Runtime, TEXT("ASCoverageUStructUFunctionReturnInvocation.as"), Source, TEXT("ACoverageStructUFunctionReturnActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct UFUNCTION return actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct UFUNCTION return actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		UFunction* MakePayloadFunction = ScriptClass->FindFunctionByName(TEXT("MakePayload"));
		ASSERT_THAT(IsNotNull(MakePayloadFunction, TEXT("MakePayload should reflect as a UFunction")));
		if (MakePayloadFunction == nullptr)
		{
			return;
		}

		FStructProperty* ReturnProperty = CastField<FStructProperty>(MakePayloadFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ReturnProperty, TEXT("MakePayload return value should reflect as FStructProperty")));
		if (ReturnProperty == nullptr || ReturnProperty->Struct == nullptr)
		{
			return;
		}

		FIntProperty* CountProperty = FindFProperty<FIntProperty>(ReturnProperty->Struct, TEXT("Count"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(ReturnProperty->Struct, TEXT("Label"));
		FStructProperty* LocationProperty = FindFProperty<FStructProperty>(ReturnProperty->Struct, TEXT("Location"));
		ASSERT_THAT(IsNotNull(CountProperty, TEXT("Returned struct should expose Count")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("Returned struct should expose Label")));
		ASSERT_THAT(IsNotNull(LocationProperty, TEXT("Returned struct should expose Location")));
		if (CountProperty == nullptr || LabelProperty == nullptr || LocationProperty == nullptr)
		{
			return;
		}

		FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MakePayload"));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("MakePayload should be invokable through reflection")));
		if (!Invoker.IsValid())
		{
			return;
		}

		Invoker.AddParam<int32>(35);
		Invoker.AddParam<FString>(FString(TEXT("Payload")));
		ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("MakePayload should execute through FFunctionInvoker")));

		void* ReturnAddress = ReturnProperty->ContainerPtrToValuePtr<void>(Invoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnAddress, TEXT("MakePayload return slot should expose struct memory")));
		if (ReturnAddress == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(42, CountProperty->GetPropertyValue_InContainer(ReturnAddress),
			TEXT("Reflected UFUNCTION AS USTRUCT return should preserve int fields")));
		ASSERT_THAT(AreEqual(FString(TEXT("Payload_Returned")), LabelProperty->GetPropertyValue_InContainer(ReturnAddress),
			TEXT("Reflected UFUNCTION AS USTRUCT return should preserve string fields")));
		const FVector& LocationValue = *LocationProperty->ContainerPtrToValuePtr<FVector>(ReturnAddress);
		ASSERT_THAT(IsTrue(LocationValue.Equals(FVector(35, 36, 37), 0.001),
			TEXT("Reflected UFUNCTION AS USTRUCT return should preserve native struct fields")));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastReturned.Count"), 42,
			TEXT("UFUNCTION return path should also update script-side state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastReturned.Label"), FString(TEXT("Payload_Returned")),
			TEXT("UFUNCTION return path string state should round-trip"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructInvocationCoverage.UStructUFunctionParameterInvocation", "[Game][UStructInvocationCoverage]")
{
	FBindFixture_RuntimeUStructInvocationCoverageTests_UStructInvocationCoverage_0 FixtureInstance;
	FixtureInstance.UStructUFunctionParameterInvocation();
}
TEST_CASE("AngelscriptBind.Game.UStructInvocationCoverage.UStructUFunctionReturnInvocation", "[Game][UStructInvocationCoverage]")
{
	FBindFixture_RuntimeUStructInvocationCoverageTests_UStructInvocationCoverage_0 FixtureInstance;
	FixtureInstance.UStructUFunctionReturnInvocation();
}


#endif
