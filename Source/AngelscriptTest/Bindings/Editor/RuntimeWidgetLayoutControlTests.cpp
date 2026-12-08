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
#include "Components/Spacer.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Layout/ArrangedChildren.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetLayoutTests
{
    static const TCHAR* LayoutControlClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
    static const TCHAR* OriginalContainerSource = TEXT(R"AS(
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
    static const TCHAR* OriginalOverlaySource = TEXT(R"AS(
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
    static const TCHAR* AdditionalLayoutSource = TEXT(R"AS(            int UpdateCanvasSlot(UCanvasPanelSlot Slot, bool Alternate)
            {
                if (Alternate)
                {
                    Slot.SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
                    Slot.SetPosition(FVector2D(20.0f, 30.0f));
                    Slot.SetSize(FVector2D(100.0f, 50.0f));
                }
                else
                {
                    Slot.SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
                    Slot.SetPosition(FVector2D(12.0f, 34.0f));
                    Slot.SetSize(FVector2D(56.0f, 78.0f));
                }
                return 1;
            }
            int UpdateOverlaySlots(UOverlaySlot Back, UOverlaySlot Middle, UOverlaySlot Front, bool Alternate)
            {
                Back.SetPadding(FMargin(Alternate ? 5.0f : 1.0f, Alternate ? 6.0f : 2.0f, Alternate ? 7.0f : 3.0f, Alternate ? 8.0f : 4.0f));
                if (Alternate)
                {
                    Middle.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Right);
                    Front.SetVerticalAlignment(EVerticalAlignment::VAlign_Top);
                }
                else
                {
                    Middle.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
                    Front.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);
                }
                return 1;
            }
            int AddNativeBoxChildren(UVerticalBox Box, UTextBlock First, UTextBlock Second)
            {
                if (Box.AddChildToVerticalBox(First) == nullptr || Box.AddChildToVerticalBox(Second) == nullptr) return 0;
                return First.GetParent() == Box && Second.GetParent() == Box && Box.GetChildAt(0) == First && Box.GetChildAt(1) == Second ? 1 : 0;
            }
            int FillNativeOverlay(UOverlay Overlay, UTextBlock Back, UTextBlock Middle, UTextBlock Front)
            {
                if (Overlay.AddChildToOverlay(Back) == nullptr || Overlay.AddChildToOverlay(Middle) == nullptr || Overlay.AddChildToOverlay(Front) == nullptr) return 0;
                return Overlay.GetChildrenCount() == 3 && Back.GetParent() == Overlay && Front.GetParent() == Overlay ? 1 : 0;
            }
            int RemoveFirstNativeChild(UPanelWidget Panel)
            {
                return Panel.RemoveChildAt(0) ? 1 : 0;
            }
            int ClearNativePanel(UPanelWidget Panel)
            {
                Panel.ClearChildren();
                return !Panel.HasAnyChildren() && Panel.GetChildrenCount() == 0 ? 1 : 0;
            }
)AS");
    static const FExpectedInt OriginalLayoutCases[] = {
        {TEXT("int CanvasSlotOperations()"), TEXT("UCanvasPanel AddChildToCanvas and slot setters should execute"), 1},
        {TEXT("int BoxChildOperations()"), TEXT("UVerticalBox child add/remove/clear operations should execute"), 1},
        {TEXT("int HorizontalOverlayAndScrollOperations()"), TEXT("HorizontalBox, Overlay, ScrollBox and SizeBox methods should execute"), 1},
        {TEXT("int OverlayLayerOrderOperations()"), TEXT("UOverlay should preserve multi-child order and slot settings from script"), 1},
    };
    bool CallLayout(FAutomationTestBase& Test, FLayoutRuntime& Program, const TCHAR* Name,
        TArrayView<const TCHAR* const> Params, TArrayView<UObject* const> Objects, TOptional<bool> Alternate = {})
    {
        int32 Result = 0;
        return Execute(Test, Program, FindGlobal(Test, Program, Name, Params), [&](asIScriptContext& Context)
        {
            for (int32 Index = 0; Index < Objects.Num(); ++Index)
            {
                if (!Test.TestEqual(TEXT("Layout object argument"), Context.SetArgObject(Index, Objects[Index]), int(asSUCCESS))) return false;
            }
            return !Alternate.IsSet() || Test.TestEqual(TEXT("Layout selector argument"), Context.SetArgByte(Objects.Num(), Alternate.GetValue() ? 1 : 0), int(asSUCCESS));
        }, Result) && Test.TestEqual(TEXT("Layout helper result"), Result, 1);
    }
    FString CompleteLayoutBody() { return FString(OriginalContainerSource) + OriginalOverlaySource + AdditionalLayoutSource; }
    struct FLayoutFixture
    {
        FLayoutRuntime Program;
        TStrongObjectPtr<UUserWidget> Widget;
        TArray<TStrongObjectPtr<UWidget>> Roots;
        UCanvasPanel* Canvas = nullptr;
        UTextBlock* CanvasChild = nullptr;
        UCanvasPanelSlot* CanvasSlot = nullptr;
        UVerticalBox* Vertical = nullptr;
        USizeBox* Size = nullptr;
        UOverlay* Layers = nullptr;
        UTextBlock* LayerChildren[3] = {};
        TSharedPtr<SConstraintCanvas> CanvasSlate;
        TSharedPtr<SOverlay> OverlaySlate;
        TSharedPtr<SBox> SizeSlate;
        bool Initialize(FAutomationTestBase& Test)
        {
            if (!Program.LoadFixtureProgram(Test, CompleteLayoutBody(), LayoutControlClassSource)) return false;
            Widget.Reset(CreateWidgetFixture(Test, Program, TEXT("LayoutControlFixture")));
            if (!Widget || !ExecuteBatchAndExpectInt(Test, Program, Program, MakeArrayView(OriginalLayoutCases))) return false;
            const TCHAR* Names[] = {TEXT("CanvasProbe"),TEXT("CanvasChild"),TEXT("VerticalProbe"),TEXT("VerticalFirst"),TEXT("VerticalSecond"),TEXT("HorizontalProbe"),TEXT("HorizontalChild"),TEXT("OverlayProbe"),TEXT("OverlayChild"),TEXT("ScrollProbe"),TEXT("SizeBoxProbe"),TEXT("LayeredOverlayProbe"),TEXT("OverlayBackLayer"),TEXT("OverlayMiddleLayer"),TEXT("OverlayFrontLayer")};
            for (const TCHAR* Name : Names)
            {
                UWidget* Found = FindWidgetByName<UWidget>(*Widget.Get(), Name);
                if (!Test.TestNotNull(Name, Found)) return false;
                Roots.Emplace(Found);
            }
            Canvas = CastChecked<UCanvasPanel>(Roots[0].Get()); CanvasChild = CastChecked<UTextBlock>(Roots[1].Get());
            CanvasSlot = Cast<UCanvasPanelSlot>(CanvasChild->Slot); Vertical = CastChecked<UVerticalBox>(Roots[2].Get());
            Size = CastChecked<USizeBox>(Roots[10].Get()); Layers = CastChecked<UOverlay>(Roots[11].Get());
            for (int32 Index=0; Index<3; ++Index) LayerChildren[Index] = CastChecked<UTextBlock>(Roots[12+Index].Get());
            return Test.TestNotNull(TEXT("Native Canvas slot"), CanvasSlot);
        }
        bool TakeSlate(FAutomationTestBase& Test)
        {
            if (!Size->GetChildrenCount())
            {
                USpacer* Spacer = NewObject<USpacer>(Size, NAME_None, RF_Transient); Spacer->SetSize(FVector2D(10,20));
                if (!Test.TestNotNull(TEXT("Native SizeBox content slot"), Size->AddChild(Spacer))) return false;
            }
            const TSharedRef<SWidget> C = Canvas->TakeWidget(), O = Layers->TakeWidget(), B = Size->TakeWidget();
            if (!Test.TestEqual(TEXT("Actual Canvas Slate"), C->GetTypeAsString(), FString(TEXT("SConstraintCanvas")))
                || !Test.TestEqual(TEXT("Actual Overlay Slate"), O->GetTypeAsString(), FString(TEXT("SOverlay")))
                || !Test.TestEqual(TEXT("Actual SizeBox Slate"), B->GetTypeAsString(), FString(TEXT("SBox")))) return false;
            CanvasSlate = StaticCastSharedRef<SConstraintCanvas>(C); OverlaySlate = StaticCastSharedRef<SOverlay>(O); SizeSlate = StaticCastSharedRef<SBox>(B);
            return true;
        }
        bool UpdateCanvas(FAutomationTestBase& Test, bool Alternate)
        {
            const TCHAR* Params[] = {TEXT("UCanvasPanelSlot"),TEXT("bool")}; UObject* Objects[] = {CanvasSlot};
            return CallLayout(Test, Program, TEXT("UpdateCanvasSlot"), MakeArrayView(Params), MakeArrayView(Objects), Alternate);
        }
        bool UpdateOverlay(FAutomationTestBase& Test, bool Alternate)
        {
            const TCHAR* Params[] = {TEXT("UOverlaySlot"),TEXT("UOverlaySlot"),TEXT("UOverlaySlot"),TEXT("bool")};
            UObject* Objects[] = {LayerChildren[0]->Slot,LayerChildren[1]->Slot,LayerChildren[2]->Slot};
            return CallLayout(Test, Program, TEXT("UpdateOverlaySlots"), MakeArrayView(Params), MakeArrayView(Objects), Alternate);
        }
        bool VerifyCanvas(FAutomationTestBase& Test, bool Alternate)
        {
            const FVector2D Position = Alternate ? FVector2D(20,30) : FVector2D(12,34);
            const FVector2D SizeValue = Alternate ? FVector2D(100,50) : FVector2D(56,78);
            const FAnchors Anchors = CanvasSlot->GetAnchors();
            if (!Test.TestTrue(TEXT("Native Canvas position"), CanvasSlot->GetPosition().Equals(Position))
                || !Test.TestTrue(TEXT("Native Canvas size/offsets"), CanvasSlot->GetSize().Equals(SizeValue))
                || !Test.TestTrue(TEXT("Native Canvas anchors"), Anchors.Minimum.Equals(FVector2D::ZeroVector) && Anchors.Maximum.Equals(Alternate ? FVector2D::ZeroVector : FVector2D(1,1)))) return false;
            if (!CanvasSlate) return true;
            if (!Test.TestEqual(TEXT("Actual Canvas child count"), CanvasSlate->GetChildren()->Num(), 1)) return false;
            const auto& Slot = static_cast<const SConstraintCanvas::FSlot&>(CanvasSlate->GetChildren()->GetSlotAt(0));
            if (!Test.TestTrue(TEXT("Actual Canvas slot offsets"), Slot.GetOffset() == (Alternate ? FMargin(20,30,100,50) : FMargin(12,34,56,78)))
                || !Test.TestTrue(TEXT("Actual Canvas slot anchors"), Slot.GetAnchors() == Anchors)) return false;
            CanvasSlate->SlatePrepass();
            const FGeometry Geometry = FGeometry::MakeRoot(FVector2D(800,600), FSlateLayoutTransform());
            FArrangedChildren Arranged(EVisibility::Visible); CanvasSlate->ArrangeChildren(Geometry, Arranged);
            if (!Test.TestEqual(TEXT("Arranged Canvas child count"), Arranged.Num(), 1)) return false;
            const FVector2D Expected = Alternate ? FVector2D(100,50) : FVector2D(732,488);
            return Test.TestTrue(TEXT("Actual Canvas child identity"), Arranged[0].Widget == CanvasChild->GetCachedWidget())
                && Test.TestTrue(TEXT("Actual Canvas arranged position"), Geometry.AbsoluteToLocal(Arranged[0].Geometry.GetAbsolutePosition()).Equals(Position, KINDA_SMALL_NUMBER))
                && Test.TestTrue(TEXT("Actual Canvas fixed/stretched size"), Arranged[0].Geometry.GetLocalSize().Equals(Expected, KINDA_SMALL_NUMBER));
        }
        bool VerifyOverlay(FAutomationTestBase& Test, bool Alternate)
        {
            if (!Test.TestEqual(TEXT("Native Overlay child count"), Layers->GetChildrenCount(), 3)) return false;
            const FMargin Padding = Alternate ? FMargin(5,6,7,8) : FMargin(1,2,3,4);
            for (int32 Index=0; Index<3; ++Index)
            {
                if (!Test.TestTrue(TEXT("Native Overlay layer order and parent"), Layers->GetChildAt(Index) == LayerChildren[Index] && LayerChildren[Index]->GetParent() == Layers)) return false;
            }
            UOverlaySlot* Back = CastChecked<UOverlaySlot>(LayerChildren[0]->Slot);
            UOverlaySlot* Middle = CastChecked<UOverlaySlot>(LayerChildren[1]->Slot);
            UOverlaySlot* Front = CastChecked<UOverlaySlot>(LayerChildren[2]->Slot);
            const EHorizontalAlignment H = Alternate ? HAlign_Right : HAlign_Center;
            const EVerticalAlignment V = Alternate ? VAlign_Top : VAlign_Bottom;
            if (!Test.TestTrue(TEXT("Native Overlay padding"), Back->GetPadding() == Padding)
                || !Test.TestEqual(TEXT("Native Overlay horizontal alignment"), Middle->GetHorizontalAlignment(), H)
                || !Test.TestEqual(TEXT("Native Overlay vertical alignment"), Front->GetVerticalAlignment(), V)) return false;
            if (!OverlaySlate) return true;
            if (!Test.TestEqual(TEXT("Actual Overlay child count"), OverlaySlate->GetChildren()->Num(), 3)) return false;
            for (int32 Index=0; Index<3; ++Index)
            {
                if (!Test.TestTrue(TEXT("Actual Overlay child order"), OverlaySlate->GetChildren()->GetChildAt(Index) == LayerChildren[Index]->GetCachedWidget())) return false;
            }
            const auto& B = static_cast<const SOverlay::FOverlaySlot&>(OverlaySlate->GetChildren()->GetSlotAt(0));
            const auto& M = static_cast<const SOverlay::FOverlaySlot&>(OverlaySlate->GetChildren()->GetSlotAt(1));
            const auto& F = static_cast<const SOverlay::FOverlaySlot&>(OverlaySlate->GetChildren()->GetSlotAt(2));
            return Test.TestTrue(TEXT("Actual Overlay slot padding"), B.GetPadding() == Padding)
                && Test.TestEqual(TEXT("Actual Overlay horizontal alignment"), M.GetHorizontalAlignment(), H)
                && Test.TestEqual(TEXT("Actual Overlay vertical alignment"), F.GetVerticalAlignment(), V);
        }
        bool ReleaseSlate(FAutomationTestBase& Test)
        {
            TWeakPtr<SWidget> C = CanvasSlate, O = OverlaySlate, B = SizeSlate;
            Canvas->ReleaseSlateResources(true); Layers->ReleaseSlateResources(true); Size->ReleaseSlateResources(true);
            CanvasSlate.Reset(); OverlaySlate.Reset(); SizeSlate.Reset();
            return Test.TestFalse(TEXT("Old Canvas expires"), C.IsValid()) && Test.TestFalse(TEXT("Old Overlay expires"), O.IsValid()) && Test.TestFalse(TEXT("Old SizeBox expires"), B.IsValid());
        }
    };
    struct FNativeOverlayFixture
    {
        FLayoutRuntime Program;
        TStrongObjectPtr<UOverlay> Panel;
        TArray<TStrongObjectPtr<UTextBlock>> ChildRoots;
        TArray<TWeakObjectPtr<UTextBlock>> Children;
        TSharedPtr<SOverlay> Slate;
        bool Initialize(FAutomationTestBase& Test)
        {
            if (!Program.LoadFixtureProgram(Test, CompleteLayoutBody(), LayoutControlClassSource)) return false;
            Panel.Reset(NewObject<UOverlay>(GetTransientPackage(), NAME_None, RF_Transient));
            for (int32 Index=0; Index<3; ++Index)
            {
                UTextBlock* Child = NewObject<UTextBlock>(GetTransientPackage(), NAME_None, RF_Transient);
                ChildRoots.Emplace(Child); Children.Add(Child);
            }
            const TCHAR* Params[] = {TEXT("UOverlay"),TEXT("UTextBlock"),TEXT("UTextBlock"),TEXT("UTextBlock")};
            UObject* Objects[] = {Panel.Get(),Children[0].Get(),Children[1].Get(),Children[2].Get()};
            if (!CallLayout(Test, Program, TEXT("FillNativeOverlay"), MakeArrayView(Params), MakeArrayView(Objects))) return false;
            const TSharedRef<SWidget> NativeSlate = Panel->TakeWidget();
            if (!Test.TestEqual(TEXT("Native GC Overlay Slate type"), NativeSlate->GetTypeAsString(), FString(TEXT("SOverlay")))) return false;
            Slate = StaticCastSharedRef<SOverlay>(NativeSlate); ChildRoots.Reset();
            return true;
        }
        bool VerifyAlive(FAutomationTestBase& Test)
        {
            for (const auto& Child : Children) if (!Test.TestTrue(TEXT("Native panel retains child through slots"), Child.IsValid())) return false;
            return Test.TestEqual(TEXT("Native owned Overlay child count"), Panel->GetChildrenCount(), 3)
                && Test.TestEqual(TEXT("Slate owned Overlay child count"), Slate->GetChildren()->Num(), 3);
        }
    };

TEST_CLASS_WITH_FLAGS(WidgetLayoutControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(CanvasFixedAndStretchedGeometryAndSizeBoxReachActualSlate)
    {
        FLayoutFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.VerifyCanvas(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.UpdateCanvas(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.VerifyCanvas(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.UpdateCanvas(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.VerifyCanvas(*TestRunner, false)));
        Fixture.SizeSlate->SlatePrepass();
        ASSERT_THAT(IsTrue(Fixture.SizeSlate->GetDesiredSize().Equals(FVector2D(200,50), KINDA_SMALL_NUMBER)));
        TestRunner->AddInfo(TEXT("Widget layout geometry: nativeAndSlateCanvas=1 fixedAndStretched=1 arrangedIdentityPositionSize=1 parentGeometry800x600=1 sizeBoxDesired200x50=1 twoUpdates=1"));
    }
    TEST_METHOD(OverlaySlotsAndLiveBoxHierarchySurviveSlateRebuild)
    {
        FLayoutFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.VerifyOverlay(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.UpdateOverlay(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.VerifyOverlay(*TestRunner, true)));
        const TSharedRef<SWidget> BoxSlate = Fixture.Vertical->TakeWidget();
        ASSERT_THAT(AreEqual(FString(TEXT("SVerticalBox")), BoxSlate->GetTypeAsString()));
        ASSERT_THAT(AreEqual(0, BoxSlate->GetChildren()->Num()));
        UTextBlock* First = CastChecked<UTextBlock>(Fixture.Roots[3].Get());
        UTextBlock* Second = CastChecked<UTextBlock>(Fixture.Roots[4].Get());
        const TCHAR* AddParams[] = {TEXT("UVerticalBox"),TEXT("UTextBlock"),TEXT("UTextBlock")};
        UObject* AddObjects[] = {Fixture.Vertical,First,Second};
        ASSERT_THAT(IsTrue(CallLayout(*TestRunner, Fixture.Program, TEXT("AddNativeBoxChildren"), MakeArrayView(AddParams), MakeArrayView(AddObjects))));
        ASSERT_THAT(AreEqual(2, BoxSlate->GetChildren()->Num()));
        ASSERT_THAT(IsTrue(BoxSlate->GetChildren()->GetChildAt(0) == First->GetCachedWidget()));
        ASSERT_THAT(IsTrue(BoxSlate->GetChildren()->GetChildAt(1) == Second->GetCachedWidget()));
        const TCHAR* PanelParams[] = {TEXT("UPanelWidget")}; UObject* PanelObjects[] = {Fixture.Vertical};
        ASSERT_THAT(IsTrue(CallLayout(*TestRunner, Fixture.Program, TEXT("RemoveFirstNativeChild"), MakeArrayView(PanelParams), MakeArrayView(PanelObjects))));
        ASSERT_THAT(IsNull(First->GetParent()));
        ASSERT_THAT(IsTrue(Second->GetParent() == Fixture.Vertical));
        ASSERT_THAT(AreEqual(1, BoxSlate->GetChildren()->Num()));
        ASSERT_THAT(IsTrue(BoxSlate->GetChildren()->GetChildAt(0) == Second->GetCachedWidget()));
        ASSERT_THAT(IsTrue(CallLayout(*TestRunner, Fixture.Program, TEXT("ClearNativePanel"), MakeArrayView(PanelParams), MakeArrayView(PanelObjects))));
        ASSERT_THAT(IsNull(Second->GetParent()));
        ASSERT_THAT(AreEqual(0, BoxSlate->GetChildren()->Num()));
        ASSERT_THAT(IsTrue(Fixture.ReleaseSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.UpdateCanvas(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.UpdateOverlay(*TestRunner, false)));
        ASSERT_THAT(IsFalse(Fixture.Canvas->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsFalse(Fixture.Layers->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.VerifyCanvas(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.VerifyOverlay(*TestRunner, false)));
        TestRunner->AddInfo(TEXT("Widget layout slots: nativeAndSlateOverlayOrder=1 publicSlotPaddingAlignment=1 liveBoxAddRemoveClear=1 releasedRebuilt3=1 uncachedUpdates=1"));
    }
    TEST_METHOD(NativePanelsRetainAndReleaseChildrenAcrossGcAndRuntimeRetirement)
    {
        FNativeOverlayFixture First, Second;
        ASSERT_THAT(IsTrue(First.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(First.Panel.Get() != Second.Panel.Get() && First.Slate != Second.Slate));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(First.VerifyAlive(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.VerifyAlive(*TestRunner)));
        First.Program.Runtime.Stop();
        ASSERT_THAT(IsNull(First.Program.Runtime.GetScriptEngine()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(First.VerifyAlive(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.VerifyAlive(*TestRunner)));
        const TWeakObjectPtr<UTextBlock> Removed = Second.Children[0];
        const TCHAR* Params[] = {TEXT("UPanelWidget")}; UObject* Objects[] = {Second.Panel.Get()};
        ASSERT_THAT(IsTrue(CallLayout(*TestRunner, Second.Program, TEXT("RemoveFirstNativeChild"), MakeArrayView(Params), MakeArrayView(Objects))));
        ASSERT_THAT(AreEqual(2, Second.Slate->GetChildren()->Num()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(Removed.IsValid()));
        ASSERT_THAT(IsTrue(Second.Children[1].IsValid() && Second.Children[2].IsValid()));
        ASSERT_THAT(IsTrue(CallLayout(*TestRunner, Second.Program, TEXT("ClearNativePanel"), MakeArrayView(Params), MakeArrayView(Objects))));
        ASSERT_THAT(AreEqual(0, Second.Slate->GetChildren()->Num()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(Second.Children[1].IsValid() || Second.Children[2].IsValid()));
        ASSERT_THAT(IsTrue(First.VerifyAlive(*TestRunner)));
        First.Panel->ClearChildren();
        ASSERT_THAT(AreEqual(0, First.Slate->GetChildren()->Num()));
        CollectGarbage(RF_NoFlags);
        for (const auto& Child : First.Children)
        {
            ASSERT_THAT(IsFalse(Child.IsValid()));
        }
        TestRunner->AddInfo(TEXT("Widget layout ownership: runtimes=2 parentRootsOnly=1 sixChildRootsRemoved=1 noWidgetTreeRetention=1 gcBeforeAfterRetirement=1 scriptRemoveClearCollects3=1 retiredNativeClearCollects3=1 survivorUpdates=1"));
    }

};
}
#endif
