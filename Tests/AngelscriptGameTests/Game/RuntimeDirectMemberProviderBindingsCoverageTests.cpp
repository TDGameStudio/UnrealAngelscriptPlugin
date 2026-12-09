#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeDirectMemberProviderBindingsCoverageTests_DirectMemberProviderBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using DirectMemberProviderBindingsCoverage = FBindFixture_RuntimeDirectMemberProviderBindingsCoverageTests_DirectMemberProviderBindingsCoverage_0;

    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }

public:
	void MigratedMemberPointerSignaturesCompileTogether()
	{
		const FString Source = TEXT(R"AS(
			int ExerciseBodyInstance(FBodyInstance& Body, FBodyInstance& Other, const FTransform& OtherTransform)
			{
				UBodySetup BodySetup = Body.GetBodySetup();
				bool bWelded = Body.Weld(Other, OtherTransform);
				Body.UnWeld(Other);
				Body.SetUseCCD(true);
				return (BodySetup == nullptr ? 0 : 1) + (bWelded ? 1 : 0);
			}

			bool ExerciseInputMapping(const FInputActionKeyMapping& Left, const FInputActionKeyMapping& Right)
			{
				return Left == Right;
			}

			void ExerciseFXSystemComponent(UFXSystemComponent Component)
			{
				Component.DeactivateImmediate();
			}

			int ExerciseInputSettings(UInputSettings Settings)
			{
				FName UniqueAction = Settings.GetUniqueActionName(FName("Action"));
				FName UniqueAxis = Settings.GetUniqueAxisName(FName("Axis"));
				int Count = Settings.GetActionMappings().Num();
				Count += Settings.GetAxisMappings().Num();
				Count += Settings.GetSpeechMappings().Num();
				Count += Settings.DoesActionExist(FName("Action")) ? 1 : 0;
				Count += Settings.DoesAxisExist(FName("Axis")) ? 1 : 0;
				Count += Settings.DoesSpeechExist(FName("Speech")) ? 1 : 0;
				return Count + (UniqueAction == UniqueAction ? 1 : 0) + (UniqueAxis == UniqueAxis ? 1 : 0);
			}

			int ExerciseLocalPlayer(ULocalPlayer LocalPlayer)
			{
				UGameInstance GameInstance = LocalPlayer.GetGameInstance();
				return LocalPlayer.GetControllerId() + (GameInstance == nullptr ? 0 : 1);
			}

			bool ExercisePackage(UPackage Package)
			{
				return Package.IsDirty();
			}

			int ExerciseSkeletalMesh(USkeletalMeshComponent SkeletalMesh, USkeletalMesh Mesh)
			{
				int LinkedInstanceCount = SkeletalMesh.GetLinkedAnimInstances().Num();
				SkeletalMesh.SetSkeletalMeshAsset(Mesh);
				USkeletalMesh CurrentMesh = SkeletalMesh.GetSkeletalMeshAsset();
				SkeletalMesh.UpdateLODStatus();
				SkeletalMesh.InvalidateCachedBounds();
				return LinkedInstanceCount + (CurrentMesh == nullptr ? 0 : 1);
			}
			)AS");

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASDirectMemberProviders"), Source);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("All migrated member-pointer signatures should compile in one module")));
	}
};

TEST_CASE("AngelscriptBind.Game.DirectMemberProviderBindingsCoverage.MigratedMemberPointerSignaturesCompileTogether", "[Game][DirectMemberProviderBindingsCoverage]")
{
	FBindFixture_RuntimeDirectMemberProviderBindingsCoverageTests_DirectMemberProviderBindingsCoverage_0 FixtureInstance;
	FixtureInstance.MigratedMemberPointerSignaturesCompileTogether();
}

#endif
