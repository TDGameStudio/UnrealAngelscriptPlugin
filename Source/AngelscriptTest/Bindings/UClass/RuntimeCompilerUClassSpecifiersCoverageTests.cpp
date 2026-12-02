#include "CQTest.h"
#include "RuntimeCompilerReflectionSpecifierUtils.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerUClassSpecifiersCoveragePrivate
{
using namespace CompilerReflectionSpecifierUtils;
namespace UClassSpecifierMatrixTest
{
	static const FName AbstractModule(TEXT("Tests.Compiler.AbstractClassSpecifier"));
	static const FName BlueprintTypeModule(TEXT("Tests.Compiler.BlueprintTypeClassSpecifier"));
	static const FName DefaultToInstancedModule(TEXT("Tests.Compiler.DefaultToInstancedClassSpecifier"));
	static const FName DeprecatedModule(TEXT("Tests.Compiler.DeprecatedClassSpecifier"));
	static const FName HideCategoriesModule(TEXT("Tests.Compiler.HideCategoriesClassSpecifier"));
}
TEST_CLASS_WITH_FLAGS(CompilerUClassSpecifiersCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(AbstractClassSpecifierSetsFlag)
	{


        FCurrentCompilerSpecifierRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Reflection specifier fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			UClassSpecifierMatrixTest::AbstractModule,
			TEXT("Tests/Compiler/AbstractClassSpecifier.as"),
			TEXT(R"AS(
	UCLASS(Abstract)
	class UAbstractTestObj : UObject
	{
		UPROPERTY()
		int Value;
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("Abstract class specifier should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UAbstractTestObj"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should exist")))
			return;

		ASSERT_THAT(IsTrue(GeneratedClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Abstract should set CLASS_Abstract")));

		}

	}

	TEST_METHOD(BlueprintTypeClassSpecifierSetsMeta)
	{


        FCurrentCompilerSpecifierRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Reflection specifier fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			UClassSpecifierMatrixTest::BlueprintTypeModule,
			TEXT("Tests/Compiler/BlueprintTypeClassSpecifier.as"),
			TEXT(R"AS(
	UCLASS(BlueprintType)
	class UBlueprintTypeTestObj : UObject
	{
		UPROPERTY()
		int Value;
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("BlueprintType class specifier should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UBlueprintTypeTestObj"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should exist")))
			return;

		ASSERT_THAT(IsTrue(
			GeneratedClass->HasMetaData(TEXT("BlueprintType")),
			TEXT("BlueprintType should set metadata")));

		}

	}

	TEST_METHOD(DefaultToInstancedClassSpecifierSetsFlag)
	{


        FCurrentCompilerSpecifierRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Reflection specifier fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			UClassSpecifierMatrixTest::DefaultToInstancedModule,
			TEXT("Tests/Compiler/DefaultToInstancedClassSpecifier.as"),
			TEXT(R"AS(
	UCLASS(DefaultToInstanced)
	class UInstancedTestObj : UObject
	{
		UPROPERTY()
		int Value;
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("DefaultToInstanced class specifier should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UInstancedTestObj"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should exist")))
			return;

		ASSERT_THAT(IsTrue(
			GeneratedClass->HasAnyClassFlags(CLASS_DefaultToInstanced),
			TEXT("DefaultToInstanced should set CLASS_DefaultToInstanced")));

		}

	}

	TEST_METHOD(DeprecatedClassSpecifierSetsFlag)
	{


        FCurrentCompilerSpecifierRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Reflection specifier fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			UClassSpecifierMatrixTest::DeprecatedModule,
			TEXT("Tests/Compiler/DeprecatedClassSpecifier.as"),
			TEXT(R"AS(
	UCLASS(Deprecated)
	class UDeprecatedTestObj : UObject
	{
		UPROPERTY()
		int Value;
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("Deprecated class specifier should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UDeprecatedTestObj"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should exist")))
			return;

		ASSERT_THAT(IsTrue(
			GeneratedClass->HasAnyClassFlags(CLASS_Deprecated),
			TEXT("Deprecated should set CLASS_Deprecated")));

		}

	}

	TEST_METHOD(HideCategoriesClassSpecifierSetsMeta)
	{


        FCurrentCompilerSpecifierRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Reflection specifier fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			UClassSpecifierMatrixTest::HideCategoriesModule,
			TEXT("Tests/Compiler/HideCategoriesClassSpecifier.as"),
			TEXT(R"AS(
	UCLASS(HideCategories = "Rendering")
	class UHideCategoriesTestObj : UObject
	{
		UPROPERTY()
		int Value;
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("HideCategories class specifier should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UHideCategoriesTestObj"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should exist")))
			return;

		ASSERT_THAT(IsTrue(
			GeneratedClass->HasMetaData(TEXT("HideCategories")),
			TEXT("HideCategories should set metadata")));

		}

	}
};
}
#endif
