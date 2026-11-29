#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeLinearColorPropertyCoverageTests_LinearColorPropertyCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using LinearColorPropertyCoverage = FBindFixture_RuntimeLinearColorPropertyCoverageTests_LinearColorPropertyCoverage_0;

	static UClass* CompileLinearColorPropertyClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginLinearColorPropertyPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	void FLinearColorDeclarationDefaults()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFLinearColorDefaultsActor : AActor
			{
				UPROPERTY()
				FLinearColor WhiteColor = FLinearColor::White;

				UPROPERTY()
				FLinearColor RedColor = FLinearColor::Red;

				UPROPERTY()
				FLinearColor BlackColor = FLinearColor::Black;

				UPROPERTY()
				FLinearColor CustomColor = FLinearColor(0.5, 0.25, 0.75, 1.0);

				UPROPERTY()
				FLinearColor NoDefaultColor;

				UPROPERTY()
				FLinearColor BlueColor = FLinearColor::Blue;
			}
			)AS");
		UClass* ScriptClass = CompileLinearColorPropertyClass(Runtime, TEXT("ASCoverageFLinearColorPropertyDefaults.as"), Source, TEXT("ACoverageFLinearColorDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FLinearColor-defaults actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FLinearColor-defaults actor should spawn")));

		// White color (1, 1, 1, 1)
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("WhiteColor.R"), 1.0f, TEXT("FLinearColor::White.R"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("WhiteColor.G"), 1.0f, TEXT("FLinearColor::White.G"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("WhiteColor.B"), 1.0f, TEXT("FLinearColor::White.B"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("WhiteColor.A"), 1.0f, TEXT("FLinearColor::White.A"));

		// Red color (1, 0, 0, 1)
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("RedColor.R"), 1.0f, TEXT("FLinearColor::Red.R"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("RedColor.G"), 0.0f, TEXT("FLinearColor::Red.G"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("RedColor.B"), 0.0f, TEXT("FLinearColor::Red.B"));

		// Black color (0, 0, 0, 1)
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("BlackColor.R"), 0.0f, TEXT("FLinearColor::Black.R"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("BlackColor.G"), 0.0f, TEXT("FLinearColor::Black.G"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("BlackColor.B"), 0.0f, TEXT("FLinearColor::Black.B"));

		// Custom color
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("CustomColor.R"), 0.5f, TEXT("FLinearColor custom R"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("CustomColor.G"), 0.25f, TEXT("FLinearColor custom G"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("CustomColor.B"), 0.75f, TEXT("FLinearColor custom B"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("CustomColor.A"), 1.0f, TEXT("FLinearColor custom A"));

		// No explicit default uses the bound FLinearColor default constructor: black with opaque alpha.
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("NoDefaultColor.R"), 0.0f, TEXT("FLinearColor no default R"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("NoDefaultColor.A"), 1.0f, TEXT("FLinearColor no default A"));

		// Blue color (0, 0, 1, 1)
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("BlueColor.B"), 1.0f, TEXT("FLinearColor::Blue.B"));
	}

	// -------------------------------------------------------------------------
	// FLinearColor write round-trip: SetByPath → read back.
	// -------------------------------------------------------------------------
	void FLinearColorWriteRoundTrip()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFLinearColorWriteActor : AActor
			{
				UPROPERTY()
				FLinearColor ColorValue;
			}
			)AS");
		UClass* ScriptClass = CompileLinearColorPropertyClass(Runtime, TEXT("ASCoverageFLinearColorPropertyWriteRoundTrip.as"), Source, TEXT("ACoverageFLinearColorWriteActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FLinearColor-write actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FLinearColor-write actor should spawn")));

		// Write color values
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.R"), 0.8f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.G"), 0.6f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.B"), 0.4f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.A"), 0.9f)));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.R"), 0.8f, TEXT("FLinearColor write R"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.G"), 0.6f, TEXT("FLinearColor write G"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.B"), 0.4f, TEXT("FLinearColor write B"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.A"), 0.9f, TEXT("FLinearColor write A"));

		// Write zero (black transparent)
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.R"), 0.0f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.G"), 0.0f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.B"), 0.0f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.A"), 0.0f)));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.R"), 0.0f, TEXT("FLinearColor write zero R"));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.A"), 0.0f, TEXT("FLinearColor write zero A"));

		// Write full intensity
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.R"), 1.0f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.G"), 1.0f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.B"), 1.0f)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.A"), 1.0f)));
		VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorValue.R"), 1.0f, TEXT("FLinearColor write full R"));
	}

	// -------------------------------------------------------------------------
	// FLinearColor containers: TArray.
	// -------------------------------------------------------------------------
	void FLinearColorContainerProperties()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFLinearColorContainerActor : AActor
			{
				UPROPERTY()
				TArray<FLinearColor> ColorArray;

				UPROPERTY()
				TMap<int, FLinearColor> IntToColorMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ColorArray.Add(FLinearColor::Red);
					ColorArray.Add(FLinearColor::Green);
					ColorArray.Add(FLinearColor::Blue);

					IntToColorMap.Add(1, FLinearColor::White);
					IntToColorMap.Add(2, FLinearColor::Black);
					IntToColorMap.Add(3, FLinearColor::Yellow);
				}
			}
			)AS");
		UClass* ScriptClass = CompileLinearColorPropertyClass(Runtime, TEXT("ASCoverageFLinearColorPropertyContainer.as"), Source, TEXT("ACoverageFLinearColorContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FLinearColor-container actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FLinearColor-container actor should spawn")));
		ASSERT_THAT(IsTrue(BeginLinearColorPropertyPlay(Runtime, *Actor)));

		// TArray<FLinearColor>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ColorArray"), Length)));
			ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<FLinearColor> should have 3 elements")));

			VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorArray[0].R"), 1.0f, TEXT("TArray<FLinearColor>[0].R (Red)"));
			VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorArray[0].G"), 0.0f, TEXT("TArray<FLinearColor>[0].G (Red)"));
			VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorArray[1].G"), 1.0f, TEXT("TArray<FLinearColor>[1].G (Green)"));
			VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorArray[2].B"), 1.0f, TEXT("TArray<FLinearColor>[2].B (Blue)"));
		}

		// TMap<int, FLinearColor>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(CountNativeMapAtPath(*TestRunner, Actor, TEXT("IntToColorMap"), Count)));
			ASSERT_THAT(AreEqual(3, Count, TEXT("TMap<int,FLinearColor> should have 3 entries")));

			FLinearColor ColorValue = FLinearColor::Transparent;
			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToColorMap"), 1, ColorValue)));
			ASSERT_THAT(IsNear(1.0f, ColorValue.R, 0.001f, TEXT("TMap<int,FLinearColor>[1].R (White)")));
			ASSERT_THAT(IsNear(1.0f, ColorValue.G, 0.001f, TEXT("TMap<int,FLinearColor>[1].G (White)")));

			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToColorMap"), 2, ColorValue)));
			ASSERT_THAT(IsNear(0.0f, ColorValue.R, 0.001f, TEXT("TMap<int,FLinearColor>[2].R (Black)")));
		}
	}

	void FLinearColorClassMemberExecution()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFLinearColorClassMemberActor : AActor
			{
				UPROPERTY()
				FLinearColor EditableColor = FLinearColor(0.2, 0.4, 0.6, 0.8);

				UPROPERTY()
				TArray<FLinearColor> ColorHistory;

				FLinearColor RuntimeTint = FLinearColor::LucBlue;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FLinearColor LocalTint = EditableColor + RuntimeTint.GetClamped(0.0, 1.0);
					RuntimeTint = LocalTint.GetClamped(0.0, 1.0);
					ColorHistory.Add(EditableColor);
					ColorHistory.Add(ReadConstTint());
					ColorHistory.Add(FLinearColor::MakeFromHex(0xFFFFFFFF, false));
				}

				UFUNCTION()
				FLinearColor ReadRuntimeTint()
				{
					return RuntimeTint;
				}

				UFUNCTION()
				FLinearColor ReadConstTint()
				{
					const FLinearColor ConstTint = FLinearColor::Yellow;
					return ConstTint;
				}

				UFUNCTION()
				FLinearColor BlendHistory()
				{
					FLinearColor Total = FLinearColor::Transparent;
					for (int Index = 0; Index < ColorHistory.Num(); ++Index)
					{
						Total += ColorHistory[Index];
					}
					return Total.GetClamped(0.0, 1.0);
				}
			}
			)AS");
		UClass* ScriptClass = CompileLinearColorPropertyClass(Runtime, TEXT("ASCoverageFLinearColorPropertyClassMembers.as"), Source, TEXT("ACoverageFLinearColorClassMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FLinearColor class-member actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FLinearColor class-member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginLinearColorPropertyPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("EditableColor.R"), 0.2f, TEXT("UPROPERTY FLinearColor custom R should persist"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("EditableColor.A"), 0.8f, TEXT("UPROPERTY FLinearColor custom A should persist"))));

		int32 Length = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ColorHistory"), Length), TEXT("ColorHistory length should resolve")));
		ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<FLinearColor> UPROPERTY should collect three class-member colors")));
		ASSERT_THAT(IsTrue(VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorHistory[0].G"), 0.4f, TEXT("ColorHistory should store editable color"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorHistory[1].R"), 1.0f, TEXT("ColorHistory should store const predefined color"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FFloatProperty, float>(*TestRunner, Actor, TEXT("ColorHistory[2].B"), 1.0f, TEXT("ColorHistory should store MakeFromHex linear white"))));

		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("ReadRuntimeTint"));
			const FLinearColor Result = Invoker.CallAndReturn<FLinearColor>();
			ASSERT_THAT(IsTrue(Result.Equals(FLinearColor(0.2f, 1.0f, 1.0f, 1.0f), 0.001f), TEXT("Non-UPROPERTY FLinearColor class member should update through methods")));
		}

		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("ReadConstTint"));
			const FLinearColor Result = Invoker.CallAndReturn<FLinearColor>();
			ASSERT_THAT(IsTrue(Result.Equals(FLinearColor::Yellow, 0.001f), TEXT("const local FLinearColor should return predefined color")));
		}

		{
			FBoundValueUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("BlendHistory"));
			const FLinearColor Result = Invoker.CallAndReturn<FLinearColor>();
			ASSERT_THAT(IsTrue(Result.Equals(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f), 0.001f), TEXT("FLinearColor UPROPERTY array should blend and clamp in UFUNCTION")));
		}
	}
};

TEST_CASE("AngelscriptBind.Game.LinearColorPropertyCoverage.FLinearColorDeclarationDefaults", "[Game][LinearColorPropertyCoverage]")
{
	FBindFixture_RuntimeLinearColorPropertyCoverageTests_LinearColorPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FLinearColorDeclarationDefaults();
}
TEST_CASE("AngelscriptBind.Game.LinearColorPropertyCoverage.FLinearColorWriteRoundTrip", "[Game][LinearColorPropertyCoverage]")
{
	FBindFixture_RuntimeLinearColorPropertyCoverageTests_LinearColorPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FLinearColorWriteRoundTrip();
}
TEST_CASE("AngelscriptBind.Game.LinearColorPropertyCoverage.FLinearColorContainerProperties", "[Game][LinearColorPropertyCoverage]")
{
	FBindFixture_RuntimeLinearColorPropertyCoverageTests_LinearColorPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FLinearColorContainerProperties();
}
TEST_CASE("AngelscriptBind.Game.LinearColorPropertyCoverage.FLinearColorClassMemberExecution", "[Game][LinearColorPropertyCoverage]")
{
	FBindFixture_RuntimeLinearColorPropertyCoverageTests_LinearColorPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FLinearColorClassMemberExecution();
}


#endif
