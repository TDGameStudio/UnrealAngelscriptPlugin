#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_compile_output.h"
#include "as_engine_compile_registration.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "StartAngelscriptHeaders.h"
#include "as_module.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace ClassGeneratorSetupCoveragePrivate
{
    struct FCurrentClassGeneratorSetupRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentClassGeneratorSetupRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ClassGeneratorSetupSeed"),TEXT("ClassGeneratorSetupSeed.as"),TEXT("int ClassGeneratorSetupSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static asCModule* CreateEmptyModule(FAutomationTestBase& Test,FAngelscriptEngine& Owner,const char* Name)
    {
        FSourceExecutionInput Input(TArray<TPair<FString,FString>>{{UTF8_TO_TCHAR(Name),TEXT("")}});
        Input.Options.StableScope=TEXT("class-generator-empty-module");
        asCBuilder Builder(Input.Sources,Input.Options);
        if(!Test.TestTrue(TEXT("Current Builder emits the original empty module"),Builder.RunThrough(asEBuilderStage::ByteCodeEmitted)))
        {Test.AddInfo(DescribeBuilderFailure(Builder));return nullptr;}
        const asCCompileOutput* Output=Builder.GetCompileOutput();
        if(!Test.TestNotNull(TEXT("Empty module has an actual current compile output"),Output)
            ||!Test.TestEqual(TEXT("Empty module output contains exactly one descriptor"),Output->GetDefinitionOutput().GetModules().Num(),1))return nullptr;
        const auto& Descriptor=Output->GetDefinitionOutput().GetModules()[0];
        if(!Test.TestEqual(TEXT("Empty module retains the original SDK name"),Descriptor->ModuleName,FString(UTF8_TO_TCHAR(Name)))
            ||!Test.TestTrue(TEXT("Empty output declares no classes or functions"),Descriptor->Classes.IsEmpty()&&Descriptor->GlobalFunctions.IsEmpty()))return nullptr;
        TArray<TUniquePtr<asCDefinitions>> Sets;Sets.Add(Builder.TakeDefinitions());
        asCEngineCompileRegistration Registration(*static_cast<asCScriptEngine*>(Owner.GetScriptEngine()));
        if(!Test.TestEqual(TEXT("Current SDK registers the actual empty compile output"),Registration.Register(MoveTemp(Sets),*Output),asERegistrationResult::Succeeded))return nullptr;
        return static_cast<asCModule*>(Owner.GetScriptEngine()->GetModule(Name));
    };
struct FBindFixture_RuntimeClassGeneratorSetupCoverageTests_ClassGeneratorSetupCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
public:
	void EmptyModuleSetup()
	{
        FCurrentClassGeneratorSetupRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Class generator setup fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		TSharedRef<FAngelscriptModuleDesc> Module = MakeShared<FAngelscriptModuleDesc>();
		Module->ModuleName = TEXT("Tests.Generator.Core.Setup.EmptyModule");
		Module->ScriptModule = CreateEmptyModule(*TestRunner,Engine,"Tests.Generator.Core.Setup.EmptyModule");
		ASSERT_THAT(IsNotNull(Module->ScriptModule, TEXT("ClassGenerator scaffold should create a backing script module")));

		FAngelscriptClassGenerator Generator;
		Generator.AddModule(Module);

		const FAngelscriptClassGenerator::EReloadRequirement ReloadRequirement = Generator.Setup();
		ASSERT_THAT(AreEqual(
			FAngelscriptClassGenerator::EReloadRequirement::SoftReload,
			ReloadRequirement,
			TEXT("An empty module should default to soft reload requirements")));
		ASSERT_THAT(IsFalse(Generator.WantsFullReload(Module), TEXT("An empty module should not request a suggested full reload")));
		ASSERT_THAT(IsFalse(Generator.NeedsFullReload(Module), TEXT("An empty module should not require a full reload")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ClassGeneratorSetupCoverage.EmptyModuleSetup", "[Bindings][ClassGeneratorSetupCoverage]")
{
	FBindFixture_RuntimeClassGeneratorSetupCoverageTests_ClassGeneratorSetupCoverage_0 FixtureInstance;
	FixtureInstance.EmptyModuleSetup();
}

}
#endif
