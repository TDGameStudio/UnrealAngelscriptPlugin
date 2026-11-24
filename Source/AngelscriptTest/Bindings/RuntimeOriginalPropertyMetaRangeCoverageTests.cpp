#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalPropertyMetaRangeCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
TEST_CLASS_WITH_FLAGS(OriginalPropertyMetaRangeCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static const FProperty* RequireProperty(UClass* ScriptClass, const TCHAR* PropertyName)
	{
		return ScriptClass != nullptr ? ScriptClass->FindPropertyByName(FName(PropertyName)) : nullptr;
	}

	static UFunction* RequireFunction(UClass* ScriptClass, const TCHAR* FunctionName)
	{
		return ScriptClass != nullptr ? FindGeneratedFunction(ScriptClass, FName(FunctionName)) : nullptr;
	}

	static FProperty* RequireFunctionParam(UFunction* Function, const TCHAR* ParamName)
	{
		return Function != nullptr ? FindFProperty<FProperty>(Function, FName(ParamName)) : nullptr;
	}

	static FString GetMetaDataOrEmpty(const FProperty* Property, const TCHAR* Key)
	{
		return Property != nullptr ? Property->GetMetaData(Key) : FString();
	}

	static bool HasMetaData(const FProperty* Property, const TCHAR* Key)
	{
		return Property != nullptr && Property->HasMetaData(Key);
	}

	static bool ExpectPropertyMeta(FAutomationTestBase& Test, UClass* ScriptClass, const TCHAR* PropertyName, const TCHAR* Key, const TCHAR* ExpectedValue)
	{
		FNoDiscardAsserter LocalAssert(Test);
		const FProperty* Property = RequireProperty(ScriptClass, PropertyName);
		if (!LocalAssert.IsNotNull(Property, *FString::Printf(TEXT("%s property should exist"), PropertyName)))
		{
			return false;
		}

		return LocalAssert.AreEqual(
			FString(ExpectedValue),
			GetMetaDataOrEmpty(Property, Key),
			*FString::Printf(TEXT("%s %s meta should be preserved"), PropertyName, Key));
	}

	static bool ExpectPropertyHasMeta(FAutomationTestBase& Test, UClass* ScriptClass, const TCHAR* PropertyName, const TCHAR* Key)
	{
		FNoDiscardAsserter LocalAssert(Test);
		const FProperty* Property = RequireProperty(ScriptClass, PropertyName);
		if (!LocalAssert.IsNotNull(Property, *FString::Printf(TEXT("%s property should exist"), PropertyName)))
		{
			return false;
		}

		return LocalAssert.IsTrue(
			HasMetaData(Property, Key),
			*FString::Printf(TEXT("%s %s meta should be present"), PropertyName, Key));
	}

	static bool ExpectPropertyLacksMeta(FAutomationTestBase& Test, UClass* ScriptClass, const TCHAR* PropertyName, const TCHAR* Key)
	{
		FNoDiscardAsserter LocalAssert(Test);
		const FProperty* Property = RequireProperty(ScriptClass, PropertyName);
		if (!LocalAssert.IsNotNull(Property, *FString::Printf(TEXT("%s property should exist"), PropertyName)))
		{
			return false;
		}

		return LocalAssert.IsTrue(
			GetMetaDataOrEmpty(Property, Key).IsEmpty(),
			*FString::Printf(TEXT("%s should not have %s metadata"), PropertyName, Key));
	}

public:
	TEST_METHOD(ClampMinMaxMeta)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMetaSpecifier_Clamp"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMetaClamp.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMetaClampActor : AActor
			{
				UPROPERTY(meta = (ClampMin = "0", ClampMax = "100"))
				int ClampedInt = 50;

				UPROPERTY(meta = (ClampMin = "0.0", ClampMax = "1.0"))
				float ClampedFloat = 0.5f;

				UPROPERTY(meta = (ClampMin = "-10.0", ClampMax = "10.0"))
				double ClampedDouble = 0.0;

				UPROPERTY(meta = (ClampMin = "0"))
				int OnlyMinInt = 10;

				UPROPERTY(meta = (ClampMax = "255"))
				int OnlyMaxInt = 100;
			}
			)AS")),
			TEXT("ACoverageMetaClampActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Meta clamp actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

#if WITH_EDITOR
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ClampedInt"), TEXT("ClampMin"), TEXT("0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ClampedInt"), TEXT("ClampMax"), TEXT("100"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ClampedFloat"), TEXT("ClampMin"), TEXT("0.0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ClampedFloat"), TEXT("ClampMax"), TEXT("1.0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ClampedDouble"), TEXT("ClampMin"), TEXT("-10.0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ClampedDouble"), TEXT("ClampMax"), TEXT("10.0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("OnlyMinInt"), TEXT("ClampMin"), TEXT("0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyLacksMeta(*TestRunner, ScriptClass, TEXT("OnlyMinInt"), TEXT("ClampMax"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("OnlyMaxInt"), TEXT("ClampMax"), TEXT("255"))));
		ASSERT_THAT(IsTrue(ExpectPropertyLacksMeta(*TestRunner, ScriptClass, TEXT("OnlyMaxInt"), TEXT("ClampMin"))));
