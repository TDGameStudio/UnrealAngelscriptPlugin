#include "RuntimeWidgetViewportTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetViewportTests
{
TEST_CLASS_WITH_FLAGS(WidgetViewport, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(CreateWidgetAndViewportSurface)
    {
        FViewportRuntime ModuleScope;
        ModuleScope.Load(*TestRunner, TEXT(R"AS(
			UCLASS()
			class UCoverageCreateWidgetTarget : UUserWidget
			{
			}
			)AS"), TEXT(R"AS(
			UUserWidget CreateViaBlueprintNamespace(const TSubclassOf<UUserWidget>& WidgetClass, APlayerController OwningPlayer)
			{
				return UWidgetBlueprintStatics::CreateWidget(WidgetClass, OwningPlayer);
			}

			void AddAndRemoveViaViewportMethods(UUserWidget Widget)
			{
				Widget.AddToViewport(7);
				Widget.RemoveFromViewport();
			}
			)AS"));
        if (ModuleScope.IsValid())
        {
            UClass* WidgetClass = ModuleScope.Runtime.FindScriptClass(TEXT("UCoverageCreateWidgetTarget"));
            if (!TestRunner->TestNotNull(TEXT("UCoverageCreateWidgetTarget should compile"), WidgetClass)) return;
            if (!TestRunner->TestTrue(TEXT("UCoverageCreateWidgetTarget should derive from UUserWidget"),
                WidgetClass->IsChildOf(UUserWidget::StaticClass()))) return;
        }
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("CreateWidget/AddToViewport/RemoveFromViewport surface script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FViewportRuntime& Module = ModuleScope;
		asIScriptFunction* CreateFunction = ResolveOriginal(*TestRunner, Module, TEXT("UUserWidget CreateViaBlueprintNamespace(const TSubclassOf<UUserWidget>&, APlayerController)"));
		asIScriptFunction* ViewportFunction = ResolveOriginal(*TestRunner, Module, TEXT("void AddAndRemoveViaViewportMethods(UUserWidget)"));
		ASSERT_THAT(IsNotNull(CreateFunction, TEXT("UWidgetBlueprintStatics::CreateWidget should compile into a callable AS helper")));
		ASSERT_THAT(IsNotNull(ViewportFunction, TEXT("AddToViewport/RemoveFromViewport should compile into a callable AS helper")));

		ASSERT_THAT(IsTrue(UUserWidget::StaticClass()->FindFunctionByName(TEXT("AddToViewport")) != nullptr,
			TEXT("UUserWidget.AddToViewport should remain reflected for script-facing viewport calls")));
		ASSERT_THAT(IsTrue(UUserWidget::StaticClass()->FindFunctionByName(TEXT("RemoveFromViewport")) != nullptr,
			TEXT("UUserWidget.RemoveFromViewport should remain reflected for script-facing viewport removal")));
        TestRunner->AddInfo(TEXT("Retained Widget viewport surface: originalAssertions=5 scriptsUnchanged=2 exactHelpers=2"));
    }
};
}
#endif
