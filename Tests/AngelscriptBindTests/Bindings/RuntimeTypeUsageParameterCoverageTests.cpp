#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "RuntimePreprocessorTestUtils.h"
#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_engine_compile_registration.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace TypeUsageParameterCoveragePrivate
{
    struct FCurrentTypeUsageParameterRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentTypeUsageParameterRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ASTypeUsageParameterSeed"),TEXT("ASTypeUsageParameterSeed.as"),TEXT("int TypeUsageParameterSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static asIScriptModule* BuildModule(FAutomationTestBase& Test,FAngelscriptEngine& Engine,const ANSICHAR* Name,const TCHAR* Code)
    {
        FAngelscriptEngineScope Scope(Engine);
        const FString ModuleName=UTF8_TO_TCHAR(Name);
        FAngelscriptSource Input;FString Error;
        if(!Test.TestTrue(TEXT("Original type-usage parameter source is accepted"),FAngelscriptSource::TryFromMemorySource(TEXT("/Angelscript/Memory/TypeUsageParameters/")+ModuleName+TEXT(".as"),Code,Input,&Error)))return nullptr;
        Input.Path=ModuleName;Input.ModuleName=ModuleName;
        TArray<TSharedRef<const FAngelscriptSource,ESPMode::ThreadSafe>> Sources;
        Sources.Add(MakeShared<FAngelscriptSource,ESPMode::ThreadSafe>(MoveTemp(Input)));
        AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;Options.StableScope=ModuleName;
        Options.ReadOnlyValueParameters=true;
        asCBuilder Builder(Sources,Options);
        if(!Test.TestTrue(TEXT("Current Builder compiles original type-usage parameter source"),Builder.RunThrough()))return nullptr;
        const auto* Output=Builder.GetCompileOutput();
        if(!Test.TestNotNull(TEXT("Context guard Builder output exists"),Output))return nullptr;
        TArray<TUniquePtr<asCDefinitions>> Sets;Sets.Add(Builder.TakeDefinitions());
        asCEngineCompileRegistration Registration(static_cast<asCScriptEngine&>(*Engine.GetScriptEngine()));
        if(!Test.TestTrue(TEXT("Current registration publishes type-usage parameter bytecode"),Registration.Register(MoveTemp(Sets),*Output)==asERegistrationResult::Succeeded))return nullptr;
        return Engine.GetScriptEngine()->GetModule(Name);
    }
    static asIScriptFunction* GetFunctionByDecl(FAutomationTestBase& Test,asIScriptModule& Module,const FString& Declaration)
    {
        const bool bQualifiers=Declaration==TEXT("void Qualifiers(const int&, int&, bool)");
        const bool bProduce=Declaration==TEXT("int Produce()");
        if(!Test.TestTrue(TEXT("Original exact type-usage callable declaration is retained"),bQualifiers||bProduce))return nullptr;
        asIScriptFunction* Found=nullptr;
        for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
        {
            auto* Function=Module.GetFunctionByIndex(Index);
            if(!Function||Function->GetObjectType()||*Function->GetNamespace())continue;
            if(bQualifiers)
            {
                if(FCStringAnsi::Strcmp(Function->GetName(),"Qualifiers")||Function->GetParamCount()!=3||Function->GetReturnTypeId()!=asTYPEID_VOID)continue;
                int Input=0,Output=0,Flag=0;asDWORD InputFlags=0,OutputFlags=0;
                Function->GetParam(0,&Input,&InputFlags);Function->GetParam(1,&Output,&OutputFlags);Function->GetParam(2,&Flag);
                if(Input!=asTYPEID_INT32||Output!=asTYPEID_INT32||Flag!=asTYPEID_BOOL
                    ||(InputFlags&asTM_INOUTREF)!=asTM_INREF||(OutputFlags&asTM_INOUTREF)!=asTM_OUTREF)continue;
            }
            else if(FCStringAnsi::Strcmp(Function->GetName(),"Produce")||Function->GetParamCount()!=0||Function->GetReturnTypeId()!=asTYPEID_INT32)continue;
            if(Found){Test.AddError(TEXT("Original type-usage declaration must resolve uniquely"));return nullptr;}
            Found=Function;
        }
        Test.TestNotNull(TEXT("Exact original type-usage callable has published metadata"),Found);
        return Found;
    }
struct FBindFixture_RuntimeTypeUsageParameterCoverageTests_TypeUsageParameterCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
	static bool ExpectQualifierFlags(
		FAutomationTestBase& Test,
		const FString& Context,
		const FAngelscriptTypeUsage& Usage,
		const bool bExpectedConst,
		const bool bExpectedReference)
	{
		FNoDiscardAsserter LocalAssert(Test);
		bool bMatches = true;
		bMatches &= LocalAssert.IsTrue(
			Usage.IsValid(),
			*FString::Printf(TEXT("%s should resolve to a valid type usage"), *Context));
		bMatches &= LocalAssert.AreEqual(
			bExpectedConst,
			Usage.bIsConst,
			*FString::Printf(TEXT("%s should preserve the const qualifier"), *Context));
		bMatches &= LocalAssert.AreEqual(
			bExpectedReference,
			Usage.bIsReference,
			*FString::Printf(TEXT("%s should preserve the reference qualifier"), *Context));
		return bMatches;
	}
public:
	void DataTypeTypeUsageQualifiers()
	{
        FCurrentTypeUsageParameterRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Parameter type usage fixture owns new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		asIScriptModule* Module = BuildModule(
			*TestRunner,
			Engine,
			"ASTypeUsageQualifiers",
			TEXT(R"ANGELSCRIPT(
void Qualifiers(const int&in Input, int&out Output, bool Flag)
{
	Output = Flag ? Input : 0;
}

int Produce()
{
	return 7;
}
)ANGELSCRIPT"));

		if (Module != nullptr)
		{
			asIScriptFunction* QualifiersFunction = GetFunctionByDecl(
				*TestRunner,
				*Module,
				TEXT("void Qualifiers(const int&, int&, bool)"));
			asIScriptFunction* ProduceFunction = GetFunctionByDecl(
				*TestRunner,
				*Module,
				TEXT("int Produce()"));

			if (QualifiersFunction != nullptr && ProduceFunction != nullptr)
			{
				const FAngelscriptTypeUsage InputUsage = FAngelscriptTypeUsage::FromParam(QualifiersFunction, 0);
				const FAngelscriptTypeUsage OutputUsage = FAngelscriptTypeUsage::FromParam(QualifiersFunction, 1);
				const FAngelscriptTypeUsage FlagUsage = FAngelscriptTypeUsage::FromParam(QualifiersFunction, 2);
				const FAngelscriptTypeUsage ReturnUsage = FAngelscriptTypeUsage::FromReturn(ProduceFunction);

				ExpectQualifierFlags(*TestRunner, TEXT("Qualifiers parameter 0"), InputUsage, true, true);
				ExpectQualifierFlags(*TestRunner, TEXT("Qualifiers parameter 1"), OutputUsage, false, true);
				ExpectQualifierFlags(*TestRunner, TEXT("Qualifiers parameter 2"), FlagUsage, true, false);
				ExpectQualifierFlags(*TestRunner, TEXT("Produce return value"), ReturnUsage, false, false);

				ASSERT_THAT(AreEqual(
					FString(TEXT("const int&")),
					InputUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionArgument),
					TEXT("Input qualifier declaration should render as a const reference")));
				ASSERT_THAT(AreEqual(
					FString(TEXT("int&")),
					OutputUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionArgument),
					TEXT("Output qualifier declaration should render as a mutable reference")));
				ASSERT_THAT(AreEqual(
					FString(TEXT("const bool")),
					FlagUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionArgument),
					TEXT("Plain bool value parameter should currently render with the propagated const qualifier")));
				ASSERT_THAT(AreEqual(
					FString(TEXT("int")),
					ReturnUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionReturnValue),
					TEXT("Return qualifier declaration should render without extra qualifiers")));

				ASSERT_THAT(IsTrue(InputUsage.EqualsUnqualified(OutputUsage), TEXT("Input and output qualifiers should still compare equal when ignoring qualifiers")));
				ASSERT_THAT(IsTrue(InputUsage.EqualsUnqualified(ReturnUsage), TEXT("Input qualifier and plain return value should still compare equal when ignoring qualifiers")));
				ASSERT_THAT(IsFalse(InputUsage.EqualsUnqualified(FlagUsage), TEXT("Integer qualifiers should not compare equal to a different base type when ignoring qualifiers")));
			}
		}

		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.TypeUsageParameterCoverage.DataTypeTypeUsageQualifiers", "[Bindings][TypeUsageParameterCoverage]")
{
	FBindFixture_RuntimeTypeUsageParameterCoverageTests_TypeUsageParameterCoverage_0 FixtureInstance;
	FixtureInstance.DataTypeTypeUsageQualifiers();
}

}
#endif
