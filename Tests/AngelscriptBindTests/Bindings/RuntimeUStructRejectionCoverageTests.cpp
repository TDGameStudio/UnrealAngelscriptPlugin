#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeUStructRejectionCoverageTests_UStructRejectionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    static bool CompileAndExpectFailure(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        const TCHAR* ModuleName, const FString& Source, const TCHAR* Label,
        TArrayView<const FString> ExpectedDiagnosticFragments)
    {
        Test.AddInfo(Label);
        FCompileObservation Observation;
        const bool bCompiled = Runtime.Compile(FName(ModuleName), FString(ModuleName) + TEXT(".as"), Source, Observation);
        bool bPassed = Test.TestFalse(*FString::Printf(TEXT("%s should fail to compile as an explicit binding boundary"), Label), bCompiled);
        bPassed &= Test.TestEqual(*FString::Printf(TEXT("%s compile result should be Error"), Label), Observation.CompileResult, ECompileResult::Error);
        bPassed &= Test.TestEqual(TEXT("Rejected source must publish no compiled module"), Observation.CompiledModuleCount, 0);
        bPassed &= Test.TestTrue(TEXT("The actual source must reach the new preprocessor"), Observation.bUsedPreprocessor);
        for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
        {
            const bool bFound = Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
            {
                return Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedFragment);
            });
            bPassed &= Test.TestTrue(*FString::Printf(TEXT("%s diagnostics should contain '%s'"), Label, *ExpectedFragment), bFound);
        }
        if (Runtime.CompiledOwner)
        {
            bPassed &= Test.TestFalse(TEXT("Rejected source must leave the new Runtime unready"), Runtime.CompiledOwner->IsReady());
            bPassed &= Test.TestEqual(TEXT("Rejected source releases its owned SDK"),
                Runtime.CompiledOwner->GetNativeEngineReleaseCount(), Runtime.CompiledOwner->GetNativeEngineCreateCount());
        }
        Runtime.StopCompiled();
        return bPassed;
    }

	void UStructUnsupportedSpecifiers()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		TArray<FString> AtomicDiagnostics;
		AtomicDiagnostics.Add(TEXT("Unknown class specifier Atomic"));
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUStruct_AtomicUnsupported"),
			TEXT(R"AS(
			USTRUCT(Atomic)
			struct FAtomicStruct
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS"),
			TEXT("USTRUCT(Atomic) should remain an explicit unsupported script-side boundary"),
			MakeArrayView(AtomicDiagnostics))));

		TArray<FString> ImmutableDiagnostics;
		ImmutableDiagnostics.Add(TEXT("Unknown class specifier Immutable"));
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUStruct_ImmutableUnsupported"),
			TEXT(R"AS(
			USTRUCT(Immutable)
			struct FImmutableStruct
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS"),
			TEXT("USTRUCT(Immutable) should remain an explicit unsupported script-side boundary"),
			MakeArrayView(ImmutableDiagnostics))));

		TArray<FString> NoExportDiagnostics;
		NoExportDiagnostics.Add(TEXT("Unknown class specifier NoExport"));
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUStruct_NoExportUnsupported"),
			TEXT(R"AS(
			USTRUCT(NoExport)
			struct FNoExportStruct
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS"),
			TEXT("USTRUCT(NoExport) should remain an explicit unsupported script-side boundary"),
			MakeArrayView(NoExportDiagnostics))));
	}

	void UStructUnsupportedBoundaryInventory()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		struct FBoundaryCase
		{
			const TCHAR* ModuleName;
			const TCHAR* Label;
			FString Source;
			TArray<FString> ExpectedDiagnostics;
		};

		const FBoundaryCase Cases[] = {
			{
				TEXT("ASCoverageUStruct_PropertyBagBoundary"),
				TEXT("FInstancedPropertyBag and FPropertyBag should remain unsupported boundaries"),
				TEXT(R"AS(
				USTRUCT()
				struct FPropertyBagBoundary
				{
					FInstancedPropertyBag Foo;
					FPropertyBag Bar;
				}
				)AS"),
				{}
			},
			{
				TEXT("ASCoverageUStruct_NativeMakeBreakBoundary"),
				TEXT("HasNativeMake and HasNativeBreak should remain unsupported boundaries"),
				TEXT(R"AS(
				USTRUCT(HasNativeMake = "MakeBoundary", HasNativeBreak = "BreakBoundary")
				struct FNativeMakeBreakBoundary
				{
					int Value = 0;
				}
				)AS"),
				{
					TEXT("Unknown class specifier HasNativeMake"),
					TEXT("Unknown class specifier HasNativeBreak")
				}
			},
			{
				TEXT("ASCoverageUStruct_SerializeBoundary"),
				TEXT("USTRUCT Serialize should remain an unsupported boundary"),
				TEXT(R"AS(
				USTRUCT()
				struct FSerializeBoundary
				{
					void Serialize(FArchive& Ar)
					{
					}
				}
				)AS"),
				{}
			},
			{
				TEXT("ASCoverageUStruct_NetSerializeBoundary"),
				TEXT("USTRUCT NetSerialize should remain an unsupported boundary"),
				TEXT(R"AS(
				USTRUCT()
				struct FNetSerializeBoundary
				{
					bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
					{
						return false;
					}
				}
				)AS"),
				{}
			},
			{
				TEXT("ASCoverageUStruct_StaticMemberBoundary"),
				TEXT("USTRUCT static fields should remain an unsupported boundary"),
				TEXT(R"AS(
				USTRUCT()
				struct FStaticMemberBoundary
				{
					static int Value;
				}
				)AS"),
				{}
			}
		};

		for (const FBoundaryCase& Case : Cases)
		{
			ASSERT_THAT(IsTrue(CompileAndExpectFailure(
				*TestRunner,
				Runtime,
				Case.ModuleName,
				Case.Source,
				Case.Label,
				MakeArrayView(Case.ExpectedDiagnostics))));
		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.UStructRejectionCoverage.UStructUnsupportedSpecifiers", "[Bindings][UStructRejectionCoverage]")
{
	FBindFixture_RuntimeUStructRejectionCoverageTests_UStructRejectionCoverage_0 FixtureInstance;
	FixtureInstance.UStructUnsupportedSpecifiers();
}
TEST_CASE("AngelscriptBind.Bindings.UStructRejectionCoverage.UStructUnsupportedBoundaryInventory", "[Bindings][UStructRejectionCoverage]")
{
	FBindFixture_RuntimeUStructRejectionCoverageTests_UStructRejectionCoverage_0 FixtureInstance;
	FixtureInstance.UStructUnsupportedBoundaryInventory();
}


#endif
