#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptUFunctionDiagnosticsTests
{
    struct FCandidate
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-diagnostics")/Id);
        FAngelscriptEngine Runtime;
        bool Written=false;
        bool Start(const FString& Source,const TCHAR* Filename)
        {
            Written=IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename));
            if(!Written)return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionDiagnostics_")+Id;
            Runtime.Start(Request);return Runtime.IsReady();
        }
    };
    struct FInvalidUFunctionCase
    {
        const TCHAR* Label;
        FName ModuleName;
        const TCHAR* Filename;
        FString ScriptSource;
        const TCHAR* ExpectedDiagnostic;
    };
    UFunction* FindFunctionForTest(UClass* Class,const TCHAR* Name)
    {return Class?Class->FindFunctionByName(FName(Name)):nullptr;}

struct FBindFixture_RuntimeUFunctionDiagnosticsTests_UFunctionDiagnostics_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void VerifyInvalid(const FInvalidUFunctionCase& InvalidCase)
    {
        FCandidate Candidate;
        const bool bCompiled=Candidate.Start(InvalidCase.ScriptSource,InvalidCase.Filename);
        ASSERT_THAT(IsTrue(Candidate.Written,TEXT("Each original invalid script must be written to disk")));
        TestRunner->AddInfo(FString::Printf(TEXT("Old UFUNCTION rejection [%s] State=%d Diagnostic=%s"),InvalidCase.Label,static_cast<int32>(Candidate.Runtime.GetState()),*Candidate.Runtime.GetDiagnostic()));
			const FString CompileMessage = FString::Printf(TEXT("%s should fail to compile"), InvalidCase.Label);
			ASSERT_THAT(IsFalse(bCompiled,
				*CompileMessage));
			const FString ResultMessage = FString::Printf(TEXT("%s should surface a compile error result"), InvalidCase.Label);
			ASSERT_THAT(AreEqual(EAngelscriptEngineState::Failed, Candidate.Runtime.GetState(),
				*ResultMessage));
			const FString DiagnosticMessage = FString::Printf(TEXT("%s should report expected diagnostic: %s"), InvalidCase.Label, InvalidCase.ExpectedDiagnostic);
			ASSERT_THAT(IsTrue(Candidate.Runtime.GetDiagnostic().Contains(InvalidCase.ExpectedDiagnostic),
				*DiagnosticMessage));
        ASSERT_THAT(AreEqual(1,Candidate.Runtime.GetDiscoveredSourceCount()));
        ASSERT_THAT(AreEqual(0,Candidate.Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(Candidate.Runtime.GetScriptEngine()));
    }
    // Complete retained matrix: 24 invalid scripts and the positive const override boundary.
    void RunInvalidRange(int32 BeginIndex, int32 EndIndex)
    {
        TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,12);
		const FInvalidUFunctionCase InvalidCases[] = {
			{
				TEXT("global BlueprintEvent"),
				TEXT("ASCoverageUFunction_InvalidGlobalBlueprintEvent"),
				TEXT("ASCoverageUFunctionInvalidGlobalBlueprintEvent.as"),
				TEXT(R"AS(
				UFUNCTION(BlueprintEvent)
				int BadGlobalEvent()
				{
					return 1;
				}
				)AS"),
				TEXT("Global UFUNCTION() BadGlobalEvent may not be marked BlueprintEvent.")
			},
			{
				TEXT("global BlueprintOverride"),
				TEXT("ASCoverageUFunction_InvalidGlobalBlueprintOverride"),
				TEXT("ASCoverageUFunctionInvalidGlobalBlueprintOverride.as"),
				TEXT(R"AS(
				UFUNCTION(BlueprintOverride)
				void BadGlobalOverride()
				{
				}
				)AS"),
				TEXT("Global UFUNCTION() BadGlobalOverride may not be BlueprintOverride.")
			},
			{
				TEXT("USTRUCT member UFUNCTION"),
				TEXT("ASCoverageUFunction_InvalidStructMemberFunction"),
				TEXT("ASCoverageUFunctionInvalidStructMemberFunction.as"),
				TEXT(R"AS(
				USTRUCT()
				struct FBadFunctionStruct
				{
					UFUNCTION()
					int BadMember()
					{
						return 1;
					}
				}
				)AS"),
				TEXT("Structs may not have any UFUNCTION()s.")
			},
			{
				TEXT("BlueprintEvent and BlueprintOverride conflict"),
				TEXT("ASCoverageUFunction_InvalidEventOverrideConflict"),
				TEXT("ASCoverageUFunctionInvalidEventOverrideConflict.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionConflictActor : AActor
				{
					UFUNCTION(BlueprintEvent, BlueprintOverride)
					void Conflict()
					{
					}
				}
				)AS"),
				TEXT("UFUNCTION() Conflict cannot be both BlueprintEvent and BlueprintOverride.")
			},
			{
				TEXT("network BlueprintOverride conflict"),
				TEXT("ASCoverageUFunction_InvalidNetBlueprintOverride"),
				TEXT("ASCoverageUFunctionInvalidNetBlueprintOverride.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionNetOverrideConflictActor : AActor
				{
					UFUNCTION(Server, BlueprintOverride)
					void Conflict()
					{
					}
				}
				)AS"),
				TEXT("UFUNCTION() Conflict cannot be both BlueprintEvent and BlueprintOverride.")
			},
			{
				TEXT("WithValidation without RPC endpoint"),
				TEXT("ASCoverageUFunction_InvalidValidationWithoutEndpoint"),
				TEXT("ASCoverageUFunctionInvalidValidationWithoutEndpoint.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionValidationWithoutEndpointActor : AActor
				{
					UFUNCTION(WithValidation)
					void ValidateOnly()
					{
					}
				}
				)AS"),
				TEXT("UFUNCTION() ValidateOnly has the WithValidation property without the Server or Client property!")
			},
			{
				TEXT("static network specifier"),
				TEXT("ASCoverageUFunction_InvalidStaticNetworkSpecifier"),
				TEXT("ASCoverageUFunctionInvalidStaticNetworkSpecifier.as"),
				TEXT(R"AS(
				UFUNCTION(Server)
				void StaticServerAction()
				{
				}
				)AS"),
				TEXT("Static UFUNCTION()s cannot use network specifiers")
			},
			{
				TEXT("BlueprintPure without return or out parameter"),
				TEXT("ASCoverageUFunction_InvalidPureWithoutResult"),
				TEXT("ASCoverageUFunctionInvalidPureWithoutResult.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionPureWithoutResultActor : AActor
				{
					UFUNCTION(BlueprintPure)
					void PureWithoutResult()
					{
					}
				}
				)AS"),
				TEXT("BlueprintPure method PureWithoutResult in class ACoverageUFunctionPureWithoutResultActor must have return value.")
			},
			{
				TEXT("BlueprintOverride missing parent event"),
				TEXT("ASCoverageUFunction_InvalidMissingOverrideParent"),
				TEXT("ASCoverageUFunctionInvalidMissingOverrideParent.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionMissingOverrideBaseActor : AActor
				{
				}

				UCLASS()
				class ACoverageUFunctionMissingOverrideChildActor : ACoverageUFunctionMissingOverrideBaseActor
				{
					UFUNCTION(BlueprintOverride)
					void MissingOverride()
					{
					}
				}
				)AS"),
				TEXT("BlueprintOverride method MissingOverride in class ACoverageUFunctionMissingOverrideChildActor does not exist in superclass ACoverageUFunctionMissingOverrideBaseActor.")
			},
			{
				TEXT("BlueprintOverride parent is not event"),
				TEXT("ASCoverageUFunction_InvalidOverrideNonEventParent"),
				TEXT("ASCoverageUFunctionInvalidOverrideNonEventParent.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionNonEventBaseActor : AActor
				{
					UFUNCTION(BlueprintCallable)
					void NotAnEvent()
					{
					}
				}

				UCLASS()
				class ACoverageUFunctionNonEventChildActor : ACoverageUFunctionNonEventBaseActor
				{
					UFUNCTION(BlueprintOverride)
					void NotAnEvent()
					{
					}
				}
				)AS"),
				TEXT("BlueprintOverride method NotAnEvent in class ACoverageUFunctionNonEventChildActor is not marked BlueprintEvent in superclass ACoverageUFunctionNonEventBaseActor.")
			},
			{
				TEXT("BlueprintCallable parent signature mismatch"),
				TEXT("ASCoverageUFunction_InvalidCallableParentSignature"),
				TEXT("ASCoverageUFunctionInvalidCallableParentSignature.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionCallableMismatchBaseActor : AActor
				{
					UFUNCTION(BlueprintCallable)
					int ComputeValue(int Value)
					{
						return Value;
					}
				}

				UCLASS()
				class ACoverageUFunctionCallableMismatchChildActor : ACoverageUFunctionCallableMismatchBaseActor
				{
					UFUNCTION(BlueprintCallable)
					int ComputeValue(FString Value)
					{
						return Value.Len();
					}
				}
				)AS"),
				TEXT("BlueprintCallable method ComputeValue in class ACoverageUFunctionCallableMismatchChildActor is specified in superclass ACoverageUFunctionCallableMismatchBaseActor with a different signature.")
			},
			{
				TEXT("duplicate UFUNCTION name overload"),
				TEXT("ASCoverageUFunction_InvalidDuplicateName"),
				TEXT("ASCoverageUFunctionInvalidDuplicateName.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionDuplicateNameActor : AActor
				{
					UFUNCTION()
					void Duplicate()
					{
					}

					UFUNCTION()
					void Duplicate(int Value)
					{
					}
				}
				)AS"),
				TEXT("Multiple methods with name Duplicate in class ACoverageUFunctionDuplicateNameActor found. UFUNCTION()s must have unique names.")
			},
			{
				TEXT("UFUNCTION return reference unsupported"),
				TEXT("ASCoverageUFunction_InvalidReferenceReturn"),
				TEXT("ASCoverageUFunctionInvalidReferenceReturn.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionReferenceReturnActor : AActor
				{
					UPROPERTY()
					int StoredValue = 7;

					UFUNCTION()
					int& ReturnStoredValueRef()
					{
						return StoredValue;
					}
				}
				)AS"),
				TEXT("UFUNCTIONs cannot return references, function ReturnStoredValueRef in class ACoverageUFunctionReferenceReturnActor")
			},
			{
				TEXT("BlueprintOverride signature mismatch"),
				TEXT("ASCoverageUFunction_InvalidOverrideSignature"),
				TEXT("ASCoverageUFunctionInvalidOverrideSignature.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionMismatchBaseActor : AActor
				{
					UFUNCTION(BlueprintEvent)
					int ComputeValue(int Value)
					{
						return Value + 1;
					}
				}

				UCLASS()
				class ACoverageUFunctionMismatchChildActor : ACoverageUFunctionMismatchBaseActor
				{
					UFUNCTION(BlueprintOverride)
					int ComputeValue(FString Value)
					{
						return Value.Len();
					}
				}
				)AS"),
				TEXT("BlueprintOverride method ComputeValue in class ACoverageUFunctionMismatchChildActor does not match signature of event declared in superclass ACoverageUFunctionMismatchBaseActor.")
			},
			{
				TEXT("WithValidation missing companion"),
				TEXT("ASCoverageUFunction_InvalidMissingValidateCompanion"),
				TEXT("ASCoverageUFunctionInvalidMissingValidateCompanion.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionMissingValidateActor : AActor
				{
					ACoverageUFunctionMissingValidateActor()
					{
						SetReplicates(true);
					}

					UFUNCTION(Server, WithValidation)
					void ServerMissingValidate(int Value)
					{
					}
				}
				)AS"),
				TEXT("UFUNCTION() ServerMissingValidate in class ACoverageUFunctionMissingValidateActor is marked as WithValidate but no _Validate function provided! Is it marked as UFUNCTION()?")
			},
			{
				TEXT("WithValidation non-bool companion"),
				TEXT("ASCoverageUFunction_InvalidValidateReturn"),
				TEXT("ASCoverageUFunctionInvalidValidateReturn.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionBadValidateReturnActor : AActor
				{
					ACoverageUFunctionBadValidateReturnActor()
					{
						SetReplicates(true);
					}

					UFUNCTION(Server, WithValidation)
					void ServerBadValidateReturn(int Value)
					{
					}

					UFUNCTION()
					int ServerBadValidateReturn_Validate(int Value)
					{
						return Value;
					}
				}
				)AS"),
				TEXT("UFUNCTION() ServerBadValidateReturn in class ACoverageUFunctionBadValidateReturnActor has a _Validate function that is returning a non-bool!")
			},
			{
				TEXT("WithValidation companion parameter mismatch"),
				TEXT("ASCoverageUFunction_InvalidValidateParameters"),
				TEXT("ASCoverageUFunctionInvalidValidateParameters.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionBadValidateParamsActor : AActor
				{
					ACoverageUFunctionBadValidateParamsActor()
					{
						SetReplicates(true);
					}

					UFUNCTION(Server, WithValidation)
					void ServerBadValidateParams(int Value)
					{
					}

					UFUNCTION()
					bool ServerBadValidateParams_Validate(FString Value)
					{
						return !Value.IsEmpty();
					}
				}
				)AS"),
				TEXT("UFUNCTION() ServerBadValidateParams in class ACoverageUFunctionBadValidateParamsActor has a _Validate function but the parameters don't match!")
			},
			{
				TEXT("unknown function specifier"),
				TEXT("ASCoverageUFunction_InvalidUnknownSpecifier"),
				TEXT("ASCoverageUFunctionInvalidUnknownSpecifier.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionUnknownSpecifierActor : AActor
				{
					UFUNCTION(DefinitelyUnknownSpecifier)
					void UnknownSpecifier()
					{
					}
				}
				)AS"),
				TEXT("Unknown function specifier DefinitelyUnknownSpecifier on method ACoverageUFunctionUnknownSpecifierActor::UnknownSpecifier.")
			},
			{
				TEXT("Haze NetFunction specifier"),
				TEXT("ASCoverageUFunction_InvalidHazeNetFunctionSpecifier"),
				TEXT("ASCoverageUFunctionInvalidHazeNetFunctionSpecifier.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionHazeNetFunctionActor : AActor
				{
					UFUNCTION(NetFunction)
					void HazeNetFunction()
					{
					}
				}
				)AS"),
				TEXT("Unknown function specifier NetFunction on method ACoverageUFunctionHazeNetFunctionActor::HazeNetFunction.")
			},
			{
				TEXT("Haze CrumbFunction specifier"),
				TEXT("ASCoverageUFunction_InvalidHazeCrumbFunctionSpecifier"),
				TEXT("ASCoverageUFunctionInvalidHazeCrumbFunctionSpecifier.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionHazeCrumbFunctionActor : AActor
				{
					UFUNCTION(CrumbFunction)
					void HazeCrumbFunction()
					{
					}
				}
				)AS"),
				TEXT("Unknown function specifier CrumbFunction on method ACoverageUFunctionHazeCrumbFunctionActor::HazeCrumbFunction.")
			},
			{
				TEXT("Haze DevFunction specifier"),
				TEXT("ASCoverageUFunction_InvalidHazeDevFunctionSpecifier"),
				TEXT("ASCoverageUFunctionInvalidHazeDevFunctionSpecifier.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionHazeDevFunctionActor : AActor
				{
					UFUNCTION(DevFunction)
					void HazeDevFunction()
					{
					}
				}
				)AS"),
				TEXT("Unknown function specifier DevFunction on method ACoverageUFunctionHazeDevFunctionActor::HazeDevFunction.")
			},
			{
				TEXT("BlueprintCallable collides with native non-event"),
				TEXT("ASCoverageUFunction_InvalidNativeCallableCollision"),
				TEXT("ASCoverageUFunctionInvalidNativeCallableCollision.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionNativeCollisionActor : AActor
				{
					UFUNCTION(BlueprintCallable)
					void SetActorHiddenInGame(bool bNewHidden)
					{
					}
				}
				)AS"),
				TEXT("BlueprintCallable method SetActorHiddenInGame in class ACoverageUFunctionNativeCollisionActor already specified in superclass AActor.")
			},
			{
				TEXT("BlueprintEvent already specified in AS superclass"),
				TEXT("ASCoverageUFunction_InvalidDuplicateBlueprintEventParent"),
				TEXT("ASCoverageUFunctionInvalidDuplicateBlueprintEventParent.as"),
				TEXT(R"AS(
				UCLASS()
				class ACoverageUFunctionParentEventBaseActor : AActor
				{
					UFUNCTION(BlueprintEvent)
					int ComputeParentEvent(int Value)
					{
						return Value + 1;
					}
				}

				UCLASS()
				class ACoverageUFunctionParentEventChildActor : ACoverageUFunctionParentEventBaseActor
				{
					UFUNCTION(BlueprintEvent)
					int ComputeParentEvent(int Value)
					{
						return Value + 2;
					}
				}
				)AS"),
				TEXT(":cannot-override-final-method")
			},
			{
				TEXT("optional UFUNCTION parameter unsupported"),
				TEXT("ASCoverageUFunction_InvalidOptionalParameter"),
				TEXT("ASCoverageUFunctionInvalidOptionalParameter.as"),
				TEXT(R"AS(
				USTRUCT(BlueprintType)
				struct FUFunctionOptionalParameterPayload
				{
					UPROPERTY()
					int Value = 0;
				}

				UCLASS()
				class ACoverageUFunctionOptionalParameterActor : AActor
				{
					UFUNCTION()
					void AcceptOptional(TOptional<FUFunctionOptionalParameterPayload> Value)
					{
					}
				}
				)AS"),
				TEXT("Unknown or invalid parameter type for parameter Value")
			},
		};
        const int32 Total = UE_ARRAY_COUNT(InvalidCases);
        for (int32 Index = FMath::Max(0, BeginIndex); Index < FMath::Min(Total, EndIndex); ++Index)
        {
            VerifyInvalid(InvalidCases[Index]);
        }
    }

    void ConstOverrideBoundary()
    {
		const FString ConstOverrideBoundarySource = TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionConstBoundaryBaseActor : AActor
			{
				UFUNCTION(BlueprintPure, BlueprintEvent)
				int ReadConstEvent(int Value) const
				{
					return Value;
				}
			}

			UCLASS()
			class ACoverageUFunctionConstBoundaryChildActor : ACoverageUFunctionConstBoundaryBaseActor
			{
				UFUNCTION(BlueprintOverride)
				int ReadConstEvent(int Value)
				{
					return Value + 1;
				}
			}
			)AS");
        FCandidate Candidate;
        const bool Started=Candidate.Start(ConstOverrideBoundarySource,TEXT("ASCoverageUFunctionConstOverrideBoundary.as"));
        if(!Started)TestRunner->AddError(Candidate.Runtime.GetDiagnostic());
        UClass* ConstBoundaryBaseClass=Started?Candidate.Runtime.FindScriptClass(TEXT("ACoverageUFunctionConstBoundaryBaseActor")):nullptr;
		ASSERT_THAT(IsNotNull(ConstBoundaryBaseClass,
			TEXT("non-const AS BlueprintOverride of a const AS BlueprintEvent is currently accepted as a fork boundary")));
		UClass* ConstBoundaryChildClass = Candidate.Runtime.FindScriptClass(TEXT("ACoverageUFunctionConstBoundaryChildActor"));
		ASSERT_THAT(IsNotNull(ConstBoundaryChildClass, TEXT("const-boundary child override class should be generated")));
		if (ConstBoundaryBaseClass != nullptr && ConstBoundaryChildClass != nullptr)
		{
			UFunction* ConstBoundaryBaseFunction = FindFunctionForTest(ConstBoundaryBaseClass, TEXT("ReadConstEvent"));
			UFunction* ConstBoundaryChildFunction = FindFunctionForTest(ConstBoundaryChildClass, TEXT("ReadConstEvent"));
			ASSERT_THAT(IsNotNull(ConstBoundaryBaseFunction, TEXT("const-boundary base event should be generated")));
			ASSERT_THAT(IsNotNull(ConstBoundaryChildFunction, TEXT("const-boundary child override should be generated")));
			if (ConstBoundaryBaseFunction != nullptr && ConstBoundaryChildFunction != nullptr)
			{
				ASSERT_THAT(IsTrue(ConstBoundaryBaseFunction->HasAnyFunctionFlags(FUNC_Const),
					TEXT("const-boundary base BlueprintEvent should retain FUNC_Const")));
				ASSERT_THAT(IsTrue(ConstBoundaryChildFunction->HasAnyFunctionFlags(FUNC_Const),
					TEXT("current fork accepts the child override and preserves FUNC_Const on the generated child UFunction")));
				ASSERT_THAT(AreEqual(static_cast<UStruct*>(ConstBoundaryBaseFunction), ConstBoundaryChildFunction->GetSuperStruct(),
					TEXT("const-boundary child override should still chain to the parent UFunction")));
			}
		}
		TestRunner->AddInfo(TEXT("Old UFUNCTION const boundary published with inherited const flags and parent UFunction chain."));
        Candidate.Runtime.Stop();
	}
};