#endif
	}

	TEST_METHOD(UIMinMaxMeta)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMetaSpecifier_UIRange"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMetaUIRange.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMetaUIRangeActor : AActor
			{
				UPROPERTY(meta = (UIMin = "0", UIMax = "100"))
				int UIRangedInt = 50;

				UPROPERTY(meta = (UIMin = "0.0", UIMax = "1.0"))
				float UIRangedFloat = 0.5f;

				UPROPERTY(meta = (UIMin = "-180.0", UIMax = "180.0"))
				double UIRangedDouble = 0.0;

				UPROPERTY(meta = (ClampMin = "0", ClampMax = "255", UIMin = "0", UIMax = "100"))
				int ComboRangedInt = 50;
			}
			)AS")),
			TEXT("ACoverageMetaUIRangeActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Meta UI range actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

#if WITH_EDITOR
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("UIRangedInt"), TEXT("UIMin"), TEXT("0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("UIRangedInt"), TEXT("UIMax"), TEXT("100"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("UIRangedFloat"), TEXT("UIMin"), TEXT("0.0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("UIRangedFloat"), TEXT("UIMax"), TEXT("1.0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("UIRangedDouble"), TEXT("UIMin"), TEXT("-180.0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("UIRangedDouble"), TEXT("UIMax"), TEXT("180.0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ComboRangedInt"), TEXT("ClampMin"), TEXT("0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ComboRangedInt"), TEXT("ClampMax"), TEXT("255"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ComboRangedInt"), TEXT("UIMin"), TEXT("0"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("ComboRangedInt"), TEXT("UIMax"), TEXT("100"))));
#endif
	}

	TEST_METHOD(UnitsMeta)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMetaSpecifier_Units"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMetaUnits.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMetaUnitsActor : AActor
			{
				UPROPERTY(meta = (Units = "Degrees"))
				float AngleDegrees = 90.0f;

				UPROPERTY(meta = (Units = "Radians"))
				float AngleRadians = 1.5708f;

				UPROPERTY(meta = (Units = "Centimeters"))
				float DistanceCM = 100.0f;

				UPROPERTY(meta = (Units = "Meters"))
				float DistanceM = 1.0f;

				UPROPERTY(meta = (Units = "Seconds"))
				float TimeSeconds = 5.0f;

				UPROPERTY(meta = (Units = "Milliseconds"))
				float TimeMS = 5000.0f;

				UPROPERTY(meta = (Units = "Percent"))
				float Percentage = 75.0f;

				UPROPERTY(meta = (Units = "kg"))
				float MassKG = 10.0f;
			}
			)AS")),
			TEXT("ACoverageMetaUnitsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Meta units actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

#if WITH_EDITOR
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("AngleDegrees"), TEXT("Units"), TEXT("Degrees"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("AngleRadians"), TEXT("Units"), TEXT("Radians"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("DistanceCM"), TEXT("Units"), TEXT("Centimeters"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("DistanceM"), TEXT("Units"), TEXT("Meters"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("TimeSeconds"), TEXT("Units"), TEXT("Seconds"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("TimeMS"), TEXT("Units"), TEXT("Milliseconds"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("Percentage"), TEXT("Units"), TEXT("Percent"))));
		ASSERT_THAT(IsTrue(ExpectPropertyMeta(*TestRunner, ScriptClass, TEXT("MassKG"), TEXT("Units"), TEXT("kg"))));
#endif
	}
};
}
#endif
