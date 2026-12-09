#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptLiteralFailureFile
{
    static bool HasRetiredLiteralAssetDiagnostic(const FString& Diagnostic)
    {
        return Diagnostic.Contains(TEXT("asset-syntax-removed"))
            || Diagnostic.Contains(TEXT("'asset' syntax was removed"));
    }

    struct FFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/literal-failure") / Id);
        const FString PackageName = TEXT("/Script/ASLiteralFailure_") + Id;
        FAngelscriptEngine Runtime;
        int32 Ready = 0;
        FDelegateHandle ReadyHandle;

        explicit FFixture(FAutomationTestBase& InTest) : Test(InTest)
        {
            ReadyHandle = Runtime.OnInitialGenerationReady().AddLambda([this]() { ++Ready; });
        }

        bool Write(const FString& Code)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Code, *(Root / TEXT("LiteralFailure.as")));
        }

        FAngelscriptEngineStartupRequest Request() const
        {
            FAngelscriptEngineStartupRequest R{true, true};
            R.SourceRoots.Add(Root);
            R.ScriptPackageName = PackageName;
            return R;
        }

        bool Start(const FString& Code)
        {
            if (!Write(Code)) return false;
            Runtime.Start(Request());
            return Runtime.IsReady();
        }

        void Stop()
        {
            Runtime.Stop();
        }

        ~FFixture()
        {
            Stop();
            Runtime.OnInitialGenerationReady().Remove(ReadyHandle);
        }
    };
}

struct FBindFixture_RuntimeLiteralAssetFailureTests_LiteralAssetFailure_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using LiteralAssetFailure = FBindFixture_RuntimeLiteralAssetFailureTests_LiteralAssetFailure_0;

    void RetiredLiteralAssetSyntaxFailsStartupCleanlyAndCanRetryWithDataAsset()
    {
        using namespace AngelscriptLiteralFailureFile;
        FFixture Fixture(*TestRunner);
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("asset RetiredAsset of UObject {}\n"))));
        Fixture.Runtime.Start(Fixture.Request());

        ASSERT_THAT(AreEqual(EAngelscriptEngineState::Failed, Fixture.Runtime.GetState()));
        ASSERT_THAT(AreEqual(0, Fixture.Ready));
        ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineReleaseCount()));
        ASSERT_THAT(AreEqual(0, Fixture.Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(FindPackage(nullptr, *Fixture.PackageName)));
        ASSERT_THAT(IsTrue(HasRetiredLiteralAssetDiagnostic(Fixture.Runtime.GetDiagnostic()),
            TEXT("Startup diagnostic must report literal asset retirement")));

        Fixture.Stop();

        const FString ReplacementCode = TEXT("class URetiredReplacementDataAsset : UDataAsset { UPROPERTY() int Value = 42; }\n");
        ASSERT_THAT(IsTrue(Fixture.Start(ReplacementCode), *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(1, Fixture.Ready));
        ASSERT_THAT(IsNotNull(Fixture.Runtime.FindScriptClass(TEXT("URetiredReplacementDataAsset"))));
        ASSERT_THAT(IsFalse(FAngelscriptEngine::IsInitialized()));
    }

    void RetiredLiteralAssetHelpersFailAsUnresolved()
    {
        using namespace AngelscriptLiteralFailureFile;
        FFixture Fixture(*TestRunner);
        ASSERT_THAT(IsTrue(Fixture.Write(
            TEXT("UObject MakeOldAsset() { UObject Obj = __CreateLiteralAsset(UObject::StaticClass(), \"Old\"); __PostLiteralAssetSetup(Obj, \"Old\"); return Obj; }\n"))));
        Fixture.Runtime.Start(Fixture.Request());

        ASSERT_THAT(AreEqual(EAngelscriptEngineState::Failed, Fixture.Runtime.GetState()));
        ASSERT_THAT(AreEqual(0, Fixture.Ready));
        ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(0, Fixture.Runtime.GetPublishedModuleCount()));
    }

};

TEST_CASE("AngelscriptBind.Bindings.LiteralAssetFailure.RetiredLiteralAssetSyntaxFailsStartupCleanlyAndCanRetryWithDataAsset", "[Bindings][LiteralAssetFailure]")
{
	FBindFixture_RuntimeLiteralAssetFailureTests_LiteralAssetFailure_0 FixtureInstance;
	FixtureInstance.RetiredLiteralAssetSyntaxFailsStartupCleanlyAndCanRetryWithDataAsset();
}
TEST_CASE("AngelscriptBind.Bindings.LiteralAssetFailure.RetiredLiteralAssetHelpersFailAsUnresolved", "[Bindings][LiteralAssetFailure]")
{
	FBindFixture_RuntimeLiteralAssetFailureTests_LiteralAssetFailure_0 FixtureInstance;
	FixtureInstance.RetiredLiteralAssetHelpersFailAsUnresolved();
}

#endif