TEST_CASE("AngelscriptBind.Bindings.UFunctionDiagnostics.UnsupportedUFunctionShapeDiagnostics_Part1", "[Bindings][UFunctionDiagnostics]")
{
	FBindFixture_RuntimeUFunctionDiagnosticsTests_UFunctionDiagnostics_0 FixtureInstance;
	FixtureInstance.RunInvalidRange(0, 6);
}
TEST_CASE("AngelscriptBind.Bindings.UFunctionDiagnostics.UnsupportedUFunctionShapeDiagnostics_Part2", "[Bindings][UFunctionDiagnostics]")
{
	FBindFixture_RuntimeUFunctionDiagnosticsTests_UFunctionDiagnostics_0 FixtureInstance;
	FixtureInstance.RunInvalidRange(6, 12);
}
TEST_CASE("AngelscriptBind.Bindings.UFunctionDiagnostics.UnsupportedUFunctionShapeDiagnostics_Part3", "[Bindings][UFunctionDiagnostics]")
{
	FBindFixture_RuntimeUFunctionDiagnosticsTests_UFunctionDiagnostics_0 FixtureInstance;
	FixtureInstance.RunInvalidRange(12, 18);
}
TEST_CASE("AngelscriptBind.Bindings.UFunctionDiagnostics.UnsupportedUFunctionShapeDiagnostics_Part4", "[Bindings][UFunctionDiagnostics]")
{
	FBindFixture_RuntimeUFunctionDiagnosticsTests_UFunctionDiagnostics_0 FixtureInstance;
	FixtureInstance.RunInvalidRange(18, 24);
}
TEST_CASE("AngelscriptBind.Bindings.UFunctionDiagnostics.ConstOverrideBoundary", "[Bindings][UFunctionDiagnostics]")
{
	FBindFixture_RuntimeUFunctionDiagnosticsTests_UFunctionDiagnostics_0 FixtureInstance;
	FixtureInstance.ConstOverrideBoundary();
}

}
#endif
