#include "RuntimeWidgetStateTestUtils.h"
#include "Binds/AngelscriptModuleBindingABI.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetStateTests
{
    static const TCHAR* FixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");

TEST_CLASS_WITH_FLAGS(WidgetState, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(GetWidgetFromNameUnsupportedBoundary)
	{
		FWidgetStateRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			UWidget LookupNamedWidget(UUserWidget Widget)
			{
				return Widget.GetWidgetFromName(FName("CoverageLookupText"));
			}
			)AS");
		// UUserWidget::GetWidgetFromName is bound via UMG module binding table when UMG table is loaded;
		// on Installed Builds where read-only engine modules fall back to Reflection, it remains an unsupported non-UFUNCTION boundary
		const bool bLoaded = Engine.LoadFixtureProgram(*TestRunner, ScriptBody, FixtureClassSource);
		if (GAngelscriptHasLoadedModuleBindings())
		{
			ASSERT_THAT(IsTrue(bLoaded, TEXT("UUserWidget.GetWidgetFromName should compile via UMG module binding table")));
		}
		else
		{
			ASSERT_THAT(IsFalse(bLoaded, TEXT("UUserWidget.GetWidgetFromName stays an unsupported non-UFUNCTION boundary under Reflection fallback")));
		}
	}

	TEST_METHOD(WidgetVisibilityEnabledAndFocusQueries)
	{
		FWidgetStateRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			bool SetAndReadVisibility(UWidget Widget, ESlateVisibility Visibility)
			{
				if (Widget == nullptr)
				{
					return false;
				}

				Widget.SetVisibility(Visibility);
				return Widget.GetVisibility() == Visibility;
			}

			int VisibilityEnumRoundTrip()
			{
				UWidget Widget = MakeWidget(UButton::StaticClass(), FName("VisibilityProbe"));
				if (Widget == nullptr)
				{
					return 0;
				}

				if (!SetAndReadVisibility(Widget, ESlateVisibility::Visible))
				{
					return 10;
				}
				if (!SetAndReadVisibility(Widget, ESlateVisibility::Collapsed))
				{
					return 20;
				}
				if (!SetAndReadVisibility(Widget, ESlateVisibility::Hidden))
				{
					return 30;
				}
				if (!SetAndReadVisibility(Widget, ESlateVisibility::HitTestInvisible))
				{
					return 40;
				}
				if (!SetAndReadVisibility(Widget, ESlateVisibility::SelfHitTestInvisible))
				{
					return 50;
				}

				return 1;
			}

			int EnabledRoundTrip()
			{
				UWidget Widget = MakeWidget(UButton::StaticClass(), FName("EnabledProbe"));
				if (Widget == nullptr)
				{
					return 0;
				}

				Widget.SetIsEnabled(false);
				if (Widget.GetIsEnabled())
				{
					return 10;
				}

				Widget.SetIsEnabled(true);
				return Widget.GetIsEnabled() ? 1 : 20;
			}

			int KeyboardFocusQueryIsCallable()
			{
				UWidget Widget = MakeWidget(UButton::StaticClass(), FName("FocusProbe"));
				if (Widget == nullptr)
				{
					return 0;
				}

				return Widget.HasKeyboardFocus() ? 2 : 1;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, FixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetVisibilityFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget visibility fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		FScopedRootedObject WidgetRoot(Widget);


		FStateModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_VisibilityEnabledFocus"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Widget visibility/enabled/focus script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		const FExpectedInt Cases[] = {
			{ TEXT("int VisibilityEnumRoundTrip()"), TEXT("SetVisibility/GetVisibility should round-trip all ESlateVisibility values"), 1 },
			{ TEXT("int EnabledRoundTrip()"), TEXT("SetIsEnabled/GetIsEnabled should round-trip enabled state"), 1 },
			{ TEXT("int KeyboardFocusQueryIsCallable()"), TEXT("HasKeyboardFocus should be callable in a headless widget fixture"), 1 },
		};
		FWidgetStateRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteBatchAndExpectInt(*TestRunner, Engine, Module, Cases);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Widget visibility/enabled/focus cases should execute")));
		if (!bExecuted)
		{
			return;
		}

		UButton* VisibilityProbe = FindWidgetByName<UButton>(*Widget, TEXT("VisibilityProbe"));
		UButton* EnabledProbe = FindWidgetByName<UButton>(*Widget, TEXT("EnabledProbe"));
		ASSERT_THAT(IsNotNull(VisibilityProbe, TEXT("VisibilityProbe should remain in the widget tree")));
		if (VisibilityProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(
			static_cast<int32>(ESlateVisibility::SelfHitTestInvisible),
			static_cast<int32>(VisibilityProbe->GetVisibility()),
			TEXT("VisibilityProbe should keep the last script-assigned visibility")));
		ASSERT_THAT(IsNotNull(EnabledProbe, TEXT("EnabledProbe should remain in the widget tree")));
		if (EnabledProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(EnabledProbe->GetIsEnabled(), TEXT("EnabledProbe should keep the final enabled state")));
        TestRunner->AddInfo(TEXT("Retained Widget state scenario: originalAssertions=7 globals=3 results=1,1,1 nativeVisibility=SelfHitTestInvisible nativeEnabled=1"));
	}

};
}
#endif
