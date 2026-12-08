#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "angelscript.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeCanonicalNamespaceContractTestsPrivate
{
	struct FContractCompileResult
	{
		FAngelscriptEngine Runtime;
		FString ModuleName;
		FString Diagnostic;
		bool bCompiled = false;

		bool Compile(const TCHAR* InModuleName, const FString& Source)
		{
			ModuleName = InModuleName;
			const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
			const FString Root = FPaths::ConvertRelativePathToFull(
				FPaths::ProjectSavedDir() / TEXT("AgentTemp/canonical-namespace-contracts") / Id);
			if (!IFileManager::Get().MakeDirectory(*Root, true)
				|| !FFileHelper::SaveStringToFile(Source, *(Root / (ModuleName + TEXT(".as")))))
			{
				Diagnostic = TEXT("Failed to write temporary contract test script");
				bCompiled = false;
				return false;
			}

			FAngelscriptEngineStartupRequest Request{ true, true };
			Request.SourceRoots.Add(Root);
			Request.ScriptPackageName = TEXT("/Script/ASCanonicalNsContract_") + Id;
			Runtime.Start(Request);
			bCompiled = Runtime.IsReady();
			Diagnostic = Runtime.GetDiagnostic();
			return bCompiled;
		}
	};

	TEST_CLASS_WITH_FLAGS(CanonicalNamespaceContracts, "Angelscript.UnitTest.Bindings",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
	{
		TEST_METHOD(CanonicalNamespacesCompileAndResolve)
		{
			const FString Source = TEXT(R"AS(
				int VerifyFMathAndKismetMath()
				{
					if (FMath::Abs(-7) != 7)
					{
						return -1;
					}

					float32 SinVal = 0.0f;
					float32 CosVal = 0.0f;
					FMath::SinCos(SinVal, CosVal, 0.0f);
					if (!FMath::IsNearlyEqual(SinVal, 0.0f, 0.001f) || !FMath::IsNearlyEqual(CosVal, 1.0f, 0.001f))
					{
						return -2;
					}

					float32 IntPart = 0.0f;
					const float32 FracPart = FMath::Modf(3.75f, IntPart);
					if (!FMath::IsNearlyEqual(IntPart, 3.0f, 0.001f) || !FMath::IsNearlyEqual(FracPart, 0.75f, 0.001f))
					{
						return -3;
					}

					if (FMath::Wrap(12, 0, 10) != 2)
					{
						return -4;
					}

					if (!FMath::IsNearlyEqual(UKismetMathLibrary::NormalizeToRange(15.0, 10.0, 20.0), 0.5, 0.001))
					{
						return -5;
					}

					if (UKismetStringLibrary::Len("abc") != 3)
					{
						return -6;
					}

					if (!UKismetTextLibrary::TextIsEmpty(FText()))
					{
						return -7;
					}

					if (UBlueprintGameplayTagLibrary::IsGameplayTagValid(FGameplayTag()))
					{
						return -8;
					}

					const FName ProfileName = UCollisionProfile::BlockAllDynamic;
					if (ProfileName != FName("BlockAllDynamic"))
					{
						return -9;
					}

					const FString InitName = UAngelscriptScriptLibrary::GetNameOfGlobalVariableBeingInitialized();
					if (!InitName.IsEmpty())
					{
						return -10;
					}

					return 1;
				}

				bool CheckCanonicalWorldAndUiSurface(
					UWorld World,
					AActor Actor,
					APlayerController Player,
					const TSubclassOf<UUserWidget>& WidgetClass)
				{
					FHitResult Hit;
					const bool bTraced = World.LineTraceSingleByChannel(
						Hit,
						FVector::ZeroVector,
						FVector(100.0, 0.0, 0.0),
						ECollisionChannel::ECC_Visibility);
					const FTimerHandle Handle = UKismetSystemLibrary::SetTimer(Actor, "NoopCallback", 1.0f, false);
					UWidgetBlueprintLibrary::SetInputMode_GameOnly(Player);
					UUserWidget Widget = UWidgetBlueprintStatics::CreateWidget(WidgetClass, Player);
					const bool bLoading = IAssetRegistry::IsLoadingAssets();
					return bTraced || UKismetSystemLibrary::IsValidTimerHandle(Handle) || Widget != nullptr || bLoading;
				}
			)AS");

			FContractCompileResult Result;
			ASSERT_THAT(IsTrue(Result.Compile(TEXT("CanonicalNamespacesPositive"), Source), Result.Diagnostic));
			if (!Result.bCompiled)
			{
				return;
			}

			asIScriptEngine* ScriptEngine = Result.Runtime.GetScriptEngine();
			ASSERT_THAT(IsNotNull(ScriptEngine));
			if (ScriptEngine == nullptr)
			{
				return;
			}

			asIScriptModule* Module = ScriptEngine->GetModule("CanonicalNamespacesPositive");
			ASSERT_THAT(IsNotNull(Module));
			if (Module == nullptr)
			{
				return;
			}

			asIScriptFunction* VerifyFn = Module->GetFunctionByName("VerifyFMathAndKismetMath");
			ASSERT_THAT(IsNotNull(VerifyFn));
			if (VerifyFn == nullptr)
			{
				return;
			}

			FAngelscriptEngineScope Scope(Result.Runtime);
			asIScriptContext* Context = ScriptEngine->CreateContext();
			ON_SCOPE_EXIT
			{
				if (Context != nullptr)
				{
					Context->Release();
				}
			};
			ASSERT_THAT(IsNotNull(Context));
			ASSERT_THAT(IsTrue(Context->Prepare(VerifyFn) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Context->Execute()));
			ASSERT_THAT(AreEqual(1, static_cast<int32>(Context->GetReturnDWord())));
		}

		TEST_METHOD(RemovedAbbreviatedNamespacesFailToCompile)
		{
			struct FNegativeCase
			{
				const TCHAR* Name;
				const TCHAR* Source;
			};

			static const FNegativeCase NegativeCases[] = {
				{ TEXT("MathAbbrev"), TEXT("int Test() { return Math::Abs(-1); }") },
				{ TEXT("FMathRemovedKismetWrapper"), TEXT("double Test() { return FMath::NormalizeToRange(15.0, 10.0, 20.0); }") },
				{ TEXT("SystemLineTrace"), TEXT("bool Test() { FHitResult H; return System::LineTraceSingleByChannel(H, FVector::ZeroVector, FVector(1,0,0), ECollisionChannel::ECC_Visibility); }") },
				{ TEXT("UWorldStaticLineTrace"), TEXT("bool Test() { FHitResult H; return UWorld::LineTraceSingleByChannel(H, FVector::ZeroVector, FVector(1,0,0), ECollisionChannel::ECC_Visibility); }") },
				{ TEXT("SystemSetTimer"), TEXT("FTimerHandle Test(AActor A) { return System::SetTimer(A, \"Cb\", 1.0f, false); }") },
				{ TEXT("SystemLibraryAbbrev"), TEXT("bool Test(FTimerHandle H) { return SystemLibrary::IsValidTimerHandle(H); }") },
				{ TEXT("MathLibraryAbbrev"), TEXT("double Test() { return MathLibrary::NormalizeToRange(15.0, 10.0, 20.0); }") },
				{ TEXT("StringLibraryAbbrev"), TEXT("int Test() { return StringLibrary::Len(\"abc\"); }") },
				{ TEXT("TextLibraryAbbrev"), TEXT("bool Test() { return TextLibrary::IsEmpty(FText()); }") },
				{ TEXT("GameplayTagLibraryAbbrev"), TEXT("bool Test() { return GameplayTagLibrary::IsGameplayTagValid(FGameplayTag()); }") },
				{ TEXT("WidgetLibraryAbbrev"), TEXT("void Test(APlayerController P) { WidgetLibrary::SetInputMode_GameOnly(P); }") },
				{ TEXT("WidgetBlueprintCreateWidget"), TEXT("UUserWidget Test(const TSubclassOf<UUserWidget>& C, APlayerController P) { return WidgetBlueprint::CreateWidget(C, P); }") },
				{ TEXT("WidgetBlueprintSetInputMode"), TEXT("void Test(APlayerController P) { WidgetBlueprint::SetInputMode_GameOnly(P); }") },
				{ TEXT("ScriptAbbrev"), TEXT("FString Test() { return Script::GetNameOfGlobalVariableBeingInitialized(); }") },
				{ TEXT("AssetRegistryAbbrev"), TEXT("bool Test() { return AssetRegistry::IsLoadingAssets(); }") },
				{ TEXT("CollisionProfileAbbrev"), TEXT("FName Test() { return CollisionProfile::BlockAllDynamic; }") },
			};

			for (const FNegativeCase& Case : NegativeCases)
			{
				FContractCompileResult Result;
				const bool bCompiled = Result.Compile(Case.Name, Case.Source);
				ASSERT_THAT(IsFalse(bCompiled, FString::Printf(TEXT("Removed abbreviated namespace case '%s' must fail to compile"), Case.Name)));
			}
		}

		TEST_METHOD(ScriptNameEventAliasFailsToCompile)
		{
			const FString Source = TEXT(R"AS(
				UCLASS()
				class ARejectedScriptNameOverrideGameMode : AGameModeBase
				{
					UFUNCTION(BlueprintOverride)
					void OnPostLogin(APlayerController NewPlayer)
					{
					}
				}
			)AS");

			TestRunner->AddExpectedError(TEXT("An error was encountered during angelscript hot reload"), EAutomationExpectedErrorFlags::Contains, 1);
			FContractCompileResult Result;
			const bool bCompiled = Result.Compile(TEXT("RejectedScriptNameOverrideGameMode"), Source);
			ASSERT_THAT(IsFalse(bCompiled, TEXT("ScriptName alias OnPostLogin must not be accepted as a BlueprintOverride for K2_PostLogin")));
		}
	};
}
#endif
