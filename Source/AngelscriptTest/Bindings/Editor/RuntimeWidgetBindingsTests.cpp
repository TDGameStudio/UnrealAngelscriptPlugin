#include "CQTest.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetBindingsTests
{
TEST_CLASS_WITH_FLAGS(WidgetBindings, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(MetadataAndPropertyTypes)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(
            FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restored-widget-bindings") / Id);
        const FString Source = TEXT(R"AS(
UCLASS()
class UFunctionalScoreWidget : UUserWidget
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
)AS");
        if (!TestRunner->TestTrue(TEXT("Write original widget source"),
            IFileManager::Get().MakeDirectory(*Root, true)
            && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("FunctionalBindWidget.as"))))) return;
        FAngelscriptRuntime Runtime;
        FAngelscriptRuntimeStartupRequest Request{true, true};
        Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASWidgetBindings_") + Id;
        Runtime.Start(Request);
        if (!TestRunner->TestTrue(*Runtime.GetDiagnostic(), Runtime.IsReady())) return;
        UClass* WidgetClass = Runtime.FindScriptClass(TEXT("UFunctionalScoreWidget"));
        if (!TestRunner->TestNotNull(TEXT("Original widget class published"), WidgetClass)) return;
		ASSERT_THAT(IsTrue(
			WidgetClass->IsChildOf(UUserWidget::StaticClass()),
			TEXT("UFunctionalScoreWidget should derive from UUserWidget")));

		FObjectProperty* ScoreTextProp = FindFProperty<FObjectProperty>(WidgetClass, TEXT("ScoreText"));
		ASSERT_THAT(IsNotNull(ScoreTextProp, TEXT("ScoreText FObjectProperty should be registered")));
        if (!ScoreTextProp) return;
		ASSERT_THAT(IsTrue(
			ScoreTextProp->PropertyClass != nullptr
			&& ScoreTextProp->PropertyClass->IsChildOf(UTextBlock::StaticClass()),
			TEXT("ScoreText property class should be UTextBlock")));
		ASSERT_THAT(IsTrue(
			ScoreTextProp->HasMetaData(TEXT("BindWidget")),
			TEXT("ScoreText should carry BindWidget metadata")));

		FObjectProperty* HealthBarProp = FindFProperty<FObjectProperty>(WidgetClass, TEXT("HealthBar"));
		ASSERT_THAT(IsNotNull(HealthBarProp, TEXT("HealthBar FObjectProperty should be registered")));
        if (!HealthBarProp) return;
		ASSERT_THAT(IsTrue(
			HealthBarProp->PropertyClass != nullptr
			&& HealthBarProp->PropertyClass->IsChildOf(UProgressBar::StaticClass()),
			TEXT("HealthBar property class should be UProgressBar")));
		ASSERT_THAT(IsTrue(
			HealthBarProp->HasMetaData(TEXT("BindWidget")),
			TEXT("HealthBar should carry BindWidget metadata")));

		FObjectProperty* RestartButtonProp = FindFProperty<FObjectProperty>(WidgetClass, TEXT("RestartButton"));
		ASSERT_THAT(IsNotNull(RestartButtonProp, TEXT("RestartButton FObjectProperty should be registered")));
        if (!RestartButtonProp) return;
		ASSERT_THAT(IsTrue(
			RestartButtonProp->PropertyClass != nullptr
			&& RestartButtonProp->PropertyClass->IsChildOf(UButton::StaticClass()),
			TEXT("RestartButton property class should be UButton")));
		ASSERT_THAT(IsTrue(
			RestartButtonProp->HasMetaData(TEXT("BindWidget")),
			TEXT("RestartButton should carry BindWidget metadata")));

		UFunction* ConstructFunction = WidgetClass->FindFunctionByName(TEXT("Construct"));
		UFunction* TickFunction = WidgetClass->FindFunctionByName(TEXT("Tick"));
		ASSERT_THAT(IsNotNull(ConstructFunction, TEXT("UserWidget Construct override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(TickFunction, TEXT("UserWidget Tick override should generate a UFunction")));
        if (!TickFunction) return;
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
		ASSERT_THAT(IsTrue(bHasGeometryParam, TEXT("Tick should expose FGeometry parameter")));
		ASSERT_THAT(IsTrue(bHasDeltaParam, TEXT("Tick should expose float/double DeltaTime parameter")));
    }
};
}
#endif
