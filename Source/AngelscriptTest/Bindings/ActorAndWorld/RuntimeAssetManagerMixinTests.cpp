#include "RuntimePreprocessorTestUtils.h"
#include "FunctionLibraries/UAssetManagerMixinLibrary.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptAssetManagerTestHelpers
{
	static constexpr TCHAR ValidReceiverClassName[] = TEXT("UAssetManagerValidScanReceiver");
	static constexpr TCHAR MissingReceiverClassName[] = TEXT("UAssetManagerMissingScanReceiver");
	static constexpr TCHAR ScriptProbeClassName[] = TEXT("UAssetManagerScriptCallProbe");
	static constexpr TCHAR CallbackCountPropertyName[] = TEXT("CallbackCount");

	bool ReadIntPropertyChecked(
		FAutomationTestBase& Test,
		UObject& Object,
		FName PropertyName,
		const TCHAR* ContextLabel,
		int32& OutValue)
	{
		FNoDiscardAsserter LocalAssert(Test);
		FIntProperty* Property = FindFProperty<FIntProperty>(Object.GetClass(), PropertyName);
		if (!LocalAssert.IsNotNull(
			Property,
			*FString::Printf(TEXT("%s should expose int property '%s'"), ContextLabel, *PropertyName.ToString())))
		{
			return false;
		}

		OutValue = Property->GetPropertyValue_InContainer(&Object);
		return true;
	}

	int32 InvokeProbe(FAutomationTestBase& Test, UObject& Probe, FName Name,
		UAssetManager* AssetManager, UObject* ProbeObject = nullptr)
	{
		UFunction* Function = Probe.FindFunction(Name);
		if (!Test.TestNotNull(*Name.ToString(), Function)) return INDEX_NONE;

		const auto* ManagerProperty = FindFProperty<FObjectPropertyBase>(Function, TEXT("AssetManager"));
		const auto* ReturnProperty = CastField<FIntProperty>(Function->GetReturnProperty());
		const int32 ExpectedParams = ProbeObject ? 3 : 2;
		if (!Test.TestEqual(TEXT("AssetManager probe parameter count"), int32(Function->NumParms), ExpectedParams)
			|| !Test.TestNotNull(TEXT("AssetManager probe receiver parameter"), ManagerProperty)
			|| !Test.TestNotNull(TEXT("AssetManager probe int return property"), ReturnProperty))
		{
			return INDEX_NONE;
		}

		FStructOnScope Parameters(Function);
		uint8* Memory = Parameters.GetStructMemory();
		ManagerProperty->SetObjectPropertyValue_InContainer(Memory, AssetManager);
		if (ProbeObject)
		{
			const auto* ObjectProperty = FindFProperty<FObjectPropertyBase>(Function, TEXT("ProbeObject"));
			if (!Test.TestNotNull(TEXT("AssetManager probe object parameter"), ObjectProperty)) return INDEX_NONE;
			ObjectProperty->SetObjectPropertyValue_InContainer(Memory, ProbeObject);
		}
		Probe.ProcessEvent(Function, Memory);
		return ReturnProperty->GetPropertyValue_InContainer(Memory);
	}
}

