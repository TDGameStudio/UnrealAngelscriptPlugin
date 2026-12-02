#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"
#include "ClassGenerator/ASClass.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UObject/ObjectRedirector.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_module.h"
#include "as_scriptfunction.h"
#include "as_definitions.h"
#include "as_property.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptLiteralFailureFile
{
    struct FFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/literal-failure") / Id);
        const FString PackageName = TEXT("/Script/ASLiteralFailure_") + Id;
        FAngelscriptRuntime Runtime;
        int32 Created = 0, Setup = 0, Replaced = 0, Ready = 0;
        FDelegateHandle CreatedHandle, SetupHandle, ReplacedHandle, ReadyHandle;
        explicit FFixture(FAutomationTestBase& InTest) : Test(InTest)
        { ReadyHandle = Runtime.OnInitialGenerationReady().AddLambda([this]() { ++Ready; }); }
        static FString Code(bool Changed, bool Throw, bool Structural)
        {
            return FString(TEXT("int Zero = 0;\nint Trigger() { return 100 / Zero; }\n"))
                + TEXT("class ULiteralFailureAsset : UObject {\n UPROPERTY() int Value = 3;\n")
                + (Changed && Structural ? TEXT(" UPROPERTY() int Added = 5;\n") : TEXT(""))
                + TEXT(" UFUNCTION() int Read() { return Value") + (Changed ? TEXT(" + 100") : TEXT(""))
                + TEXT("; }\n}\nasset BrokenAsset of ULiteralFailureAsset\n{\n")
                + (Throw ? TEXT(" Value = 99;\n Value = Trigger();\n") : Changed ? TEXT(" Value = 31;\n") : TEXT(" Value = 13;\n"))
                + TEXT("}\n");
        }
        bool Write(const FString& Code)
        { return IFileManager::Get().MakeDirectory(*Root, true) && FFileHelper::SaveStringToFile(Code, *(Root / TEXT("LiteralFailure.as"))); }
        FAngelscriptRuntimeStartupRequest Request() const
        { FAngelscriptRuntimeStartupRequest R{true, true}; R.SourceRoots.Add(Root); R.ScriptPackageName = PackageName; return R; }
        bool Start(const FString& Code)
        { if (!Write(Code)) return false; Runtime.Start(Request()); return Runtime.IsReady(); }
        FAngelscriptEngine* Context() const { return FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); }
        UPackage* Assets() const { auto* C = Context(); return C ? C->AssetsPackage : nullptr; }
        UObject* Asset() const { UPackage* P = Assets(); return P ? FindObject<UObject>(P, TEXT("BrokenAsset")) : nullptr; }
        void Observe()
        {
            auto* C = Context(); check(C);
            CreatedHandle = C->GetOnLiteralAssetCreated().AddLambda([this](UObject*, const FString&) { ++Created; });
            SetupHandle = C->GetPostLiteralAssetSetup().AddLambda([this](UObject*, const FString&) { ++Setup; });
            ReplacedHandle = C->GetOnLiteralAssetReload().AddLambda([this](UObject*, UObject*) { ++Replaced; });
        }
        void Stop()
        {
            if (auto* C = Context())
            {
                C->GetOnLiteralAssetCreated().Remove(CreatedHandle);
                C->GetPostLiteralAssetSetup().Remove(SetupHandle);
                C->GetOnLiteralAssetReload().Remove(ReplacedHandle);
            }
            CreatedHandle.Reset(); SetupHandle.Reset(); ReplacedHandle.Reset();
            Runtime.Stop();
        }
        ~FFixture() { Stop(); Runtime.OnInitialGenerationReady().Remove(ReadyHandle); }
    };

    void ExpectFault(FAutomationTestBase& Test)
    {
        Test.AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 1);
        Test.AddExpectedError(TEXT("^Angelscript: (?:.*LiteralFailure.*|\\s+.*(?:Trigger|__Init_BrokenAsset|GetBrokenAsset)\\(.*|\\s*)$"), EAutomationExpectedErrorFlags::Contains, 0);
    }
    bool ReadValue(FAutomationTestBase& Test, UObject* Object, int32 Expected)
    {
        if (!Test.TestNotNull(TEXT("Literal failure test object"), Object)) return false;
        FIntProperty* Value = FindFProperty<FIntProperty>(Object->GetClass(), TEXT("Value"));
        return Test.TestNotNull(TEXT("Literal Value property"), Value)
            && Test.TestEqual(TEXT("Literal Value preserved"), Value->GetPropertyValue_InContainer(Object), Expected);
    }
    bool CallRead(FAutomationTestBase& Test, UObject* Object, int32 Expected)
    {
        UFunction* Function = Object ? Object->FindFunction(TEXT("Read")) : nullptr;
        if (!Test.TestNotNull(TEXT("Literal Read function"), Function)) return false;
        struct FParameters { int32 Result = MIN_int32; } Parameters;
        Object->ProcessEvent(Function, &Parameters);
        return Test.TestEqual(TEXT("Literal Read uses accepted code"), Parameters.Result, Expected);
    }
}

