#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerPropertyDefaultMatrixCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
    struct FCurrentCompilerDefaultMatrixRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentCompilerDefaultMatrixRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("CompilerDefaultMatrixSeed"),TEXT("CompilerDefaultMatrixSeed.as"),TEXT("int CompilerDefaultMatrixSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static bool CompileModuleWithResult(FCurrentCompilerDefaultMatrixRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,ECompileResult& Result)
    {
        Result=ECompileResult::Error;if(!Fixture)return false;auto& Test=Fixture->Runtime.Test;
        if(!Test.TestEqual(TEXT("Original default matrix requests full publication"),Type,ECompileType::FullReload))return false;
        const FString Root=Fixture->Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture->Runtime.CompileIndex);
        const FString Path=FPaths::ConvertRelativePathToFull(Root/Filename);
        if(!Test.TestTrue(TEXT("Original default matrix file stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Root))
            ||!Test.TestTrue(TEXT("Original default matrix directory exists"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
            ||!Test.TestTrue(TEXT("Complete original default matrix source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());Owner->ResetDiagnostics();
        const auto Previous=Angelscript.GetVerbosity();UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
        ON_SCOPE_EXIT{Angelscript.SetVerbosity(Previous);};
        const auto Reload=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural);
        const bool Applied=Reload==EAngelscriptSourceReloadResult::Applied;
        const auto Published=Owner->GetModuleByFilenameOrModuleName(Path,ModuleName.ToString());
        Test.TestTrue(TEXT("Default matrix keeps the same ready Runtime owner"),Fixture->Runtime.CompiledOwner->IsReady()
            &&Owner==FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine()));
        if(Applied)
        {
            Test.TestTrue(TEXT("Successful default matrix module really publishes"),Published.IsValid()&&Published->ScriptModule);
            Result=ECompileResult::FullyHandled;
        }
        else
        {
            Test.TestFalse(TEXT("Rejected default matrix candidate does not publish"),Published.IsValid());
            const FString Diagnostic=Fixture->Runtime.CompiledOwner->GetDiagnostic();
            Test.TestFalse(TEXT("Rejected default matrix candidate has an actual diagnostic"),Diagnostic.IsEmpty());
            Test.AddInfo(TEXT("ActualDefaultMatrixDiagnostic: ")+Diagnostic);
            for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)Test.AddInfo(D.Message);
        }
        return Applied;
    }

namespace DefaultMatrixTest
{
	static const FName FNameModule(TEXT("Tests.Compiler.DefaultFNameProperty"));
	static const FName EnumModule(TEXT("Tests.Compiler.DefaultEnumProperty"));
	static const FName FloatBoolModule(TEXT("Tests.Compiler.DefaultFloatBoolProperty"));
	static const FName VectorModule(TEXT("Tests.Compiler.DefaultFVectorProperty"));
	static const FName StringModule(TEXT("Tests.Compiler.DefaultFStringProperty"));
	static const FName TagsAddModule(TEXT("Tests.Compiler.DefaultTagsAddExecuted"));
	static const FName SubobjectModule(TEXT("Tests.Compiler.DefaultSubobjectPath"));
	static const FName PriorityModule(TEXT("Tests.Compiler.DefaultOverridesPriority"));
	static const FName NonExistentModule(TEXT("Tests.Compiler.DefaultNonExistentProperty"));
	static const FName OutsideScopeModule(TEXT("Tests.Compiler.DefaultOutsideClassScope"));
	static const FName TypeMismatchModule(TEXT("Tests.Compiler.DefaultTypeMismatch"));
}TEST_CLASS_WITH_FLAGS(CompilerPropertyDefaultMatrixCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(DefaultFNamePropertyApplied)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::FNameModule,
			TEXT("Tests/Compiler/DefaultFNameProperty.as"),
			TEXT(R"AS(
	UCLASS()
	class UDefaultFNameCarrier : UObject
	{
		UPROPERTY()
		FName MyName;

		UDefaultFNameCarrier()
		{
			MyName = FName("TestName");
		}
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("FName default should compile successfully")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UDefaultFNameCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("FName default class should be materialized")))
			return;

		UObject* CDO = GeneratedClass->GetDefaultObject();
		FNameProperty* Prop = FindFProperty<FNameProperty>(GeneratedClass, TEXT("MyName"));
		if (!this->Assert.IsNotNull(CDO, TEXT("CDO should exist")) || !this->Assert.IsNotNull(Prop, TEXT("MyName property should exist")))
			return;

		FName Value = Prop->GetPropertyValue_InContainer(CDO);
		ASSERT_THAT(AreEqual(FName(TEXT("TestName")), Value, TEXT("CDO MyName should be TestName")));

		}

	}

	TEST_METHOD(DefaultEnumPropertyApplied)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::EnumModule,
			TEXT("Tests/Compiler/DefaultEnumProperty.as"),
			TEXT(R"AS(
	enum ETestDirection
	{
		Up,
		Down,
		Left,
		Right
	}

	UCLASS()
	class UDefaultEnumCarrier : UObject
	{
		UPROPERTY()
		ETestDirection Direction;

		UDefaultEnumCarrier()
		{
			Direction = ETestDirection::Right;
		}

		UFUNCTION()
		int GetDirectionValue()
		{
			return int(Direction);
		}
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("Enum default should compile successfully")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UDefaultEnumCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Enum default class should be materialized")))
			return;

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), GeneratedClass);
		UFunction* GetFunc = GeneratedClass->FindFunctionByName(TEXT("GetDirectionValue"));
		if (!this->Assert.IsNotNull(Instance, TEXT("Instance should exist")) || !this->Assert.IsNotNull(GetFunc, TEXT("GetDirectionValue should exist")))
			return;

		int32 Result = INDEX_NONE;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, GetFunc, Result);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("GetDirectionValue should execute")));
		ASSERT_THAT(AreEqual(3, Result, TEXT("Direction should be Right (3)")));

		}

	}

	TEST_METHOD(DefaultFloatAndBoolPropertyApplied)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::FloatBoolModule,
			TEXT("Tests/Compiler/DefaultFloatBoolProperty.as"),
			TEXT(R"AS(
	UCLASS()
	class UDefaultFloatBoolCarrier : UObject
	{
		UPROPERTY()
		float MyFloat;

		UPROPERTY()
		bool bEnabled;

		UDefaultFloatBoolCarrier()
		{
			MyFloat = 3.14f;
			bEnabled = true;
		}

		UFUNCTION()
		int VerifyDefaults()
		{
			if (MyFloat < 3.13f || MyFloat > 3.15f)
				return 1;
			if (!bEnabled)
				return 2;
			return 42;
		}
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("Float+Bool default should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UDefaultFloatBoolCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should be materialized")))
			return;

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), GeneratedClass);
		UFunction* VerifyFunc = GeneratedClass->FindFunctionByName(TEXT("VerifyDefaults"));
		if (!this->Assert.IsNotNull(Instance, TEXT("Instance should exist")) || !this->Assert.IsNotNull(VerifyFunc, TEXT("VerifyDefaults should exist")))
			return;

		int32 Result = INDEX_NONE;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, VerifyFunc, Result);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("VerifyDefaults should execute")));
		ASSERT_THAT(AreEqual(42, Result, TEXT("Float+Bool defaults should apply correctly")));

		}

	}

	TEST_METHOD(DefaultFVectorPropertyApplied)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::VectorModule,
			TEXT("Tests/Compiler/DefaultFVectorProperty.as"),
			TEXT(R"AS(
	UCLASS()
	class UDefaultVectorCarrier : UObject
	{
		UPROPERTY()
		FVector MyVector;

		UDefaultVectorCarrier()
		{
			MyVector = FVector(1.0f, 2.0f, 3.0f);
		}

		UFUNCTION()
		int VerifyVector()
		{
			if (MyVector.X < 0.9f || MyVector.X > 1.1f)
				return 1;
			if (MyVector.Y < 1.9f || MyVector.Y > 2.1f)
				return 2;
			if (MyVector.Z < 2.9f || MyVector.Z > 3.1f)
				return 3;
			return 42;
		}
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("FVector default should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UDefaultVectorCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should be materialized")))
			return;

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), GeneratedClass);
		UFunction* VerifyFunc = GeneratedClass->FindFunctionByName(TEXT("VerifyVector"));
		if (!this->Assert.IsNotNull(Instance, TEXT("Instance should exist")) || !this->Assert.IsNotNull(VerifyFunc, TEXT("VerifyVector should exist")))
			return;

		int32 Result = INDEX_NONE;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, VerifyFunc, Result);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("VerifyVector should execute")));
		ASSERT_THAT(AreEqual(42, Result, TEXT("FVector default should apply correctly")));

		}

	}

	TEST_METHOD(DefaultFStringPropertyApplied)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::StringModule,
			TEXT("Tests/Compiler/DefaultFStringProperty.as"),
			TEXT(R"AS(
	UCLASS()
	class UDefaultStringCarrier : UObject
	{
		UPROPERTY()
		FString MyString;

		UDefaultStringCarrier()
		{
			MyString = "Hello World";
		}

		UFUNCTION()
		int VerifyString()
		{
			if (MyString != "Hello World")
				return 1;
			return 42;
		}
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("FString default should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UDefaultStringCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should be materialized")))
			return;

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), GeneratedClass);
		UFunction* VerifyFunc = GeneratedClass->FindFunctionByName(TEXT("VerifyString"));
		if (!this->Assert.IsNotNull(Instance, TEXT("Instance should exist")) || !this->Assert.IsNotNull(VerifyFunc, TEXT("VerifyString should exist")))
			return;

		int32 Result = INDEX_NONE;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, VerifyFunc, Result);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("VerifyString should execute")));
		ASSERT_THAT(AreEqual(42, Result, TEXT("FString default should apply correctly")));

		}

	}

	TEST_METHOD(DefaultTagsAddExecutedOnCDO)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::TagsAddModule,
			TEXT("Tests/Compiler/DefaultTagsAddExecuted.as"),
			TEXT(R"AS(
	UCLASS()
	class ADefaultTagsActor : AActor
	{
		ADefaultTagsActor()
		{
			Tags.Add(FName("Alpha"));
			Tags.Add(FName("Beta"));
		}

		UFUNCTION()
		int VerifyTags()
		{
			if (!Tags.Contains(FName("Alpha")))
				return 1;
			if (!Tags.Contains(FName("Beta")))
				return 2;
			if (Tags.Num() < 2)
				return 3;
			return 42;
		}
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("Tags.Add default should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("ADefaultTagsActor"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should be materialized")))
			return;

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), GeneratedClass);
		UFunction* VerifyFunc = GeneratedClass->FindFunctionByName(TEXT("VerifyTags"));
		if (!this->Assert.IsNotNull(Instance, TEXT("Instance should exist")) || !this->Assert.IsNotNull(VerifyFunc, TEXT("VerifyTags should exist")))
			return;

		int32 Result = INDEX_NONE;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, VerifyFunc, Result);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("VerifyTags should execute")));
		ASSERT_THAT(AreEqual(42, Result, TEXT("Tags.Add should actually add tags to CDO and instances")));

		}

	}

	TEST_METHOD(DefaultOverridesInlineInitializerPriority)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::PriorityModule,
			TEXT("Tests/Compiler/DefaultOverridesPriority.as"),
			TEXT(R"AS(
	UCLASS()
	class UDefaultPriorityCarrier : UObject
	{
		UPROPERTY()
		int Score = 10;

		UDefaultPriorityCarrier()
		{
			Score = 20;
		}

		UFUNCTION()
		int GetScore()
		{
			return Score;
		}
	}
	)AS"),
			CompileResult);

		if (!this->Assert.IsTrue(bCompiled, TEXT("Priority default should compile")))
			return;

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UDefaultPriorityCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Class should be materialized")))
			return;

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), GeneratedClass);
		UFunction* GetFunc = GeneratedClass->FindFunctionByName(TEXT("GetScore"));
		if (!this->Assert.IsNotNull(Instance, TEXT("Instance should exist")) || !this->Assert.IsNotNull(GetFunc, TEXT("GetScore should exist")))
			return;

		int32 Result = INDEX_NONE;
		const bool bExecuted = ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, GetFunc, Result);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("GetScore should execute")));
		ASSERT_THAT(AreEqual(20, Result, TEXT("default should override inline initializer (20 > 10)")));

		}

	}

	TEST_METHOD(DefaultNonExistentPropertyFails)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);



		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::NonExistentModule,
			TEXT("Tests/Compiler/DefaultNonExistentProperty.as"),
			TEXT(R"AS(
	UCLASS()
	class UDefaultNonExistentCarrier : UObject
	{
		UDefaultNonExistentCarrier()
		{
			NoSuchProperty = 1;
		}
	}
	)AS"),
			CompileResult);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Non-existent property default should fail to compile")));

		}

	}

	TEST_METHOD(DefaultOutsideClassScopeFails)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);



		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::OutsideScopeModule,
			TEXT("Tests/Compiler/DefaultOutsideClassScope.as"),
			TEXT(R"AS(
	int GlobalValue = 5;
	default GlobalValue = 10;
	)AS"),
			CompileResult);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("default outside class scope should fail")));

		}

	}

	TEST_METHOD(DefaultTypeMismatchFails)
	{


        FCurrentCompilerDefaultMatrixRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Default matrix fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);



		ECompileResult CompileResult = ECompileResult::Error;
		const bool bCompiled = CompileModuleWithResult(
			&Runtime,
			ECompileType::FullReload,
			DefaultMatrixTest::TypeMismatchModule,
			TEXT("Tests/Compiler/DefaultTypeMismatch.as"),
			TEXT(R"AS(
	UCLASS()
	class UDefaultTypeMismatchCarrier : UObject
	{
		UPROPERTY()
		int MyInt;

		UDefaultTypeMismatchCarrier()
		{
			MyInt = "not an int";
		}
	}
	)AS"),
			CompileResult);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Type mismatch default should fail to compile")));

		}

	}
};
}
#endif
