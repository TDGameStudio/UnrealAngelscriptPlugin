#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptEngine.h"
#include "Testing/AngelscriptBindExecutionObservation.h"
#include "Misc/ScopeExit.h"
#if WITH_ANGELSCRIPT_TESTS
namespace HostCaptureObservationContractsPrivate
{
    static TArray<FName> ActualCallbacks;
    static void RecordActualCallback(FAngelscriptBinds& Binds)
    {
        ActualCallbacks.Add(Binds.GetTargetBindState().ActiveBindProvider);
    }
    static void FailActualCallback(FAngelscriptBinds& Binds)
    {
        RecordActualCallback(Binds);
        Binds.BindGlobalFunctionDirectForTarget("void Missing()",asSFuncPtr(),asCALL_CDECL,ASAutoCaller::FunctionCaller::Make());
    }
    static FAngelscriptBindRecord MakeRecord(FName Name,EAngelscriptBindPhase Phase,FAngelscriptBindCallback Callback,int32 Line)
    {
        FAngelscriptBindRecord Record;Record.OwnerModule=TEXT("AngelscriptTest");Record.BindName=Name;Record.Phase=Phase;
        Record.SourceFile="RuntimeHostCaptureObservationContractTests.cpp";Record.SourceLine=Line;Record.Callback=Callback;
        return Record;
    }
    struct FBindFixture_RuntimeHostCaptureObservationContractTests_HostCaptureObservationContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using HostCaptureObservationContracts = FBindFixture_RuntimeHostCaptureObservationContractTests_HostCaptureObservationContracts_0;

