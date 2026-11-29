#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "RuntimePreprocessorTestUtils.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"
#if WITH_ANGELSCRIPT_TESTS
namespace TypeUsageNativePropertiesCoveragePrivate
{
    struct FNativePropertyTypeUsageRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FNativePropertyTypeUsageRuntime(FAutomationTestBase& Test):Runtime(Test){}
    };
    static bool CompileAnnotatedModuleFromMemory(FNativePropertyTypeUsageRuntime* Fixture,FName ModuleName,const FString& Path,const FString& Source)
    {
        AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        return Fixture&&Fixture->Runtime.Compile(ModuleName,Path,Source,Observation);
    }
    static UClass* FindGeneratedClass(FNativePropertyTypeUsageRuntime* Fixture,const FString& Name)
    {
        return Fixture&&Fixture->Runtime.CompiledOwner?Fixture->Runtime.CompiledOwner->FindScriptClass(Name):nullptr;
    }
struct FBindFixture_RuntimeTypeUsageNativePropertiesCoverageTests_TypeUsageNativePropertiesCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
	static FProperty* FindPropertyByName(FAutomationTestBase& Test, UStruct& Owner, const TCHAR* PropertyName)
	{
		FProperty* Property = FindFProperty<FProperty>(&Owner, PropertyName);
		FNoDiscardAsserter LocalAssert(Test);
		(void)LocalAssert.IsNotNull(
			Property,
			*FString::Printf(TEXT("Generated owner '%s' should expose property '%s'"), *Owner.GetName(), PropertyName));
		return Property;
	}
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
	void NativePropertiesPreserveInputOutputAndConstQualifiers()
	{
        FNativePropertyTypeUsageRuntime Engine(*TestRunner);
        {

		const FString ScriptSource = TEXT(R"ANGELSCRIPT(
UCLASS()
class ATypeUsageNativePropertyProbe : AActor
{
	UFUNCTION()
	void Qualifiers(const int&in Input, int&out Output, bool Flag)
	{
		Output = Flag ? Input : 0;
	}
}
)ANGELSCRIPT");

		bool bCompiled = false;
		{

			bCompiled = CompileAnnotatedModuleFromMemory(
				&Engine,
				TEXT("ASTypeUsageFromPropertyNativeQualifiers"),
				TEXT("ASTypeUsageFromPropertyNativeQualifiers.as"),
				ScriptSource);
			ASSERT_THAT(IsTrue(bCompiled, TEXT("Type usage native-property probe should compile")));
		}

		if (bCompiled)
		{
            auto* RuntimeEngine=FAngelscriptEngine::TryGetByScriptEngine(Engine.Runtime.CompiledOwner->GetScriptEngine());
            ASSERT_THAT(IsNotNull(RuntimeEngine,TEXT("Native property type usage owns actual new Runtime context")));
            FAngelscriptEngineScope PropertyScope(*RuntimeEngine);
			UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("ATypeUsageNativePropertyProbe"));
			ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("Native-property probe class should be generated")));

			if (GeneratedClass != nullptr)
			{
				UFunction* QualifiersFunction = GeneratedClass->FindFunctionByName(TEXT("Qualifiers"));
				ASSERT_THAT(IsNotNull(QualifiersFunction, TEXT("Generated class should expose the Qualifiers function")));

				if (QualifiersFunction != nullptr)
				{
					FProperty* InputProperty = FindPropertyByName(*TestRunner, *QualifiersFunction, TEXT("Input"));
					FProperty* OutputProperty = FindPropertyByName(*TestRunner, *QualifiersFunction, TEXT("Output"));
					FProperty* FlagProperty = FindPropertyByName(*TestRunner, *QualifiersFunction, TEXT("Flag"));

					if (InputProperty != nullptr && OutputProperty != nullptr && FlagProperty != nullptr)
					{
						const FAngelscriptTypeUsage InputUsage = FAngelscriptTypeUsage::FromProperty(InputProperty);
						const FAngelscriptTypeUsage OutputUsage = FAngelscriptTypeUsage::FromProperty(OutputProperty);
						const FAngelscriptTypeUsage FlagUsage = FAngelscriptTypeUsage::FromProperty(FlagProperty);

						ExpectQualifierFlags(*TestRunner, TEXT("Native property Input"), InputUsage, true, true);
						ExpectQualifierFlags(*TestRunner, TEXT("Native property Output"), OutputUsage, false, true);
						ExpectQualifierFlags(*TestRunner, TEXT("Native property Flag"), FlagUsage, false, false);

						ASSERT_THAT(AreEqual(
							FString(TEXT("const int&")),
							InputUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionArgument),
							TEXT("Native property Input should render as a const reference")));
						ASSERT_THAT(AreEqual(
							FString(TEXT("int&")),
							OutputUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionArgument),
							TEXT("Native property Output should render as a mutable reference")));
						ASSERT_THAT(AreEqual(
							FString(TEXT("bool")),
							FlagUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionArgument),
							TEXT("Native property Flag should render as a plain bool")));
					}
				}
			}
		}

		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.TypeUsageNativePropertiesCoverage.NativePropertiesPreserveInputOutputAndConstQualifiers", "[Bindings][TypeUsageNativePropertiesCoverage]")
{
	FBindFixture_RuntimeTypeUsageNativePropertiesCoverageTests_TypeUsageNativePropertiesCoverage_0 FixtureInstance;
	FixtureInstance.NativePropertiesPreserveInputOutputAndConstQualifiers();
}

}
#endif
