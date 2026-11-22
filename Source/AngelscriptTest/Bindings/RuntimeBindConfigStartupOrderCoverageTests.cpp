#include "CQTest.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Testing/AngelscriptBindExecutionObservation.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(BindConfigStartupOrderCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
    static FAngelscriptBindExecutionSnapshot ObserveStartupBindPass(FAutomationTestBase& Test)
    {
        FAngelscriptBindExecutionObservation::Reset();
        FString Diagnostic;
        if(!Test.TestTrue(TEXT("Current registered callback collection finalizes"),FAngelscriptBind::FinalizeRegisteredBinds(Diagnostic)))return {};
        UE::Angelscript::Private::FAngelscriptBindCollection Collection;
        for(const FAngelscriptBindRecord& Record:FAngelscriptBind::GetRegisteredCollection().GetRecords())
        {
            if(!Test.TestTrue(TEXT("Append actual current startup provider: ")+Diagnostic,Collection.Append(Record,Diagnostic)))return {};
        }
        if(!Test.TestTrue(TEXT("Seal actual startup provider copy: ")+Diagnostic,Collection.Finalize(Diagnostic)))return {};
        if(!Test.TestTrue(TEXT("Execute actual current Host capture: ")+Diagnostic,Collection.ExecuteToHost(Diagnostic)))return {};
        return FAngelscriptBindExecutionObservation::GetLastSnapshot();
    }

public:
	TEST_METHOD(DirectPostReflectionProvidersUseStableLexicalOrder)
	{
		const FAngelscriptBindExecutionSnapshot Snapshot = ObserveStartupBindPass(*TestRunner);
		const TArray<FName> ExpectedProviderOrder = {
			TEXT("AActor.PostReflection"),
			TEXT("FunctionLibraryMixins.PostReflection"),
			TEXT("Subsystems.PostReflection"),
			TEXT("UActorComponent.PostReflection"),
		};

		TArray<int32> ExecutionIndices;
		ExecutionIndices.Reserve(ExpectedProviderOrder.Num());
		for (const FName ProviderName : ExpectedProviderOrder)
		{
			const int32 ExecutionIndex = Snapshot.ExecutedBindNames.IndexOfByKey(ProviderName);
			if (!this->Assert.IsTrue(
				ExecutionIndex != INDEX_NONE,
				*FString::Printf(
					TEXT("BindConfig.DirectPostReflectionProvidersUseStableLexicalOrder should observe direct provider '%s' during startup"),
					*ProviderName.ToString())))
			{
				return;
			}
			ExecutionIndices.Add(ExecutionIndex);
		}

		bool bOk = true;
		for (int32 ProviderIndex = 1; ProviderIndex < ExecutionIndices.Num(); ++ProviderIndex)
		{
			bOk &= this->Assert.IsTrue(
				ExecutionIndices[ProviderIndex - 1] < ExecutionIndices[ProviderIndex],
				*FString::Printf(
					TEXT("BindConfig.DirectPostReflectionProvidersUseStableLexicalOrder should execute '%s' before '%s'"),
					*ExpectedProviderOrder[ProviderIndex - 1].ToString(),
					*ExpectedProviderOrder[ProviderIndex].ToString()));
		}
		(void)bOk;
	}
};
#endif
