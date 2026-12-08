#include "CQTest.h"
#include "RuntimeCompilerNamespaceExecutionUtils.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CompilerEndToEndShapeCoveragePrivate
{
using namespace CompilerNamespaceExecutionUtils;
TEST_CLASS_WITH_FLAGS(CompilerEndToEndShapeCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(FunctionDefaultsAndClassLikeCompile)
	{
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler end-to-end fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
	{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Runtime,
			TEXT("CompilerFunctionDefaultsAndClassLikeCompile"),
			TEXT("CompilerFunctionDefaultsAndClassLikeCompile.as"),
			TEXT(R"(
	int SumWithDefault(int Value = 21, int Extra = 21)
	{
		return Value + Extra;
	}

	int Entry()
	{
		return SumWithDefault();
	}

	UCLASS()
	class UCompilerFunctionCarrier : UObject
	{

		UFUNCTION()
		UClass EchoPlainClass(UClass Value)
		{
			return Value;
		}

		UFUNCTION()
		TSubclassOf<AActor> EchoActorClass(TSubclassOf<AActor> Value)
		{
			return Value;
		}

		UFUNCTION()
		TSoftClassPtr<AActor> EchoSoftActorClass(TSoftClassPtr<AActor> Value)
		{
			return Value;
		}
	}
	)"));

		if (!this->Assert.IsTrue(bCompiled, TEXT("Fallback compiler validation should compile function defaults and class-like signatures")))
		{
			return;
		}

		int32 Result = 0;
		const bool bExecuted = ExecuteIntFunction(&Runtime, TEXT("CompilerFunctionDefaultsAndClassLikeCompile"), TEXT("int Entry()"), Result);
		if (!this->Assert.IsTrue(bExecuted, TEXT("Function default validation should execute compiled entry point")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(42, Result, TEXT("Function default values should be honored at runtime")));

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UCompilerFunctionCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Generated class should exist for class-like signature input")))
		{
			return;
		}

		ASSERT_THAT(IsNotNull(FindGeneratedFunction(GeneratedClass, TEXT("EchoPlainClass")), TEXT("EchoPlainClass function should exist")));
		ASSERT_THAT(IsNotNull(FindGeneratedFunction(GeneratedClass, TEXT("EchoActorClass")), TEXT("EchoActorClass function should exist")));
		ASSERT_THAT(IsNotNull(FindGeneratedFunction(GeneratedClass, TEXT("EchoSoftActorClass")), TEXT("EchoSoftActorClass function should exist")));
	}
	}

	TEST_METHOD(PropertyDefaultsCompile)
	{
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler end-to-end fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
	{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Runtime,
			TEXT("CompilerPropertyDefaultsCompile"),
			TEXT("CompilerPropertyDefaultsCompile.as"),
			TEXT(R"(
	UCLASS()
	class UCompilerDefaultsCarrier : UObject
	{
		UPROPERTY()
		int Score = 7;

		UPROPERTY()
		TArray<FName> Tags;

		UCompilerDefaultsCarrier()
		{
			Score = 21;
			Tags.Add(FName("Alpha"));
		}
	}
	)"));

		if (!this->Assert.IsTrue(bCompiled, TEXT("Fallback compiler validation should compile property default input")))
		{
			return;
		}

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UCompilerDefaultsCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Generated class should exist for property default input")))
		{
			return;
		}

		UObject* DefaultObject = GeneratedClass->GetDefaultObject();
		if (!this->Assert.IsNotNull(DefaultObject, TEXT("Generated class default object should exist")))
		{
			return;
		}

		FIntProperty* ScoreProperty = FindFProperty<FIntProperty>(GeneratedClass, TEXT("Score"));
		if (!this->Assert.IsNotNull(ScoreProperty, TEXT("Generated Score property should exist")))
		{
			return;
		}

		const int32 ScoreValue = ScoreProperty->GetPropertyValue_InContainer(DefaultObject);
		ASSERT_THAT(AreEqual(21, ScoreValue, TEXT("Generated default object should materialize overridden int default")));
	}
	}

	TEST_METHOD(GeneratedClassConsistency)
	{
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler end-to-end fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
	{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Runtime,
			TEXT("CompilerGeneratedClassConsistency"),
			TEXT("CompilerGeneratedClassConsistency.as"),
			TEXT(R"(
	UCLASS(Abstract, BlueprintType)
	class UCompilerConsistencyCarrier : UObject
	{
		UPROPERTY()
		int Score;

		UFUNCTION()
		int GetScore()
		{
			return Score;
		}
	}
	)"));

		if (!this->Assert.IsTrue(bCompiled, TEXT("Generated class consistency input should compile")))
		{
			return;
		}

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UCompilerConsistencyCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Generated consistency class should exist")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(GeneratedClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Generated consistency class should preserve abstract flag")));
		ASSERT_THAT(IsNotNull(FindFProperty<FProperty>(GeneratedClass, TEXT("Score")), TEXT("Generated consistency class should expose Score property")));
		ASSERT_THAT(IsNotNull(FindGeneratedFunction(GeneratedClass, TEXT("GetScore")), TEXT("Generated consistency class should expose GetScore function")));
	}
	}

	TEST_METHOD(EnumAvailability)
	{
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler end-to-end fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
	{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Runtime,
			TEXT("CompilerEnumAvailability"),
			TEXT("CompilerEnumAvailability.as"),
			TEXT(R"(
	UENUM(BlueprintType)
	enum class ECompilerAvailabilityState : uint16
	{
		Alpha,
		Beta = 4,
		Gamma
	}
	)"));

		if (!this->Assert.IsTrue(bCompiled, TEXT("Enum availability input should compile")))
		{
			return;
		}

		const TSharedPtr<FAngelscriptEnumDesc> EnumDesc = Engine.GetEnum(TEXT("ECompilerAvailabilityState"));
		if (!this->Assert.IsTrue(EnumDesc.IsValid(), TEXT("Compiled enum metadata should be registered")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(3, EnumDesc->ValueNames.Num(), TEXT("Compiled enum should have 3 declared values")));
		ASSERT_THAT(AreEqual(4, static_cast<int32>(EnumDesc->EnumValues[1]), TEXT("Beta should have explicit value 4")));
	}
	}

	TEST_METHOD(ClassLikeReflectionShape)
	{
        FCurrentCompilerSurfaceRuntime Runtime(*TestRunner);auto* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compiler end-to-end fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
	{ FAngelscriptEngineScope _AutoEngineScope(Engine);
		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Runtime,
			TEXT("CompilerClassLikeReflectionShape"),
			TEXT("CompilerClassLikeReflectionShape.as"),
			TEXT(R"(
	UCLASS()
	class UCompilerClassLikeShapeCarrier : UObject
	{
		UFUNCTION()
		UClass EchoPlainClass(UClass Value)
		{
			return Value;
		}

		UFUNCTION()
		TSubclassOf<AActor> EchoActorClass(TSubclassOf<AActor> Value)
		{
			return Value;
		}

		UFUNCTION()
		TSoftClassPtr<AActor> EchoSoftActorClass(TSoftClassPtr<AActor> Value)
		{
			return Value;
		}
	}
	)"));

		if (!this->Assert.IsTrue(bCompiled, TEXT("Class-like reflection shape input should compile")))
		{
			return;
		}

		UClass* GeneratedClass = FindGeneratedClass(&Engine, TEXT("UCompilerClassLikeShapeCarrier"));
		if (!this->Assert.IsNotNull(GeneratedClass, TEXT("Generated class should exist for class-like reflection shape input")))
		{
			return;
		}

		UFunction* EchoPlainClass = FindGeneratedFunction(GeneratedClass, TEXT("EchoPlainClass"));
		UFunction* EchoActorClass = FindGeneratedFunction(GeneratedClass, TEXT("EchoActorClass"));
		UFunction* EchoSoftActorClass = FindGeneratedFunction(GeneratedClass, TEXT("EchoSoftActorClass"));
		if (!this->Assert.IsNotNull(EchoPlainClass, TEXT("EchoPlainClass should exist")) ||
			!this->Assert.IsNotNull(EchoActorClass, TEXT("EchoActorClass should exist")) ||
			!this->Assert.IsNotNull(EchoSoftActorClass, TEXT("EchoSoftActorClass should exist")))
		{
			return;
		}

		ASSERT_THAT(IsNotNull(CastField<FClassProperty>(EchoPlainClass->GetReturnProperty()), TEXT("Plain class return should materialize as FClassProperty")));
		ASSERT_THAT(IsNotNull(CastField<FClassProperty>(FindFProperty<FProperty>(EchoPlainClass, TEXT("Value"))), TEXT("Plain class parameter should materialize as FClassProperty")));

		FClassProperty* ActorReturnProperty = CastField<FClassProperty>(EchoActorClass->GetReturnProperty());
		FClassProperty* ActorParamProperty = CastField<FClassProperty>(FindFProperty<FProperty>(EchoActorClass, TEXT("Value")));
		if (!this->Assert.IsNotNull(ActorReturnProperty, TEXT("Subclass return should materialize as FClassProperty")) ||
			!this->Assert.IsNotNull(ActorParamProperty, TEXT("Subclass parameter should materialize as FClassProperty")))
		{
			return;
		}
		ASSERT_THAT(IsTrue(ActorReturnProperty->MetaClass == AActor::StaticClass(), TEXT("Subclass return MetaClass should be AActor")));
		ASSERT_THAT(IsTrue(ActorParamProperty->MetaClass == AActor::StaticClass(), TEXT("Subclass parameter MetaClass should be AActor")));

		FSoftClassProperty* SoftReturnProperty = CastField<FSoftClassProperty>(EchoSoftActorClass->GetReturnProperty());
		FSoftClassProperty* SoftParamProperty = CastField<FSoftClassProperty>(FindFProperty<FProperty>(EchoSoftActorClass, TEXT("Value")));
		if (!this->Assert.IsNotNull(SoftReturnProperty, TEXT("Soft class return should materialize as FSoftClassProperty")) ||
			!this->Assert.IsNotNull(SoftParamProperty, TEXT("Soft class parameter should materialize as FSoftClassProperty")))
		{
			return;
		}
		ASSERT_THAT(IsTrue(SoftReturnProperty->MetaClass == AActor::StaticClass(), TEXT("Soft class return MetaClass should be AActor")));
		ASSERT_THAT(IsTrue(SoftParamProperty->MetaClass == AActor::StaticClass(), TEXT("Soft class parameter MetaClass should be AActor")));
	}
	}
};
}
#endif
