#include "RuntimeWidgetLayoutTestUtils.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
PRAGMA_DISABLE_DEPRECATION_WARNINGS
namespace AngelscriptWidgetLayoutTests
{
    static const TCHAR* LayoutFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
TEST_CLASS_WITH_FLAGS(WidgetLayout, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ContainerLayoutOperations)
	{
		FLayoutRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			int CanvasSlotOperations()
			{
				UCanvasPanel Canvas = Cast<UCanvasPanel>(MakeWidget(UCanvasPanel::StaticClass(), FName("CanvasProbe")));
				UTextBlock Child = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("CanvasChild")));
				if (Canvas == nullptr || Child == nullptr)
				{
					return 0;
				}

				UCanvasPanelSlot Slot = Canvas.AddChildToCanvas(Child);
				if (Slot == nullptr || Child.GetParent() != Canvas)
				{
					return 10;
				}

				Slot.SetPosition(FVector2D(12.0f, 34.0f));
				Slot.SetSize(FVector2D(56.0f, 78.0f));
				Slot.SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
				return 1;
			}

			int BoxChildOperations()
			{
				UVerticalBox Vertical = Cast<UVerticalBox>(MakeWidget(UVerticalBox::StaticClass(), FName("VerticalProbe")));
				UTextBlock First = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("VerticalFirst")));
				UTextBlock Second = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("VerticalSecond")));
				if (Vertical == nullptr || First == nullptr || Second == nullptr)
				{
					return 0;
				}

				if (Vertical.AddChildToVerticalBox(First) == nullptr || Vertical.AddChildToVerticalBox(Second) == nullptr)
				{
					return 10;
				}
				if (First.GetParent() != Vertical || Second.GetParent() != Vertical)
				{
					return 20;
				}
				if (Vertical.GetChildAt(0) != First || Vertical.GetChildAt(1) != Second)
				{
					return 30;
				}
				if (!Vertical.RemoveChildAt(0))
				{
					return 40;
				}
				if (First.GetParent() != nullptr || Vertical.GetChildAt(0) != Second)
				{
					return 50;
				}

				Vertical.ClearChildren();
				return Second.GetParent() == nullptr && !Vertical.HasAnyChildren() ? 1 : 60;
			}

			int HorizontalOverlayAndScrollOperations()
			{
				UHorizontalBox Horizontal = Cast<UHorizontalBox>(MakeWidget(UHorizontalBox::StaticClass(), FName("HorizontalProbe")));
				UOverlay Overlay = Cast<UOverlay>(MakeWidget(UOverlay::StaticClass(), FName("OverlayProbe")));
				UScrollBox Scroll = Cast<UScrollBox>(MakeWidget(UScrollBox::StaticClass(), FName("ScrollProbe")));
				USizeBox SizeBox = Cast<USizeBox>(MakeWidget(USizeBox::StaticClass(), FName("SizeBoxProbe")));
				UTextBlock HorizontalChild = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("HorizontalChild")));
				UTextBlock OverlayChild = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("OverlayChild")));
				if (Horizontal == nullptr || Overlay == nullptr || Scroll == nullptr || SizeBox == nullptr || HorizontalChild == nullptr || OverlayChild == nullptr)
				{
					return 0;
				}

				if (Horizontal.AddChildToHorizontalBox(HorizontalChild) == nullptr || HorizontalChild.GetParent() != Horizontal)
				{
					return 10;
				}
				if (Overlay.AddChildToOverlay(OverlayChild) == nullptr || OverlayChild.GetParent() != Overlay)
				{
					return 20;
				}
				if (Horizontal.GetChildAt(0) != HorizontalChild || Overlay.GetChildAt(0) != OverlayChild)
				{
					return 30;
				}

				Scroll.SetScrollOffset(37.0f);
				Scroll.ScrollToStart();
				Scroll.ScrollToEnd();
				SizeBox.SetWidthOverride(200.0f);
				SizeBox.SetHeightOverride(50.0f);
				SizeBox.SetMinDesiredWidth(100.0f);
				return 1;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, LayoutFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetContainerFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget container fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		AngelscriptWidgetLayoutTests::FScopedRootedObject WidgetRoot(Widget);


		FLayoutModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_Containers"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Widget container layout script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		const FExpectedInt Cases[] = {
			{ TEXT("int CanvasSlotOperations()"), TEXT("UCanvasPanel AddChildToCanvas and slot setters should execute"), 1 },
			{ TEXT("int BoxChildOperations()"), TEXT("UVerticalBox child add/remove/clear operations should execute"), 1 },
			{ TEXT("int HorizontalOverlayAndScrollOperations()"), TEXT("HorizontalBox, Overlay, ScrollBox and SizeBox methods should execute"), 1 },
		};
		FLayoutRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteBatchAndExpectInt(*TestRunner, Engine, Module, Cases);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Widget container layout cases should execute")));
		if (!bExecuted)
		{
			return;
		}

		UTextBlock* CanvasChild = FindWidgetByName<UTextBlock>(*Widget, TEXT("CanvasChild"));
		UCanvasPanel* CanvasProbe = FindWidgetByName<UCanvasPanel>(*Widget, TEXT("CanvasProbe"));
		UVerticalBox* VerticalProbe = FindWidgetByName<UVerticalBox>(*Widget, TEXT("VerticalProbe"));
		UTextBlock* HorizontalChild = FindWidgetByName<UTextBlock>(*Widget, TEXT("HorizontalChild"));
		UHorizontalBox* HorizontalProbe = FindWidgetByName<UHorizontalBox>(*Widget, TEXT("HorizontalProbe"));
		UTextBlock* OverlayChild = FindWidgetByName<UTextBlock>(*Widget, TEXT("OverlayChild"));
		UOverlay* OverlayProbe = FindWidgetByName<UOverlay>(*Widget, TEXT("OverlayProbe"));

		ASSERT_THAT(IsNotNull(CanvasProbe, TEXT("CanvasProbe should remain in the widget tree")));
		ASSERT_THAT(IsNotNull(CanvasChild, TEXT("CanvasChild should remain in the widget tree")));
		if (CanvasProbe == nullptr || CanvasChild == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(CanvasChild->GetParent() == CanvasProbe, TEXT("CanvasChild should keep script-assigned parent")));
		UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(CanvasChild->Slot);
		ASSERT_THAT(IsNotNull(CanvasSlot, TEXT("CanvasChild should have a UCanvasPanelSlot")));
		if (CanvasSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(CanvasSlot->GetPosition().Equals(FVector2D(12.0, 34.0)), TEXT("CanvasChild slot should keep script-assigned position")));
		ASSERT_THAT(IsTrue(CanvasSlot->GetSize().Equals(FVector2D(56.0, 78.0)), TEXT("CanvasChild slot should keep script-assigned size")));
		ASSERT_THAT(IsNotNull(VerticalProbe, TEXT("VerticalProbe should remain in the widget tree")));
		if (VerticalProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(VerticalProbe->HasAnyChildren(), TEXT("VerticalProbe should be empty after script ClearChildren")));
		ASSERT_THAT(IsNotNull(HorizontalProbe, TEXT("HorizontalProbe should remain in the widget tree")));
		ASSERT_THAT(IsNotNull(HorizontalChild, TEXT("HorizontalChild should remain in the widget tree")));
		if (HorizontalProbe == nullptr || HorizontalChild == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(HorizontalChild->GetParent() == HorizontalProbe, TEXT("HorizontalChild should keep script-assigned parent")));
		ASSERT_THAT(IsNotNull(OverlayProbe, TEXT("OverlayProbe should remain in the widget tree")));
		ASSERT_THAT(IsNotNull(OverlayChild, TEXT("OverlayChild should remain in the widget tree")));
		if (OverlayProbe == nullptr || OverlayChild == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(OverlayChild->GetParent() == OverlayProbe, TEXT("OverlayChild should keep script-assigned parent")));
        TestRunner->AddInfo(TEXT("Retained Widget layout scenario: ContainerLayoutOperations assertions=17 globals=3 results=1 nativeChecks=1"));
	}

	TEST_METHOD(OverlayLayerOrderOperations)
	{
		FLayoutRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			int OverlayLayerOrderOperations()
			{
				UOverlay Overlay = Cast<UOverlay>(MakeWidget(UOverlay::StaticClass(), FName("LayeredOverlayProbe")));
				UTextBlock Back = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("OverlayBackLayer")));
				UTextBlock Middle = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("OverlayMiddleLayer")));
				UTextBlock Front = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("OverlayFrontLayer")));
				if (Overlay == nullptr || Back == nullptr || Middle == nullptr || Front == nullptr)
				{
					return 0;
				}

				UOverlaySlot BackSlot = Overlay.AddChildToOverlay(Back);
				UOverlaySlot MiddleSlot = Overlay.AddChildToOverlay(Middle);
				UOverlaySlot FrontSlot = Overlay.AddChildToOverlay(Front);
				if (BackSlot == nullptr || MiddleSlot == nullptr || FrontSlot == nullptr)
				{
					return 10;
				}
				if (Overlay.GetChildrenCount() != 3)
				{
					return 20;
				}
				if (Overlay.GetChildAt(0) != Back || Overlay.GetChildAt(1) != Middle || Overlay.GetChildAt(2) != Front)
				{
					return 30;
				}

				BackSlot.SetPadding(FMargin(1.0f, 2.0f, 3.0f, 4.0f));
				MiddleSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
				FrontSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);
				return 1;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, LayoutFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetOverlayLayerFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget overlay layer fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		AngelscriptWidgetLayoutTests::FScopedRootedObject WidgetRoot(Widget);


		FLayoutModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_OverlayLayerOrder"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("UOverlay layer order script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FLayoutRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteAndExpectInt(
			*TestRunner,
			Engine,
			Module,
			TEXT("int OverlayLayerOrderOperations()"),
			TEXT("UOverlay should preserve multi-child order and slot settings from script"),
			1);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("UOverlay layer order case should execute")));
		if (!bExecuted)
		{
			return;
		}

		UOverlay* OverlayProbe = FindWidgetByName<UOverlay>(*Widget, TEXT("LayeredOverlayProbe"));
		UTextBlock* BackLayer = FindWidgetByName<UTextBlock>(*Widget, TEXT("OverlayBackLayer"));
		UTextBlock* MiddleLayer = FindWidgetByName<UTextBlock>(*Widget, TEXT("OverlayMiddleLayer"));
		UTextBlock* FrontLayer = FindWidgetByName<UTextBlock>(*Widget, TEXT("OverlayFrontLayer"));
		ASSERT_THAT(IsNotNull(OverlayProbe, TEXT("LayeredOverlayProbe should remain in the widget tree")));
		ASSERT_THAT(IsNotNull(BackLayer, TEXT("OverlayBackLayer should remain in the widget tree")));
		ASSERT_THAT(IsNotNull(MiddleLayer, TEXT("OverlayMiddleLayer should remain in the widget tree")));
		ASSERT_THAT(IsNotNull(FrontLayer, TEXT("OverlayFrontLayer should remain in the widget tree")));
		if (OverlayProbe == nullptr || BackLayer == nullptr || MiddleLayer == nullptr || FrontLayer == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(3, OverlayProbe->GetChildrenCount(), TEXT("LayeredOverlayProbe should keep three script-added children")));
		ASSERT_THAT(IsTrue(OverlayProbe->GetChildAt(0) == BackLayer, TEXT("LayeredOverlayProbe should keep the first layer at index 0")));
		ASSERT_THAT(IsTrue(OverlayProbe->GetChildAt(1) == MiddleLayer, TEXT("LayeredOverlayProbe should keep the middle layer at index 1")));
		ASSERT_THAT(IsTrue(OverlayProbe->GetChildAt(2) == FrontLayer, TEXT("LayeredOverlayProbe should keep the front layer at index 2")));

		UOverlaySlot* BackSlot = Cast<UOverlaySlot>(BackLayer->Slot);
		UOverlaySlot* MiddleSlot = Cast<UOverlaySlot>(MiddleLayer->Slot);
		UOverlaySlot* FrontSlot = Cast<UOverlaySlot>(FrontLayer->Slot);
		ASSERT_THAT(IsNotNull(BackSlot, TEXT("OverlayBackLayer should have a UOverlaySlot")));
		ASSERT_THAT(IsNotNull(MiddleSlot, TEXT("OverlayMiddleLayer should have a UOverlaySlot")));
		ASSERT_THAT(IsNotNull(FrontSlot, TEXT("OverlayFrontLayer should have a UOverlaySlot")));
		if (BackSlot == nullptr || MiddleSlot == nullptr || FrontSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BackSlot->Padding == FMargin(1.0f, 2.0f, 3.0f, 4.0f), TEXT("OverlayBackLayer should keep script-assigned padding")));
		ASSERT_THAT(AreEqual(static_cast<int32>(HAlign_Center), static_cast<int32>(MiddleSlot->HorizontalAlignment.GetValue()), TEXT("OverlayMiddleLayer should keep script-assigned horizontal alignment")));
		ASSERT_THAT(AreEqual(static_cast<int32>(VAlign_Bottom), static_cast<int32>(FrontSlot->VerticalAlignment.GetValue()), TEXT("OverlayFrontLayer should keep script-assigned vertical alignment")));
        TestRunner->AddInfo(TEXT("Retained Widget layout scenario: OverlayLayerOrderOperations assertions=17 globals=1 results=1 nativeChecks=1"));
	}

};
}
PRAGMA_ENABLE_DEPRECATION_WARNINGS
#endif
