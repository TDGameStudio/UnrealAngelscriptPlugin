#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace StructBlueprintDefaultCoveragePrivate
{
    struct FCurrentStructBlueprintDefaultRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentStructBlueprintDefaultRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("StructBlueprintSeed"),TEXT("StructBlueprintSeed.as"),TEXT("int StructBlueprintSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
        asIScriptModule* Publish(const char* ModuleName,const FString& Source)
        {
            FAutomationTestBase& Test=Runtime.Test;const FString Name=UTF8_TO_TCHAR(ModuleName);
            const FString Path=Runtime.Root/FString::Printf(TEXT("Compile-%d"),Runtime.CompileIndex)/(Name+TEXT(".as"));
            if(!Test.TestTrue(TEXT("Original plain struct source stays in current Runtime scratch root"),FPaths::IsUnderDirectory(Path,Runtime.Root))
                ||!Test.TestTrue(TEXT("Complete original plain struct source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
            const bool Applied=Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
            if(!Applied)Test.AddInfo(Runtime.CompiledOwner->GetDiagnostic());
            if(!Test.TestTrue(TEXT("Current Runtime publishes original plain struct module"),Applied))return nullptr;
            auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
            const auto Module=Owner?Owner->GetModuleByModuleName(Name):nullptr;
            asIScriptModule* Result=Module.IsValid()?Module->ScriptModule:nullptr;
            Test.TestNotNull(TEXT("Original plain struct module remains published"),Result);return Result;
        }
    };
TEST_CLASS_WITH_FLAGS(StructBlueprintDefaultCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static UScriptStruct* BuildScriptStruct(
		FAutomationTestBase& Test,
		FNoDiscardAsserter& Assert,
		FCurrentStructBlueprintDefaultRuntime& Fixture,
		const char* ModuleName,
		const FString& Source,
		const char* TypeName)
	{
		asIScriptModule* Module = Fixture.Publish(ModuleName, Source);
		if (Module == nullptr)
		{
			return nullptr;
		}

		FString UnrealName = UTF8_TO_TCHAR(TypeName);
		if (UnrealName.Len() >= 2 && UnrealName[0] == 'F' && FChar::IsUpper(UnrealName[1]))
		{
			UnrealName.RightChopInline(1, EAllowShrinking::No);
		}

		UScriptStruct* Struct = FindObject<UScriptStruct>(FAngelscriptEngine::TryGetByScriptEngine(Fixture.Runtime.CompiledOwner->GetScriptEngine())->GetPackageInstance(), *UnrealName);
		if (!Assert.IsNotNull(Struct, TEXT("Compiled script struct should have a backing UScriptStruct")))
		{
			return nullptr;
		}
		return Struct;
	}

public:
	TEST_METHOD(NotBlueprintTypeByDefault)
	{
        FCurrentStructBlueprintDefaultRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Struct metadata fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		UScriptStruct* Struct = BuildScriptStruct(
			*TestRunner,
			this->Assert,
			Runtime,
			"StructCppOpsScopeModule",
			TEXT(R"ANGELSCRIPT(
struct FScopeConstructStruct
{
	int Value = 7;
}
)ANGELSCRIPT"),
			"FScopeConstructStruct");
		if (Struct == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(Struct->GetBoolMetaData(TEXT("BlueprintType")),
			TEXT("Script structs should not be BlueprintType by default")));
		}
	}
};
}
#endif
