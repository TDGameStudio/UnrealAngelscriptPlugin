#include "CQTest.h"

#include "RuntimePreprocessorTestUtils.h"
#include "Core/AngelscriptType.h"
#include "Binds/Helper_ToString.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AuxiliaryBindingCoveragePrivate
{
	static void AppendAuxiliaryMarker(void*, FString& OutString)
	{
		OutString += TEXT("Auxiliary");
	}

	static FString MakeAuxiliaryName()
	{
		return FString::Printf(
			TEXT("FAuxiliary_%s"),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8));
	}

	static bool ContainsToStringContribution(
		const TArray<FToStringType>& Contributions,
		const FString& TypeName)
	{
		return Contributions.ContainsByPredicate([&TypeName](const FToStringType& Contribution)
		{
			return Contribution.TypeName == TypeName;
		});
	}
    struct FCurrentAuxiliaryRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentAuxiliaryRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int AuxiliaryHostSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };
TEST_CLASS_WITH_FLAGS(AuxiliaryBindingCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
public:
	TEST_METHOD(ToStringContributionRequiresAndUsesAnExplicitTarget)
	{
		FCurrentAuxiliaryRuntime RuntimeA(*TestRunner);
		FAngelscriptEngine* EngineA=RuntimeA.Start(TEXT("ASAuxiliaryA"));
		FCurrentAuxiliaryRuntime RuntimeB(*TestRunner);
		FAngelscriptEngine* EngineB=RuntimeB.Start(TEXT("ASAuxiliaryB"));
		ASSERT_THAT(IsTrue(
			EngineA!=nullptr && EngineB!=nullptr,
			TEXT("Both auxiliary-store engines should be created")));

		FAngelscriptBinds BindsA(*EngineA);
		FAngelscriptBinds BindsB(*EngineB);
		const FString TypeName = MakeAuxiliaryName();
		const int32 CountA = BindsA.GetTargetToStringList().Num();
		const int32 CountB = BindsB.GetTargetToStringList().Num();

		FToStringHelper::Register(BindsA, TypeName, &AppendAuxiliaryMarker);

		ASSERT_THAT(AreEqual(
			CountA + 1,
			BindsA.GetTargetToStringList().Num(),
			TEXT("The explicit formatter contribution should be stored in engine A")));
		ASSERT_THAT(AreEqual(
			CountB,
			BindsB.GetTargetToStringList().Num(),
			TEXT("The explicit formatter contribution should not mutate engine B")));
		ASSERT_THAT(IsTrue(
			ContainsToStringContribution(BindsA.GetTargetToStringList(), TypeName),
			TEXT("Engine A should retain the exact explicit formatter contribution")));
		ASSERT_THAT(IsFalse(
			ContainsToStringContribution(BindsB.GetTargetToStringList(), TypeName),
			TEXT("Engine B should not observe engine A's formatter contribution")));
	}

	TEST_METHOD(ToStringHelperHasNoAmbientMutationOrFallbackStore)
	{
		const FString RuntimeDirectory = FPaths::Combine(
			FPaths::ProjectPluginsDir(),
			TEXT("Angelscript/Source/AngelscriptRuntime"));
		FString Header;
		FString Implementation;
		ASSERT_THAT(IsTrue(
			FFileHelper::LoadFileToString(
				Header,
				*FPaths::Combine(RuntimeDirectory, TEXT("Binds/Helper_ToString.h")))
				&& FFileHelper::LoadFileToString(
					Implementation,
					*FPaths::Combine(RuntimeDirectory, TEXT("Binds/Bind_FString.cpp"))),
			TEXT("The ToString helper sources should be readable")));

		ASSERT_THAT(IsFalse(
			Header.Contains(TEXT("Register(const FString& TypeName"))
				|| Header.Contains(TEXT("GetRegisteredTypeCountForTesting"))
				|| Implementation.Contains(TEXT("LegacyToStringList"))
				|| Implementation.Contains(TEXT("TryGetCurrentEngine()")),
			TEXT("ToString binding mutations should require an explicit Binds target")));
	}
};
}
#endif