        void ActualSevenPhaseCaptureHasProvenanceAndNoEngineReplay()
        {
            FAngelscriptBindExecutionObservation::Reset();ActualCallbacks.Reset();
            ON_SCOPE_EXIT{FAngelscriptBindExecutionObservation::Reset();};
            const uint64 BeforeAllocations=FAngelscriptEngine::GetBindingNativeEngineAllocationCountForTesting();
            UE::Angelscript::Private::FAngelscriptBindCollection Collection;FString Diagnostic;
            for(int32 Phase=6;Phase>=0;--Phase)
            {
                const FName Name(*FString::Printf(TEXT("Automation.HostObservation.Phase%d"),Phase));
                ASSERT_THAT(IsTrue(Collection.Append(MakeRecord(Name,static_cast<EAngelscriptBindPhase>(Phase),&RecordActualCallback,200+Phase),Diagnostic)));
            }
            ASSERT_THAT(IsTrue(Collection.Finalize(Diagnostic)));ASSERT_THAT(IsTrue(Collection.ExecuteToHost(Diagnostic),*Diagnostic));
            const auto Snapshot=FAngelscriptBindExecutionObservation::GetLastSnapshot();
            ASSERT_THAT(AreEqual(1,Snapshot.InvocationCount));ASSERT_THAT(IsTrue(Snapshot.ExecutionEpoch>0));ASSERT_THAT(AreEqual(UPTRINT(0),Snapshot.EngineIdentity));
            ASSERT_THAT(AreEqual(BeforeAllocations,FAngelscriptEngine::GetBindingNativeEngineAllocationCountForTesting()));
            ASSERT_THAT(IsTrue(Snapshot.ExecutedBindNames==ActualCallbacks));ASSERT_THAT(AreEqual(7,ActualCallbacks.Num()));
            ASSERT_THAT(AreEqual(7,Snapshot.ProviderRecords.Num()));ASSERT_THAT(AreEqual(7,Snapshot.PhaseTotals.Num()));
            for(int32 Phase=0;Phase<7;++Phase)
            {
                const FName Name(*FString::Printf(TEXT("Automation.HostObservation.Phase%d"),Phase));
                const auto& Provider=Snapshot.ProviderRecords[Phase];const auto& Total=Snapshot.PhaseTotals[Phase];
                ASSERT_THAT(IsTrue(ActualCallbacks[Phase]==Name&&Provider.BindName==Name));
                ASSERT_THAT(IsTrue(Provider.OwnerModule==TEXT("AngelscriptTest")&&static_cast<int32>(Provider.Phase)==Phase));
                ASSERT_THAT(AreEqual(FString(TEXT("RuntimeHostCaptureObservationContractTests.cpp")),Provider.SourceFile));
                ASSERT_THAT(AreEqual(200+Phase,Provider.SourceLine));ASSERT_THAT(AreEqual(UPTRINT(0),Provider.EngineIdentity));
                ASSERT_THAT(AreEqual(Snapshot.ExecutionEpoch,Provider.ExecutionEpoch));
                ASSERT_THAT(IsTrue(Provider.Status==EAngelscriptBindProviderStatus::Succeeded&&Provider.DurationSeconds>=0.0));
                ASSERT_THAT(AreEqual(1,Total.AttemptedCount));ASSERT_THAT(AreEqual(1,Total.SucceededCount));ASSERT_THAT(AreEqual(0,Total.FailedCount));
                ASSERT_THAT(AreEqual(1,Collection.GetCallbackInvocationCount(Name)));
            }
            ASSERT_THAT(IsFalse(Snapshot.bExecutionAborted));ASSERT_THAT(IsTrue(Snapshot.PublicationEligibility==EAngelscriptBindPublicationEligibility::Eligible));
            ASSERT_THAT(IsFalse(Snapshot.bPublicationResultRecorded));ASSERT_THAT(IsFalse(Snapshot.bPublished));
            const auto* Frozen=Collection.GetHostDefinitions();ASSERT_THAT(IsNotNull(Frozen));
            ASSERT_THAT(IsTrue(Collection.ExecuteToHost(Diagnostic)));
            auto Repeated=FAngelscriptBindExecutionObservation::GetLastSnapshot();ASSERT_THAT(AreEqual(Snapshot.ExecutionEpoch,Repeated.ExecutionEpoch));ASSERT_THAT(AreEqual(1,Repeated.InvocationCount));
            FAngelscriptBindingDiagnostic BindingDiagnostic;
            auto A=FAngelscriptEngine::CreateForBindings(Collection,BindingDiagnostic),B=FAngelscriptEngine::CreateForBindings(Collection,BindingDiagnostic);
            ASSERT_THAT(IsTrue(A.IsValid()&&B.IsValid(),*BindingDiagnostic.Message));
            ASSERT_THAT(AreEqual(0,A->GetBindState()->DirectCallbackExecutionCountForTesting));ASSERT_THAT(AreEqual(0,B->GetBindState()->DirectCallbackExecutionCountForTesting));
            ASSERT_THAT(AreEqual(7,ActualCallbacks.Num()));ASSERT_THAT(IsTrue(Collection.GetHostDefinitions()==Frozen));
            ASSERT_THAT(AreEqual(Snapshot.ExecutionEpoch,FAngelscriptBindExecutionObservation::GetLastSnapshot().ExecutionEpoch));
            FAngelscriptBindExecutionObservation::Reset();ASSERT_THAT(IsTrue(Collection.ExecuteToHost(Diagnostic)));
            ASSERT_THAT(AreEqual(0,FAngelscriptBindExecutionObservation::GetInvocationCount()));ASSERT_THAT(AreEqual(7,ActualCallbacks.Num()));
        }
        void FailedProviderClosesPassBlocksLaterCallbacksAndDoesNotPoisonFreshCapture()
        {
            FAngelscriptBindExecutionObservation::Reset();ActualCallbacks.Reset();
            ON_SCOPE_EXIT{FAngelscriptBindExecutionObservation::Reset();};
            const uint64 BeforeAllocations=FAngelscriptEngine::GetBindingNativeEngineAllocationCountForTesting();
            UE::Angelscript::Private::FAngelscriptBindCollection Failed;FString Diagnostic;
            ASSERT_THAT(IsTrue(Failed.Append(MakeRecord(TEXT("BeforeFailure"),EAngelscriptBindPhase::TypeDeclarations,&RecordActualCallback,101),Diagnostic)));
            ASSERT_THAT(IsTrue(Failed.Append(MakeRecord(TEXT("ActualFailure"),EAngelscriptBindPhase::TypeInfrastructure,&FailActualCallback,202),Diagnostic)));
            ASSERT_THAT(IsTrue(Failed.Append(MakeRecord(TEXT("MustNotRun"),EAngelscriptBindPhase::Finalization,&RecordActualCallback,303),Diagnostic)));
            ASSERT_THAT(IsTrue(Failed.Finalize(Diagnostic)));ASSERT_THAT(IsFalse(Failed.ExecuteToHost(Diagnostic)));
            const auto Snapshot=FAngelscriptBindExecutionObservation::GetLastSnapshot();
            ASSERT_THAT(IsTrue(!Diagnostic.IsEmpty()&&Diagnostic.Contains(TEXT("native target"))&&Diagnostic.Contains(TEXT("ActualFailure"))));
            ASSERT_THAT(AreEqual(Diagnostic,Snapshot.FirstFailureDiagnostic));ASSERT_THAT(IsTrue(Snapshot.bExecutionAborted));
            ASSERT_THAT(IsTrue(Snapshot.PublicationEligibility==EAngelscriptBindPublicationEligibility::Blocked));
            ASSERT_THAT(IsFalse(Snapshot.bPublished));ASSERT_THAT(IsFalse(Snapshot.bPublicationResultRecorded));ASSERT_THAT(IsNull(Failed.GetHostDefinitions()));
            ASSERT_THAT(AreEqual(2,Snapshot.ProviderRecords.Num()));ASSERT_THAT(AreEqual(2,ActualCallbacks.Num()));
            ASSERT_THAT(IsTrue(Snapshot.ExecutedBindNames==ActualCallbacks));ASSERT_THAT(AreEqual(UPTRINT(0),Snapshot.EngineIdentity));
            ASSERT_THAT(IsTrue(Snapshot.ProviderRecords[0].Status==EAngelscriptBindProviderStatus::Succeeded));
            ASSERT_THAT(IsTrue(Snapshot.ProviderRecords[1].Status==EAngelscriptBindProviderStatus::Failed));
            ASSERT_THAT(AreEqual(Diagnostic,Snapshot.ProviderRecords[1].FailureDiagnostic));ASSERT_THAT(AreEqual(202,Snapshot.ProviderRecords[1].SourceLine));
            ASSERT_THAT(AreEqual(1,Snapshot.PhaseTotals[1].AttemptedCount));ASSERT_THAT(AreEqual(1,Snapshot.PhaseTotals[1].FailedCount));ASSERT_THAT(AreEqual(0,Snapshot.PhaseTotals[6].AttemptedCount));
            ASSERT_THAT(AreEqual(0,Failed.GetCallbackInvocationCount(TEXT("MustNotRun"))));
            FAngelscriptBindExecutionObservation::RecordExecutedBind(TEXT("OutsideClosedPass"));ASSERT_THAT(AreEqual(2,FAngelscriptBindExecutionObservation::GetLastSnapshot().ExecutedBindNames.Num()));
            UE::Angelscript::Private::FAngelscriptBindCollection Fresh;
            ASSERT_THAT(IsTrue(Fresh.Append(MakeRecord(TEXT("Fresh"),EAngelscriptBindPhase::Finalization,&RecordActualCallback,404),Diagnostic)));
            ASSERT_THAT(IsTrue(Fresh.Finalize(Diagnostic)));ASSERT_THAT(IsTrue(Fresh.ExecuteToHost(Diagnostic),*Diagnostic));
            const auto Good=FAngelscriptBindExecutionObservation::GetLastSnapshot();
            ASSERT_THAT(IsTrue(Good.ExecutionEpoch>Snapshot.ExecutionEpoch));ASSERT_THAT(AreEqual(2,Good.InvocationCount));
            ASSERT_THAT(AreEqual(1,Good.ProviderRecords.Num()));ASSERT_THAT(IsTrue(Good.ProviderRecords[0].BindName==TEXT("Fresh")));
            ASSERT_THAT(IsFalse(Good.bExecutionAborted));ASSERT_THAT(IsTrue(Good.FirstFailureDiagnostic.IsEmpty()));
            ASSERT_THAT(IsTrue(Good.PublicationEligibility==EAngelscriptBindPublicationEligibility::Eligible));
            ASSERT_THAT(AreEqual(BeforeAllocations,FAngelscriptEngine::GetBindingNativeEngineAllocationCountForTesting()));
        }
        void UnsealedAndLateRegistrationFailuresDoNotInventExecution()
        {
            FAngelscriptBindExecutionObservation::Reset();ActualCallbacks.Reset();
            ON_SCOPE_EXIT{FAngelscriptBindExecutionObservation::Reset();};
            UE::Angelscript::Private::FAngelscriptBindCollection Collection;FString Diagnostic;
            ASSERT_THAT(IsTrue(Collection.Append(MakeRecord(TEXT("Original"),EAngelscriptBindPhase::ExplicitBindings,&RecordActualCallback,17),Diagnostic)));
            ASSERT_THAT(IsFalse(Collection.ExecuteToHost(Diagnostic)));ASSERT_THAT(AreEqual(0,FAngelscriptBindExecutionObservation::GetInvocationCount()));
            ASSERT_THAT(IsTrue(Collection.Finalize(Diagnostic)));
            ASSERT_THAT(IsFalse(Collection.Append(MakeRecord(TEXT("Late"),EAngelscriptBindPhase::Finalization,&RecordActualCallback,29),Diagnostic)));
            const FString LateDiagnostic=Diagnostic;ASSERT_THAT(IsFalse(Collection.ExecuteToHost(Diagnostic)));ASSERT_THAT(AreEqual(LateDiagnostic,Diagnostic));
            const auto Snapshot=FAngelscriptBindExecutionObservation::GetLastSnapshot();
            ASSERT_THAT(AreEqual(0,Snapshot.InvocationCount));ASSERT_THAT(IsTrue(Snapshot.ProviderRecords.IsEmpty()));ASSERT_THAT(IsTrue(Snapshot.ExecutedBindNames.IsEmpty()));
            ASSERT_THAT(AreEqual(LateDiagnostic,Snapshot.LateRegistrationDiagnostic));ASSERT_THAT(IsTrue(ActualCallbacks.IsEmpty()));
        }
    };