TEST_CLASS_WITH_FLAGS(LiteralAssetFailure, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(StartupExceptionRejectsMaterializedAssetAndCanRetry)
    {
        using namespace AngelscriptLiteralFailureFile;
        FFixture Fixture(*TestRunner); ExpectFault(*TestRunner);
        ASSERT_THAT(IsTrue(Fixture.Write(FFixture::Code(false, true, false))));
        Fixture.Runtime.Start(Fixture.Request());
        bool Good = TestRunner->TestEqual(TEXT("Literal initializer failure rejects startup"), Fixture.Runtime.GetState(), EAngelscriptRuntimeState::Failed);
        TestRunner->AddInfo(FString::Printf(TEXT("LiteralFailureStartup State=%d ReadyEvents=%d Releases=%u Diagnostic=%s"), int32(Fixture.Runtime.GetState()), Fixture.Ready, Fixture.Runtime.GetNativeEngineReleaseCount(), *Fixture.Runtime.GetDiagnostic()));
        Good &= TestRunner->TestEqual(TEXT("No Ready event for rejected literal"), Fixture.Ready, 0);
        Good &= TestRunner->TestEqual(TEXT("Failure attributed to publication"), Fixture.Runtime.GetStartupFailureStage(), EAngelscriptRuntimeState::Publishing);
        Good &= TestRunner->TestNull(TEXT("Rejected literal SDK released"), Fixture.Runtime.GetScriptEngine());
        Good &= TestRunner->TestEqual(TEXT("Rejected literal owner releases one SDK"), Fixture.Runtime.GetNativeEngineReleaseCount(), uint32(1));
        Good &= TestRunner->TestEqual(TEXT("No rejected module accepted"), Fixture.Runtime.GetPublishedModuleCount(), 0);
        Good &= TestRunner->TestNull(TEXT("No rejected class accepted"), Fixture.Runtime.FindScriptClass(TEXT("ULiteralFailureAsset")));
        Good &= TestRunner->TestNull(TEXT("No rejected canonical script package"), FindPackage(nullptr, *Fixture.PackageName));
        Good &= TestRunner->TestNull(TEXT("No rejected canonical assets package"), FindPackage(nullptr, *(Fixture.PackageName + TEXT("Assets"))));
        Good &= TestRunner->TestTrue(TEXT("Failure retains VM reason"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")));
        Good &= TestRunner->TestTrue(TEXT("Failure identifies asset getter"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("GetBrokenAsset")));
        int32 Materialized = 0;
        TArray<TStrongObjectPtr<UObject>> RejectedObjects;
        for (UObject* Object : TObjectRange<UObject>())
        {
            if (Object->GetFName() != FName(TEXT("BrokenAsset")) || !Object->GetOutermost()->GetName().StartsWith(Fixture.PackageName + TEXT("Assets"))) continue;
            ++Materialized; RejectedObjects.Emplace(Object);
            Good &= TestRunner->TestFalse(TEXT("Rejected materialized literal is unrooted"), Object->IsRooted());
            Good &= TestRunner->TestFalse(TEXT("Rejected literal package is unrooted"), Object->GetOutermost()->IsRooted());
            Good &= TestRunner->TestFalse(TEXT("Rejected literal is not standalone"), Object->HasAnyFlags(RF_Standalone));
            if (auto* Class = Cast<UASClass>(Object->GetClass())) Good &= TestRunner->TestNull(TEXT("Rejected literal class loses SDK route"), Class->OwnerScriptEngine);
            Good &= ReadValue(*TestRunner, Object, 99);
        }
        Good &= TestRunner->TestEqual(TEXT("Failure follows real literal materialization"), Materialized, 1);
        Fixture.Stop();
        ASSERT_THAT(IsTrue(Fixture.Start(FFixture::Code(true, false, false)), *Fixture.Runtime.GetDiagnostic()));
        Good &= ReadValue(*TestRunner, Fixture.Asset(), 31); Good &= CallRead(*TestRunner, Fixture.Asset(), 131);
        Good &= TestRunner->TestEqual(TEXT("Corrected startup fires one Ready"), Fixture.Ready, 1);
        Good &= TestRunner->TestEqual(TEXT("Corrected startup uses a fresh SDK"), Fixture.Runtime.GetNativeEngineCreateCount(), uint32(2));
        Good &= TestRunner->TestEqual(TEXT("Corrected owner keeps prior release count"), Fixture.Runtime.GetNativeEngineReleaseCount(), uint32(1));
        Good &= TestRunner->TestFalse(TEXT("Failure/retry leave legacy runtime dormant"), FAngelscriptEngine::IsInitialized());
        if (Good) TestRunner->AddInfo(TEXT("LiteralFailureStartupRecovered Materialized=1 CandidateRejected=1 RootsReleased=1 ReadyEvents=1 RetryValue=31 RetryCall=131 Creates=2 Releases=1"));
    }

    TEST_METHOD(PublicationFailureDiscardsAssetNotificationsAndCanRetry)
    {
        using namespace AngelscriptLiteralFailureFile;
        FFixture Fixture(*TestRunner);
        int32 Observed = 0;
        const FDelegateHandle Hook = FAngelscriptPreprocessor::OnProcessChunks.AddLambda([&](FAngelscriptPreprocessor&)
        {
            auto* C = Fixture.Context();
            if (C && C == FAngelscriptEngine::TryGetCurrentEngine() && !Fixture.CreatedHandle.IsValid())
            { Fixture.Observe(); ++Observed; }
        });
        ON_SCOPE_EXIT { FAngelscriptPreprocessor::OnProcessChunks.Remove(Hook); };
        Fixture.Runtime.FailTypePublicationForTesting(TEXT("literal publication rejected after materialization"));
        ASSERT_THAT(IsTrue(Fixture.Write(FFixture::Code(false, false, false))));
        Fixture.Runtime.Start(Fixture.Request());
        bool Good = TestRunner->TestEqual(TEXT("Publication failure observed exact owner"), Observed, 1);
        Good &= TestRunner->TestEqual(TEXT("Injected publication failure rejects candidate"), Fixture.Runtime.GetState(), EAngelscriptRuntimeState::Failed);
        Good &= TestRunner->TestTrue(TEXT("Publication rejection preserves reason"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("literal publication rejected")));
        Good &= TestRunner->TestEqual(TEXT("Rejected publication emits no created hook"), Fixture.Created, 0);
        Good &= TestRunner->TestEqual(TEXT("Rejected publication emits no setup hook"), Fixture.Setup, 0);
        Good &= TestRunner->TestEqual(TEXT("Rejected publication emits no replacement hook"), Fixture.Replaced, 0);
        Good &= TestRunner->TestEqual(TEXT("Rejected publication emits no Ready"), Fixture.Ready, 0);
        Good &= TestRunner->TestEqual(TEXT("Rejected publication releases SDK"), Fixture.Runtime.GetNativeEngineReleaseCount(), uint32(1));
        int32 Materialized = 0;
        for (UObject* Object : TObjectRange<UObject>())
        {
            if (Object->GetFName() != FName(TEXT("BrokenAsset")) || !Object->GetOutermost()->GetName().StartsWith(Fixture.PackageName + TEXT("Assets_Candidate_"))) continue;
            ++Materialized; Good &= ReadValue(*TestRunner, Object, 13);
            Good &= TestRunner->TestFalse(TEXT("Rejected published literal unrooted"), Object->IsRooted());
            Good &= TestRunner->TestFalse(TEXT("Rejected published asset package unrooted"), Object->GetOutermost()->IsRooted());
        }
        Good &= TestRunner->TestEqual(TEXT("Publication failure follows a valid literal initializer"), Materialized, 1);
        Fixture.Stop(); Fixture.Runtime.FailTypePublicationForTesting(FString());
        ASSERT_THAT(IsTrue(Fixture.Start(FFixture::Code(true, false, false)), *Fixture.Runtime.GetDiagnostic()));
        Good &= TestRunner->TestEqual(TEXT("Retry observes its fresh owner"), Observed, 2);
        Good &= TestRunner->TestEqual(TEXT("Only accepted publication emits created"), Fixture.Created, 1);
        Good &= TestRunner->TestEqual(TEXT("Only accepted publication emits setup"), Fixture.Setup, 1);
        Good &= TestRunner->TestEqual(TEXT("Only accepted publication emits Ready"), Fixture.Ready, 1);
        Good &= ReadValue(*TestRunner, Fixture.Asset(), 31); Good &= CallRead(*TestRunner, Fixture.Asset(), 131);
        if (Good) TestRunner->AddInfo(TEXT("LiteralFailurePublicationRecovered Observed=2 FailedHooks=0 RetryHooks=1 ReadyEvents=1 RootsReleased=1"));
    }

    void VerifyReload(bool Structural)
    {
        using namespace AngelscriptLiteralFailureFile;
        FFixture Fixture(*TestRunner);
        ASSERT_THAT(IsTrue(Fixture.Start(FFixture::Code(false, false, Structural)), *Fixture.Runtime.GetDiagnostic()));
        asIScriptEngine* SDK = Fixture.Runtime.GetScriptEngine();
        TStrongObjectPtr<UObject> OldAsset(Fixture.Asset()); ASSERT_THAT(IsNotNull(OldAsset.Get()));
        TStrongObjectPtr<UClass> OldClass(OldAsset->GetClass());
        TStrongObjectPtr<UPackage> Package(Fixture.Assets()); ASSERT_THAT(IsNotNull(Package.Get()));
        const FString OldPath = OldAsset->GetPathName(), ClassPath = OldClass->GetPathName();
		UObjectRedirector* Redirector = FindObject<UObjectRedirector>(Fixture.Context()->GetPackageInstance(), TEXT("Asset_BrokenAsset"));
		ASSERT_THAT(IsNotNull(Redirector));
		ASSERT_THAT(IsTrue(Redirector->DestinationObject == OldAsset.Get()));
        FIntProperty* Value = FindFProperty<FIntProperty>(OldClass.Get(), TEXT("Value")); ASSERT_THAT(IsNotNull(Value));
        Value->SetPropertyValue_InContainer(OldAsset.Get(), 42);
        ASSERT_THAT(IsTrue(CallRead(*TestRunner, OldAsset.Get(), 42)));
        Fixture.Observe(); ExpectFault(*TestRunner);
        ASSERT_THAT(IsTrue(Fixture.Write(FFixture::Code(true, true, Structural))));
        const auto Mode = Structural ? EAngelscriptSourceReloadMode::Structural : EAngelscriptSourceReloadMode::Compatible;
        const auto Result = Fixture.Runtime.ReloadSources(Mode);
		int32 PostInitCount = -1, LiteralCount = -1;
		bool CachedAsset = false, CacheMatchesAsset = false;
		int32 ActualValue = MIN_int32;
		if (auto* C = Fixture.Context())
		{
			auto Desc = C->GetModuleByModuleName(TEXT("LiteralFailure"));
			if (Desc.IsValid())
			{
				PostInitCount = Desc->PostInitFunctions.Num(); LiteralCount = Desc->LiteralAssetFunctions.Num();
				if (Desc->ScriptModule)
					for (asUINT Index = 0; Index < Desc->ScriptModule->globalFunctionList.GetLength(); ++Index)
					{
						auto* Function = Desc->ScriptModule->globalFunctionList[Index];
						if (Function && FCStringAnsi::Strcmp(Function->GetName(), "GetBrokenAsset") == 0 && Function->GetDefinitions())
							for (const auto* Global : Function->GetDefinitions()->GetGlobals())
								if (FCStringAnsi::Strcmp(Global->name.AddressOf(), "__Asset_BrokenAsset") == 0)
									if (void* Storage = C->Engine->FindBoundGlobalStorage(Global->GetStableKey()))
									{ CachedAsset = *static_cast<UObject**>(Storage) != nullptr; CacheMatchesAsset = *static_cast<UObject**>(Storage) == OldAsset.Get(); }
					}
			}
		}
		if (UObject* A = Fixture.Asset()) if (auto* P = FindFProperty<FIntProperty>(A->GetClass(), TEXT("Value"))) ActualValue = P->GetPropertyValue_InContainer(A);
		TestRunner->AddInfo(FString::Printf(TEXT("LiteralFailureReloadMetadata PostInit=%d Literals=%d CacheNonNull=%d Value=%d"), PostInitCount, LiteralCount, CachedAsset, ActualValue));
        TestRunner->AddInfo(FString::Printf(TEXT("LiteralFailureReload Structural=%d Result=%d Created=%d Setup=%d Replaced=%d SameAsset=%d SameClass=%d Diagnostic=%s"),
            Structural, int32(Result), Fixture.Created, Fixture.Setup, Fixture.Replaced, Fixture.Asset() == OldAsset.Get(), Fixture.Runtime.FindScriptClass(TEXT("ULiteralFailureAsset")) == OldClass.Get(), *Fixture.Runtime.GetDiagnostic()));
        if (!TestRunner->TestEqual(TEXT("Throwing literal candidate rejects reload"), Result, EAngelscriptSourceReloadResult::Failed)) return;
        bool Good = TestRunner->TestTrue(TEXT("Last accepted Runtime remains ready"), Fixture.Runtime.IsReady());
        Good &= TestRunner->TestEqual(TEXT("Failed literal reload keeps SDK"), Fixture.Runtime.GetScriptEngine(), SDK);
        Good &= TestRunner->TestEqual(TEXT("Failed literal reload keeps class"), Fixture.Runtime.FindScriptClass(TEXT("ULiteralFailureAsset")), OldClass.Get());
        Good &= TestRunner->TestEqual(TEXT("Failed literal reload keeps canonical asset"), Fixture.Asset(), OldAsset.Get());
		Good &= TestRunner->TestTrue(TEXT("Failed reload restores the generated getter cache"), CachedAsset && CacheMatchesAsset);
        Good &= TestRunner->TestEqual(TEXT("Failed literal asset keeps name and outer"), OldAsset->GetPathName(), OldPath);
        Good &= TestRunner->TestEqual(TEXT("Failed literal class keeps canonical path"), OldClass->GetPathName(), ClassPath);
        Good &= TestRunner->TestEqual(TEXT("Asset stays in its owner package"), OldAsset->GetOuter(), static_cast<UObject*>(Package.Get()));
		Good &= TestRunner->TestEqual(TEXT("Failed candidate restores redirector destination"), Redirector->DestinationObject, OldAsset.Get());
        Good &= TestRunner->TestFalse(TEXT("Failed candidate does not retire old class"), OldClass->HasAnyClassFlags(CLASS_NewerVersionExists));
        Good &= TestRunner->TestNull(TEXT("Failed shape is not visible"), FindFProperty<FIntProperty>(OldClass.Get(), TEXT("Added")));
        Good &= ReadValue(*TestRunner, OldAsset.Get(), 42); Good &= CallRead(*TestRunner, OldAsset.Get(), 42);
        Good &= TestRunner->TestEqual(TEXT("Failed candidate publishes no created hook"), Fixture.Created, 0);
        Good &= TestRunner->TestEqual(TEXT("Failed candidate publishes no setup hook"), Fixture.Setup, 0);
        Good &= TestRunner->TestEqual(TEXT("Failed candidate publishes no replacement hook"), Fixture.Replaced, 0);
        Good &= TestRunner->TestTrue(TEXT("Reload preserves VM failure reason"), Fixture.Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")));
        Good &= TestRunner->TestEqual(TEXT("Failed reload does not release the SDK"), Fixture.Runtime.GetNativeEngineReleaseCount(), uint32(0));
        ASSERT_THAT(IsTrue(Fixture.Write(FFixture::Code(true, false, Structural))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied, Fixture.Runtime.ReloadSources(Mode), *Fixture.Runtime.GetDiagnostic()));
        UObject* NewAsset = Fixture.Asset(); ASSERT_THAT(IsNotNull(NewAsset));
        UClass* NewClass = Fixture.Runtime.FindScriptClass(TEXT("ULiteralFailureAsset")); ASSERT_THAT(IsNotNull(NewClass));
        Good &= TestRunner->TestEqual(TEXT("Accepted retry keeps canonical object name"), NewAsset->GetFName(), FName(TEXT("BrokenAsset")));
        Good &= TestRunner->TestEqual(TEXT("Accepted retry preserves SDK"), Fixture.Runtime.GetScriptEngine(), SDK);
        Good &= TestRunner->TestEqual(TEXT("Retry replacement shape matches reload mode"), NewAsset != OldAsset.Get(), Structural);
        Good &= TestRunner->TestEqual(TEXT("Retry class shape matches reload mode"), NewClass != OldClass.Get(), Structural);
        Good &= ReadValue(*TestRunner, NewAsset, 31); Good &= CallRead(*TestRunner, NewAsset, 131);
		Good &= TestRunner->TestEqual(TEXT("Accepted retry publishes redirector destination"), Redirector->DestinationObject, NewAsset);
        Good &= TestRunner->TestEqual(TEXT("Only accepted retry publishes created hook"), Fixture.Created, 1);
        Good &= TestRunner->TestEqual(TEXT("Only accepted retry publishes setup hook"), Fixture.Setup, 1);
        Good &= TestRunner->TestEqual(TEXT("Only structural accepted retry publishes replacement"), Fixture.Replaced, Structural ? 1 : 0);
        Good &= TestRunner->TestEqual(TEXT("One Runtime SDK for both reloads"), Fixture.Runtime.GetNativeEngineCreateCount(), uint32(1));
        Good &= TestRunner->TestFalse(TEXT("Reload does not start legacy runtime"), FAngelscriptEngine::IsInitialized());
        if (Good) TestRunner->AddInfo(FString::Printf(TEXT("LiteralFailureReloadRecovered Structural=%d OldIdentityAndValue42=1 OldCall42=1 FailedHooks=0 RetryValue31=1 RetryCall131=1 Replacement=%d SameSDK=1"), Structural, Structural));
    }
    TEST_METHOD(CompatibleExceptionPreservesAssetStateAndCanRetry) { VerifyReload(false); }
    TEST_METHOD(StructuralExceptionPreservesAssetIdentityAndCanRetry) { VerifyReload(true); }
};
#endif