using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(AssetManagerMixins, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(NullAndInvalidCallbackGuards)
	{
		using namespace AngelscriptAssetManagerTestHelpers;

		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString ReceiverScript = TEXT(R"AS(
			UCLASS()
			class UAssetManagerValidScanReceiver : UObject
			{
				UPROPERTY()
				int CallbackCount;

				UFUNCTION()
				void OnScanComplete()
				{
					CallbackCount += 1;
				}
			}

			UCLASS()
			class UAssetManagerMissingScanReceiver : UObject
			{
				UPROPERTY()
				int CallbackCount;

				UFUNCTION()
				void DifferentFunction()
				{
					CallbackCount += 1;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			Runtime.Compile(FName(TEXT("ASAssetManagerNullAndInvalidCallbackGuards")), TEXT("ASAssetManagerNullAndInvalidCallbackGuards.as"), ReceiverScript, Observation),
			TEXT("AssetManager guard test should compile the callback receiver module")));

		UClass* ValidReceiverClass = Runtime.CompiledOwner->FindScriptClass(ValidReceiverClassName);
		UClass* MissingReceiverClass = Runtime.CompiledOwner->FindScriptClass(MissingReceiverClassName);
		ASSERT_THAT(IsNotNull(ValidReceiverClass, TEXT("AssetManager guard test should generate the valid callback receiver class")));
		ASSERT_THAT(IsNotNull(MissingReceiverClass, TEXT("AssetManager guard test should generate the missing-callback receiver class")));

		UObject* ValidReceiver = NewObject<UObject>(GetTransientPackage(), ValidReceiverClass);
		UObject* MissingReceiver = NewObject<UObject>(GetTransientPackage(), MissingReceiverClass);
		ASSERT_THAT(IsNotNull(ValidReceiver, TEXT("AssetManager guard test should instantiate the valid callback receiver")));
		ASSERT_THAT(IsNotNull(MissingReceiver, TEXT("AssetManager guard test should instantiate the missing-callback receiver")));

		UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
		ASSERT_THAT(IsNotNull(AssetManager, TEXT("AssetManager guard test should resolve an initialized asset manager")));

		ASSERT_THAT(IsTrue(AssetManager->HasInitialScanCompleted(), TEXT("AssetManager guard test requires the asset manager initial scan to be complete")));

		const FPrimaryAssetId DummyPrimaryAssetId(TEXT("MissingType"), TEXT("MissingName"));
		const FPrimaryAssetType DummyPrimaryAssetType(TEXT("MissingType"));

		FAssetData AssetData;
		TArray<FAssetData> AssetDataList;
		AssetDataList.AddDefaulted();
		TArray<FPrimaryAssetId> PrimaryAssetIdList;
		PrimaryAssetIdList.Add(DummyPrimaryAssetId);
		bool bNullGuardResultsValid = true;
		bNullGuardResultsValid &= this->Assert.IsFalse(
			UAssetManagerMixinLibrary::GetPrimaryAssetData(nullptr, DummyPrimaryAssetId, AssetData),
			TEXT("Null asset manager should fail GetPrimaryAssetData"));
		bNullGuardResultsValid &= this->Assert.IsFalse(
			UAssetManagerMixinLibrary::GetPrimaryAssetDataList(nullptr, DummyPrimaryAssetType, AssetDataList),
			TEXT("Null asset manager should fail GetPrimaryAssetDataList"));
		bNullGuardResultsValid &= this->Assert.IsNull(
			UAssetManagerMixinLibrary::GetPrimaryAssetObject(nullptr, DummyPrimaryAssetId),
			TEXT("Null asset manager should return null from GetPrimaryAssetObject"));
		bNullGuardResultsValid &= this->Assert.IsFalse(
			UAssetManagerMixinLibrary::GetPrimaryAssetIdForObject(nullptr, ValidReceiver).IsValid(),
			TEXT("Null asset manager should return an invalid primary asset id for objects"));
		bNullGuardResultsValid &= this->Assert.IsFalse(
			UAssetManagerMixinLibrary::GetPrimaryAssetIdList(nullptr, DummyPrimaryAssetType, PrimaryAssetIdList),
			TEXT("Null asset manager should fail GetPrimaryAssetIdList"));
		if (!bNullGuardResultsValid)
		{
			return;
		}

		bool bNullOutputStateValid = true;
		bNullOutputStateValid &= this->Assert.IsFalse(AssetData.IsValid(), TEXT("Null asset manager should leave asset data invalid"));
		bNullOutputStateValid &= this->Assert.AreEqual(0, AssetDataList.Num(), TEXT("Null asset manager should clear the asset data list"));
		bNullOutputStateValid &= this->Assert.AreEqual(0, PrimaryAssetIdList.Num(), TEXT("Null asset manager should clear the primary asset id list"));
		if (!bNullOutputStateValid)
		{
			return;
		}

		int32 ValidCallbackCount = INDEX_NONE;
		int32 MissingCallbackCount = INDEX_NONE;
		if (!ReadIntPropertyChecked(*TestRunner, *ValidReceiver, CallbackCountPropertyName, TEXT("Valid asset manager receiver"), ValidCallbackCount)
			|| !ReadIntPropertyChecked(*TestRunner, *MissingReceiver, CallbackCountPropertyName, TEXT("Missing asset manager receiver"), MissingCallbackCount))
		{
			return;
		}

		UAssetManagerMixinLibrary::CallOrRegister_OnCompletedInitialScan(nullptr, ValidReceiver, TEXT("OnScanComplete"));
		UAssetManagerMixinLibrary::CallOrRegister_OnCompletedInitialScan(AssetManager, nullptr, TEXT("OnScanComplete"));
		UAssetManagerMixinLibrary::CallOrRegister_OnCompletedInitialScan(AssetManager, MissingReceiver, TEXT("OnScanComplete"));
		UAssetManagerMixinLibrary::CallOrRegister_OnCompletedInitialScan(AssetManager, ValidReceiver, TEXT("DoesNotExist"));

		if (!ReadIntPropertyChecked(*TestRunner, *ValidReceiver, CallbackCountPropertyName, TEXT("Valid asset manager receiver after invalid callbacks"), ValidCallbackCount)
			|| !ReadIntPropertyChecked(*TestRunner, *MissingReceiver, CallbackCountPropertyName, TEXT("Missing asset manager receiver after invalid callbacks"), MissingCallbackCount))
		{
			return;
		}

		bool bInvalidCallbacksSuppressed = true;
		bInvalidCallbacksSuppressed &= this->Assert.AreEqual(
			0,
			ValidCallbackCount,
			TEXT("Invalid asset manager callback inputs should not trigger the valid receiver"));
		bInvalidCallbacksSuppressed &= this->Assert.AreEqual(
			0,
			MissingCallbackCount,
			TEXT("Invalid asset manager callback inputs should not trigger the missing-callback receiver"));
		if (!bInvalidCallbacksSuppressed)
		{
			return;
		}

		UAssetManagerMixinLibrary::CallOrRegister_OnCompletedInitialScan(AssetManager, ValidReceiver, TEXT("OnScanComplete"));
		if (!ReadIntPropertyChecked(*TestRunner, *ValidReceiver, CallbackCountPropertyName, TEXT("Valid asset manager receiver after baseline callback"), ValidCallbackCount))
		{
			return;
		}

		ASSERT_THAT(AreEqual(1, ValidCallbackCount, TEXT("Valid asset manager callback path should still trigger exactly once")));
	}

	// ====================================================================
	// Section: ScriptMixinCallsFromAngelscript
	// ====================================================================

	TEST_METHOD(ScriptMixinCallsFromAngelscript)
	{
		using namespace AngelscriptAssetManagerTestHelpers;

		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString ProbeScript = TEXT(R"AS(
			UCLASS()
			class UAssetManagerScriptCallProbe : UObject
			{
				UPROPERTY()
				int CallbackCount;

				UFUNCTION()
				void OnInitialScanComplete()
				{
					CallbackCount += 1;
				}

				UFUNCTION()
				int RunGetPrimaryAssetDataProbe(UAssetManager AssetManager)
				{
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetData: begin");

					if (AssetManager == null)
					{
						UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetData: AssetManager is null, result=10");
						return 10;
					}

					FPrimaryAssetId MissingAssetId("ASAssetManagerMissingType:ASAssetManagerMissingName");
					FAssetData AssetData;
					bool bFoundAssetData = AssetManager.GetPrimaryAssetData(MissingAssetId, AssetData);
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetData: found={}", bFoundAssetData);
					return bFoundAssetData ? 30 : 1;
				}

				UFUNCTION()
				int RunGetPrimaryAssetDataListProbe(UAssetManager AssetManager)
				{
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetDataList: begin");

					if (AssetManager == null)
					{
						UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetDataList: AssetManager is null, result=10");
						return 10;
					}

					FPrimaryAssetType MissingAssetType(FName("ASAssetManagerMissingType"));
					TArray<FAssetData> AssetDataList;
					bool bFoundAssetDataList = AssetManager.GetPrimaryAssetDataList(MissingAssetType, AssetDataList);
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetDataList: found={} count={}", bFoundAssetDataList, AssetDataList.Num());
					if (bFoundAssetDataList)
					{
						return 40;
					}
					if (AssetDataList.Num() != 0)
					{
						return 41;
					}
					return 1;
				}

				UFUNCTION()
				int RunGetPrimaryAssetObjectProbe(UAssetManager AssetManager)
				{
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetObject: begin");

					if (AssetManager == null)
					{
						UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetObject: AssetManager is null, result=10");
						return 10;
					}

					FPrimaryAssetId MissingAssetId("ASAssetManagerMissingType:ASAssetManagerMissingName");
					UObject FoundObject = AssetManager.GetPrimaryAssetObject(MissingAssetId);
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetObject: isValid={}", FoundObject != null);
					return FoundObject != null ? 50 : 1;
				}

				UFUNCTION()
				int RunGetPrimaryAssetIdForObjectProbe(UAssetManager AssetManager, UObject ProbeObject)
				{
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdForObject: begin");

					if (AssetManager == null)
					{
						UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdForObject: AssetManager is null, result=10");
						return 10;
					}

					if (ProbeObject == null)
					{
						UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdForObject: ProbeObject is null, result=20");
						return 20;
					}

					FPrimaryAssetId ObjectAssetId = AssetManager.GetPrimaryAssetIdForObject(ProbeObject);
					bool bObjectAssetIdValid = ObjectAssetId.IsValid();
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdForObject: isValid={}", bObjectAssetIdValid);
					return bObjectAssetIdValid ? 60 : 1;
				}

				UFUNCTION()
				int RunGetPrimaryAssetIdListProbe(UAssetManager AssetManager)
				{
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdList: begin");

					if (AssetManager == null)
					{
						UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdList: AssetManager is null, result=10");
						return 10;
					}

					FPrimaryAssetType MissingAssetType(FName("ASAssetManagerMissingType"));
					TArray<FPrimaryAssetId> PrimaryAssetIds;
					bool bFoundPrimaryAssetIds = AssetManager.GetPrimaryAssetIdList(MissingAssetType, PrimaryAssetIds);
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdList: found={} count={}", bFoundPrimaryAssetIds, PrimaryAssetIds.Num());
					if (bFoundPrimaryAssetIds)
					{
						return 70;
					}
					if (PrimaryAssetIds.Num() != 0)
					{
						return 71;
					}
					return 1;
				}

				UFUNCTION()
				int RunInitialScanCallbackProbe(UAssetManager AssetManager)
				{
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.InitialScanCallback: begin");

					if (AssetManager == null)
					{
						UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.InitialScanCallback: AssetManager is null, result=10");
						return 10;
					}

					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.InitialScanCallback: callback count before={}", CallbackCount);
					AssetManager.CallOrRegister_OnCompletedInitialScan(this, FName("OnInitialScanComplete"));
					int Result = CallbackCount == 1 ? 1 : 80;
					UE_LOGFMT(AssetManagerBindings, Log, "ASAssetManagerScriptMixinCalls.InitialScanCallback: callback count after={} result={}", CallbackCount, Result);
					return Result;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			Runtime.Compile(FName(TEXT("ASAssetManagerScriptMixinCalls")), TEXT("ASAssetManagerScriptMixinCalls.as"), ProbeScript, Observation),
			TEXT("AssetManager script mixin test should compile the probe module")));

		UClass* ProbeClass = Runtime.CompiledOwner->FindScriptClass(ScriptProbeClassName);
		ASSERT_THAT(IsNotNull(ProbeClass, TEXT("AssetManager script mixin test should generate the probe class")));

		UObject* Probe = NewObject<UObject>(GetTransientPackage(), ProbeClass);
		ASSERT_THAT(IsNotNull(Probe, TEXT("AssetManager script mixin test should instantiate the probe")));

		UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
		ASSERT_THAT(IsNotNull(AssetManager, TEXT("AssetManager script mixin test should resolve an initialized asset manager")));

		ASSERT_THAT(IsTrue(AssetManager->HasInitialScanCompleted(), TEXT("AssetManager script mixin test requires the asset manager initial scan to be complete")));

		auto InvokeAssetManagerProbe = [this, Probe, AssetManager](FName FunctionName, const TCHAR* AssertionText) -> bool
		{
			return this->Assert.AreEqual(1, InvokeProbe(*TestRunner, *Probe, FunctionName, AssetManager), AssertionText);
		};

		auto InvokeAssetManagerObjectProbe = [this, Probe, AssetManager](FName FunctionName, UObject* ProbeObject, const TCHAR* AssertionText) -> bool
		{
			return this->Assert.AreEqual(1, InvokeProbe(*TestRunner, *Probe, FunctionName, AssetManager, ProbeObject), AssertionText);
		};

		if (!InvokeAssetManagerProbe(TEXT("RunGetPrimaryAssetDataProbe"), TEXT("Angelscript should call UAssetManager.GetPrimaryAssetData mixin"))
			|| !InvokeAssetManagerProbe(TEXT("RunGetPrimaryAssetDataListProbe"), TEXT("Angelscript should call UAssetManager.GetPrimaryAssetDataList mixin"))
			|| !InvokeAssetManagerProbe(TEXT("RunGetPrimaryAssetObjectProbe"), TEXT("Angelscript should call UAssetManager.GetPrimaryAssetObject mixin"))
			|| !InvokeAssetManagerObjectProbe(TEXT("RunGetPrimaryAssetIdForObjectProbe"), Probe, TEXT("Angelscript should call UAssetManager.GetPrimaryAssetIdForObject mixin"))
			|| !InvokeAssetManagerProbe(TEXT("RunGetPrimaryAssetIdListProbe"), TEXT("Angelscript should call UAssetManager.GetPrimaryAssetIdList mixin"))
			|| !InvokeAssetManagerProbe(TEXT("RunInitialScanCallbackProbe"), TEXT("Angelscript should call UAssetManager initial-scan callback mixin")))
		{
			return;
		}
		int32 CallbackCount = INDEX_NONE;
		if (ReadIntPropertyChecked(*TestRunner, *Probe, CallbackCountPropertyName, TEXT("Asset manager script mixin probe"), CallbackCount))
		{
			ASSERT_THAT(AreEqual(1, CallbackCount, TEXT("Angelscript AssetManager callback path should increment the probe once")));
		}
	}
};

#endif
