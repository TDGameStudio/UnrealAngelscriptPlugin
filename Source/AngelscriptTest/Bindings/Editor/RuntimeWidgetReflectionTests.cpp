#include "CQTest.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Runtime/AngelscriptRuntime.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetReflectionTests
{
    struct FWidgetRuntime
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        UClass* LoadWidgetClass(FAutomationTestBase& Test, const FString& Source,
            const TCHAR* Filename, const TCHAR* ClassName)
        {
            const FString Root = FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restored-widget-reflection") / Id);
            if (!Test.TestTrue(TEXT("Write retained widget reflection source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename)))) return nullptr;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetReflection_") + Id;
            Runtime.Start(Request);
            if (!Test.TestTrue(*Runtime.GetDiagnostic(), Runtime.IsReady())) return nullptr;
            UClass* WidgetClass = Runtime.FindScriptClass(ClassName);
            if (!Test.TestNotNull(*FString::Printf(TEXT("%s should compile"), ClassName), WidgetClass)) return nullptr;
            if (!Test.TestTrue(*FString::Printf(TEXT("%s should derive from UUserWidget"), ClassName),
                WidgetClass->IsChildOf(UUserWidget::StaticClass()))) return nullptr;
            return WidgetClass;
        }
    };
TEST_CLASS_WITH_FLAGS(WidgetReflection, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(WidgetClassAndBindWidgetReflection)
    {
        FWidgetRuntime Fixture;
        UClass* WidgetClass = Fixture.LoadWidgetClass(*TestRunner, TEXT(R"AS(
			UCLASS()
			class UCoverageScoreWidget : UUserWidget
			{
				UPROPERTY(BindWidget)
				UTextBlock ScoreText;

				UPROPERTY(BindWidget)
				UProgressBar HealthBar;

				UPROPERTY(BindWidget)
				UButton RestartButton;

				UPROPERTY()
				bool bConstructCalled = false;

				UPROPERTY()
				float LastTickDelta = 0.0f;

				UFUNCTION(BlueprintOverride)
				void Construct()
				{
					bConstructCalled = true;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(FGeometry MyGeometry, float DeltaTime)
				{
					LastTickDelta = DeltaTime;
				}
			}
			)AS"),
            TEXT("WidgetClassAndBindWidgetReflection.as"), TEXT("UCoverageScoreWidget"));
        if (!WidgetClass) return;
		FObjectProperty* ScoreTextProperty = FindFProperty<FObjectProperty>(WidgetClass, TEXT("ScoreText"));
		ASSERT_THAT(IsNotNull(ScoreTextProperty, TEXT("ScoreText should be reflected")));
		if (ScoreTextProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ScoreTextProperty->PropertyClass != nullptr
			&& ScoreTextProperty->PropertyClass->IsChildOf(UTextBlock::StaticClass()),
			TEXT("ScoreText should be typed as UTextBlock")));
		ASSERT_THAT(IsTrue(ScoreTextProperty->HasMetaData(TEXT("BindWidget")),
			TEXT("ScoreText should carry BindWidget metadata")));

		FObjectProperty* HealthBarProperty = FindFProperty<FObjectProperty>(WidgetClass, TEXT("HealthBar"));
		ASSERT_THAT(IsNotNull(HealthBarProperty, TEXT("HealthBar should be reflected")));
		if (HealthBarProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(HealthBarProperty->PropertyClass != nullptr
			&& HealthBarProperty->PropertyClass->IsChildOf(UProgressBar::StaticClass()),
			TEXT("HealthBar should be typed as UProgressBar")));
		ASSERT_THAT(IsTrue(HealthBarProperty->HasMetaData(TEXT("BindWidget")),
			TEXT("HealthBar should carry BindWidget metadata")));

		FObjectProperty* RestartButtonProperty = FindFProperty<FObjectProperty>(WidgetClass, TEXT("RestartButton"));
		ASSERT_THAT(IsNotNull(RestartButtonProperty, TEXT("RestartButton should be reflected")));
		if (RestartButtonProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(RestartButtonProperty->PropertyClass != nullptr
			&& RestartButtonProperty->PropertyClass->IsChildOf(UButton::StaticClass()),
			TEXT("RestartButton should be typed as UButton")));
		ASSERT_THAT(IsTrue(RestartButtonProperty->HasMetaData(TEXT("BindWidget")),
			TEXT("RestartButton should carry BindWidget metadata")));

		UFunction* ConstructFunction = WidgetClass->FindFunctionByName(TEXT("Construct"));
		UFunction* TickFunction = WidgetClass->FindFunctionByName(TEXT("Tick"));
		ASSERT_THAT(IsNotNull(ConstructFunction, TEXT("Construct override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(TickFunction, TEXT("Tick override should generate a UFunction")));
		if (TickFunction == nullptr)
		{
			return;
		}

		bool bHasGeometryParam = false;
		bool bHasDeltaParam = false;
		for (TFieldIterator<FProperty> ParamIt(TickFunction); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
		{
			FProperty* Param = *ParamIt;
			if (FStructProperty* StructParam = CastField<FStructProperty>(Param))
			{
				bHasGeometryParam |= StructParam->Struct != nullptr
					&& StructParam->Struct->GetStructCPPName() == TEXT("FGeometry");
			}
			bHasDeltaParam |= Param->IsA<FFloatProperty>() || Param->IsA<FDoubleProperty>();
		}
		ASSERT_THAT(IsTrue(bHasGeometryParam, TEXT("Tick should expose FGeometry")));
		ASSERT_THAT(IsTrue(bHasDeltaParam, TEXT("Tick should expose DeltaTime as float/double")));
        TestRunner->AddInfo(TEXT("Retained Widget reflection: WidgetClassAndBindWidgetReflection originalAssertions=13 scriptUnchanged=1"));
    }

    TEST_METHOD(WidgetLifecycleAndAnimationOverrideReflection)
    {
        FWidgetRuntime Fixture;
        UClass* WidgetClass = Fixture.LoadWidgetClass(*TestRunner, TEXT(R"AS(
			UCLASS()
			class UCoverageLifecycleAnimationWidget : UUserWidget
			{
				UPROPERTY()
				bool bInitialized = false;

				UPROPERTY()
				bool bConstructed = false;

				UPROPERTY()
				bool bDestructed = false;

				UPROPERTY()
				int TickCount = 0;

				UPROPERTY()
				UWidgetAnimation LastStartedAnimation;

				UPROPERTY()
				UWidgetAnimation LastFinishedAnimation;

				UFUNCTION(BlueprintOverride)
				void OnInitialized()
				{
					bInitialized = true;
				}

				UFUNCTION(BlueprintOverride)
				void Construct()
				{
					bConstructed = true;
				}

				UFUNCTION(BlueprintOverride)
				void Destruct()
				{
					bDestructed = true;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(FGeometry MyGeometry, float DeltaTime)
				{
					TickCount++;
				}

				UFUNCTION(BlueprintOverride)
				void OnAnimationStarted(const UWidgetAnimation Animation)
				{
					bInitialized = true;
				}

				UFUNCTION(BlueprintOverride)
				void OnAnimationFinished(const UWidgetAnimation Animation)
				{
					bConstructed = true;
				}
			}
			)AS"),
            TEXT("WidgetLifecycleAndAnimationOverrideReflection.as"), TEXT("UCoverageLifecycleAnimationWidget"));
        if (!WidgetClass) return;
		const FBoolProperty* InitializedProperty = FindFProperty<FBoolProperty>(WidgetClass, TEXT("bInitialized"));
		const FBoolProperty* ConstructedProperty = FindFProperty<FBoolProperty>(WidgetClass, TEXT("bConstructed"));
		const FBoolProperty* DestructedProperty = FindFProperty<FBoolProperty>(WidgetClass, TEXT("bDestructed"));
		const FIntProperty* TickCountProperty = FindFProperty<FIntProperty>(WidgetClass, TEXT("TickCount"));
		const FObjectProperty* StartedAnimationProperty = FindFProperty<FObjectProperty>(WidgetClass, TEXT("LastStartedAnimation"));
		const FObjectProperty* FinishedAnimationProperty = FindFProperty<FObjectProperty>(WidgetClass, TEXT("LastFinishedAnimation"));
		ASSERT_THAT(IsNotNull(InitializedProperty, TEXT("OnInitialized sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(ConstructedProperty, TEXT("Construct sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(DestructedProperty, TEXT("Destruct sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(TickCountProperty, TEXT("Tick sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(StartedAnimationProperty, TEXT("OnAnimationStarted sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(FinishedAnimationProperty, TEXT("OnAnimationFinished sentinel property should be reflected")));
		if (StartedAnimationProperty == nullptr || FinishedAnimationProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StartedAnimationProperty->PropertyClass != nullptr
			&& StartedAnimationProperty->PropertyClass->IsChildOf(UWidgetAnimation::StaticClass()),
			TEXT("LastStartedAnimation should be typed as UWidgetAnimation")));
		ASSERT_THAT(IsTrue(FinishedAnimationProperty->PropertyClass != nullptr
			&& FinishedAnimationProperty->PropertyClass->IsChildOf(UWidgetAnimation::StaticClass()),
			TEXT("LastFinishedAnimation should be typed as UWidgetAnimation")));

		UFunction* InitializedFunction = WidgetClass->FindFunctionByName(TEXT("OnInitialized"));
		UFunction* ConstructFunction = WidgetClass->FindFunctionByName(TEXT("Construct"));
		UFunction* DestructFunction = WidgetClass->FindFunctionByName(TEXT("Destruct"));
		UFunction* TickFunction = WidgetClass->FindFunctionByName(TEXT("Tick"));
		UFunction* AnimationStartedFunction = WidgetClass->FindFunctionByName(TEXT("OnAnimationStarted"));
		UFunction* AnimationFinishedFunction = WidgetClass->FindFunctionByName(TEXT("OnAnimationFinished"));
		ASSERT_THAT(IsNotNull(InitializedFunction, TEXT("OnInitialized override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(ConstructFunction, TEXT("Construct override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(DestructFunction, TEXT("Destruct override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(TickFunction, TEXT("Tick override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(AnimationStartedFunction, TEXT("OnAnimationStarted override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(AnimationFinishedFunction, TEXT("OnAnimationFinished override should generate a UFunction")));
		if (InitializedFunction == nullptr
			|| ConstructFunction == nullptr
			|| DestructFunction == nullptr
			|| TickFunction == nullptr
			|| AnimationStartedFunction == nullptr
			|| AnimationFinishedFunction == nullptr)
		{
			return;
		}

		auto CountParameters = [](const UFunction* Function) -> int32
		{
			int32 Count = 0;
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (!ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					++Count;
				}
			}
			return Count;
		};
		auto HasWidgetAnimationParameter = [](const UFunction* Function) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				const FObjectProperty* ObjectParam = CastField<FObjectProperty>(*ParamIt);
				if (ObjectParam != nullptr
					&& ObjectParam->PropertyClass != nullptr
					&& ObjectParam->PropertyClass->IsChildOf(UWidgetAnimation::StaticClass()))
				{
					return true;
				}
			}
			return false;
		};

		ASSERT_THAT(AreEqual(0, CountParameters(InitializedFunction), TEXT("OnInitialized should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountParameters(ConstructFunction), TEXT("Construct should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountParameters(DestructFunction), TEXT("Destruct should expose no parameters")));
		ASSERT_THAT(AreEqual(2, CountParameters(TickFunction), TEXT("Tick should expose geometry and delta parameters")));
		ASSERT_THAT(AreEqual(1, CountParameters(AnimationStartedFunction), TEXT("OnAnimationStarted should expose one animation parameter")));
		ASSERT_THAT(AreEqual(1, CountParameters(AnimationFinishedFunction), TEXT("OnAnimationFinished should expose one animation parameter")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(AnimationStartedFunction),
			TEXT("OnAnimationStarted should expose UWidgetAnimation to script")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(AnimationFinishedFunction),
			TEXT("OnAnimationFinished should expose UWidgetAnimation to script")));
        TestRunner->AddInfo(TEXT("Retained Widget reflection: WidgetLifecycleAndAnimationOverrideReflection originalAssertions=22 scriptUnchanged=1"));
    }
};
}
#endif
