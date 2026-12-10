#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeUhtCoverageTestTypes.h"
#include "Misc/ScopeExit.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeTypeRegistryCoverageTests_TypeRegistryCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
public:
	void AliasAndPropertyFinder()
	{
		AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime(*TestRunner);
		AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
		ASSERT_THAT(IsTrue(Runtime.Compile(TEXT("ASTypeRegistry"),TEXT("ASTypeRegistry.as"),TEXT("int TypeRegistrySeed(){return 1;}"),Observation)));
		FAngelscriptEngine* RuntimeEngine=FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(RuntimeEngine));
		FAngelscriptEngine& Engine=*RuntimeEngine;
		{
		FAngelscriptEngineScope _AutoEngineScope(Engine);
		ON_SCOPE_EXIT
		{
			const TArray<TSharedRef<FAngelscriptModuleDesc>> _ActiveModules = Engine.GetActiveModules();
			for (const TSharedRef<FAngelscriptModuleDesc>& _Module : _ActiveModules)
			{
				Engine.DiscardModule(*_Module->ModuleName);
			}
		};

		const FString AliasName = TEXT("ScoreAlias");
		FProperty* StoredValueProperty = UAngelscriptUhtCoverageTestObject::StaticClass()->FindPropertyByName(TEXT("StoredValue"));
		ASSERT_THAT(IsNotNull(StoredValueProperty,
			TEXT("Type registry alias/property-finder test should find UAngelscriptUhtCoverageTestObject::StoredValue")));

		const TSharedPtr<FAngelscriptType> IntType = FAngelscriptType::GetByAngelscriptTypeName(TEXT("int"));
		ASSERT_THAT(IsNotNull(IntType.Get(),
			TEXT("Type registry alias/property-finder test should resolve the baseline int type")));

		FAngelscriptType::RegisterAlias(AliasName, IntType.ToSharedRef());

		int32 FinderCallCount = 0;
		FAngelscriptType::RegisterTypeFinder(
			[StoredValueProperty, AliasName, &FinderCallCount](FProperty* Property, FAngelscriptTypeUsage& Usage) -> bool
			{
				if (Property != StoredValueProperty)
				{
					return false;
				}

				++FinderCallCount;
				Usage.Type = FAngelscriptType::GetByAngelscriptTypeName(AliasName);
				return Usage.Type.IsValid();
			});

		const TSharedPtr<FAngelscriptType> AliasType = FAngelscriptType::GetByAngelscriptTypeName(AliasName);
		const TSharedPtr<FAngelscriptType> FallbackPropertyType = FAngelscriptType::GetByProperty(StoredValueProperty, false);
		const int32 FinderCallsAfterFallbackLookup = FinderCallCount;

		FinderCallCount = 0;
		const TSharedPtr<FAngelscriptType> FinderPropertyType = FAngelscriptType::GetByProperty(StoredValueProperty, true);
		const int32 FinderCallsAfterFinderLookup = FinderCallCount;

		FinderCallCount = 0;
		const FAngelscriptTypeUsage UsageFromProperty = FAngelscriptTypeUsage::FromProperty(StoredValueProperty);
		const int32 FinderCallsAfterUsageLookup = FinderCallCount;

		ASSERT_THAT(IsTrue(AliasType.Get() == IntType.Get(),
			TEXT("RegisterAlias should resolve the alias name to the baseline int type")));
		ASSERT_THAT(IsTrue(FallbackPropertyType.Get() == IntType.Get(),
			TEXT("GetByProperty(..., false) should keep using the built-in reflected-property fallback")));
		ASSERT_THAT(AreEqual(0, FinderCallsAfterFallbackLookup,
			TEXT("GetByProperty(..., false) should not invoke registered type finders")));
		ASSERT_THAT(IsTrue(FinderPropertyType.Get() == IntType.Get(),
			TEXT("GetByProperty(..., true) should resolve the alias-backed finder result")));
		ASSERT_THAT(AreEqual(1, FinderCallsAfterFinderLookup,
			TEXT("GetByProperty(..., true) should invoke the registered type finder once")));
		ASSERT_THAT(IsTrue(UsageFromProperty.IsValid() && UsageFromProperty.Type.Get() == IntType.Get(),
			TEXT("FromProperty should preserve the alias-backed finder result as a valid usage")));
		ASSERT_THAT(AreEqual(1, FinderCallsAfterUsageLookup,
			TEXT("FromProperty should query the registered type finder exactly once")));
		ASSERT_THAT(IsFalse(UsageFromProperty.bIsConst,
			TEXT("FromProperty should not add const qualifiers for a plain reflected int property")));
		ASSERT_THAT(IsFalse(UsageFromProperty.bIsReference,
			TEXT("FromProperty should not add reference qualifiers for a plain reflected int property")));
		ASSERT_THAT(AreEqual(FString(TEXT("int")), UsageFromProperty.GetAngelscriptDeclaration(),
			TEXT("FromProperty should still render the baseline int declaration")));

		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.TypeRegistryCoverage.AliasAndPropertyFinder", "[Bindings][TypeRegistryCoverage]")
{
	FBindFixture_RuntimeTypeRegistryCoverageTests_TypeRegistryCoverage_0 FixtureInstance;
	FixtureInstance.AliasAndPropertyFinder();
}

#endif