TEST_CASE("AngelscriptBind.Bindings.HostCaptureObservationContracts.ActualSevenPhaseCaptureHasProvenanceAndNoEngineReplay", "[Bindings][HostCaptureObservationContracts]")
{
	FBindFixture_RuntimeHostCaptureObservationContractTests_HostCaptureObservationContracts_0 FixtureInstance;
	FixtureInstance.ActualSevenPhaseCaptureHasProvenanceAndNoEngineReplay();
}
TEST_CASE("AngelscriptBind.Bindings.HostCaptureObservationContracts.FailedProviderClosesPassBlocksLaterCallbacksAndDoesNotPoisonFreshCapture", "[Bindings][HostCaptureObservationContracts]")
{
	FBindFixture_RuntimeHostCaptureObservationContractTests_HostCaptureObservationContracts_0 FixtureInstance;
	FixtureInstance.FailedProviderClosesPassBlocksLaterCallbacksAndDoesNotPoisonFreshCapture();
}
TEST_CASE("AngelscriptBind.Bindings.HostCaptureObservationContracts.UnsealedAndLateRegistrationFailuresDoNotInventExecution", "[Bindings][HostCaptureObservationContracts]")
{
	FBindFixture_RuntimeHostCaptureObservationContractTests_HostCaptureObservationContracts_0 FixtureInstance;
	FixtureInstance.UnsealedAndLateRegistrationFailuresDoNotInventExecution();
}

}
#endif
