#include "RuntimeWidgetStyleTestUtils.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/ComboBoxString.h"
#include "Components/VerticalBox.h"
#include "Components/SizeBox.h"
#include "UObject/GarbageCollection.h"
#include "Styling/CoreStyle.h"
#include "Styling/StyleColors.h"
#include "Styling/WidgetStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SComboBox.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetStyleTests
{
    static const TCHAR* StyleControlClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
    static const TCHAR* OriginalStyleSource = TEXT(R"AS(
			int SlateColorAndBrushConstructors()
			{
				FSlateColor LinearColor = FSlateColor(FLinearColor(0.2f, 0.4f, 0.6f, 1.0f));
				FSlateColor TableColor = FSlateColor(EStyleColor::Foreground);
				FSlateBrush ColorBrush = FSlateBrush(FLinearColor(0.9f, 0.1f, 0.2f, 1.0f));
				FSlateBrush StyleBrush = FSlateBrush(FName("WhiteBrush"));

				UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), FName("SlateStyleImageProbe")));
				UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("SlateStyleTextProbe")));
				if (Image == nullptr || Text == nullptr)
				{
					return 0;
				}

				Image.SetBrush(ColorBrush);
				Image.SetBrushTintColor(LinearColor);
				Text.SetColorAndOpacity(TableColor);
				Text.SetFontSize(18);
				return 1;
			}
			)AS");
    static const TCHAR* OriginalComboSource = TEXT(R"AS(
			int ComboBoxStringOptions()
			{
				UComboBoxString Combo = Cast<UComboBoxString>(MakeWidget(UComboBoxString::StaticClass(), FName("ComboProbe")));
				if (Combo == nullptr)
				{
					return 0;
				}

				Combo.AddOption("Low");
				Combo.AddOption("Medium");
				Combo.AddOption("High");
				if (Combo.GetOptionCount() != 3 || Combo.FindOptionIndex("Medium") != 1)
				{
					return 10;
				}

				Combo.SetSelectedOption("High");
				if (Combo.GetSelectedOption() != "High")
				{
					return 20;
				}

				if (!Combo.RemoveOption("Medium"))
				{
					return 30;
				}
				if (Combo.GetOptionCount() != 2 || Combo.FindOptionIndex("Medium") != -1)
				{
					return 40;
				}

				return 1;
			}

			int PanelWidgetBaseOperations()
			{
				UPanelWidget Panel = Cast<UPanelWidget>(MakeWidget(UVerticalBox::StaticClass(), FName("PanelBaseProbe")));
				UTextBlock First = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("PanelBaseFirst")));
				UTextBlock Second = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("PanelBaseSecond")));
				if (Panel == nullptr || First == nullptr || Second == nullptr)
				{
					return 0;
				}

				if (Panel.AddChild(First) == nullptr || Panel.AddChild(Second) == nullptr)
				{
					return 10;
				}
				if (Panel.GetChildrenCount() != 2 || Panel.GetChildAt(1) != Second)
				{
					return 20;
				}
				if (!Panel.RemoveChild(First) || First.GetParent() != nullptr)
				{
					return 30;
				}
				if (Panel.GetChildrenCount() != 1 || Panel.GetChildAt(0) != Second)
				{
					return 40;
				}

				Panel.ClearChildren();
				return !Panel.HasAnyChildren() && Second.GetParent() == nullptr ? 1 : 50;
			}

			int SizeBoxOverrideAccessors()
			{
				USizeBox SizeBox = Cast<USizeBox>(MakeWidget(USizeBox::StaticClass(), FName("SizeBoxRoundTripProbe")));
				if (SizeBox == nullptr)
				{
					return 0;
				}

				SizeBox.SetWidthOverride(321.0f);
				SizeBox.SetHeightOverride(123.0f);
				SizeBox.SetMinDesiredWidth(222.0f);
				return 1;
			}

			int SlateBrushFieldRoundTrip()
			{
				UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), FName("BrushFieldProbe")));
				if (Image == nullptr)
				{
					return 0;
				}

				FSlateBrush Brush = FSlateBrush(FLinearColor(0.15f, 0.25f, 0.35f, 1.0f));
				Brush.ImageSize = FVector2f(48.0f, 24.0f);
				Brush.DrawAs = ESlateBrushDrawType::Box;
				Brush.TintColor = FSlateColor(FLinearColor(0.45f, 0.55f, 0.65f, 1.0f));
				Image.SetBrush(Brush);
				return 1;
			}
			)AS");
    static const TCHAR* AdditionalStyleSource = TEXT(R"AS(            int UpdateStyleValues(UImage Image, UTextBlock Text, bool Alternate)
            {
                FSlateBrush Named = FSlateBrush(FName("WhiteBrush"));
                FSlateBrush Copy = Named;
                Copy.ImageSize = FVector2f(Alternate ? 96.0f : 48.0f, Alternate ? 40.0f : 24.0f);
                Copy.DrawAs = ESlateBrushDrawType::Box;
                Copy.TintColor = FSlateColor(FLinearColor(Alternate ? 0.7f : 0.2f, 0.3f, 0.4f, 1.0f));
                Image.SetBrush(Copy);
                Copy.ImageSize = FVector2f(3.0f, 4.0f);
                Image.SetBrushTintColor(FSlateColor(FLinearColor(0.5f, Alternate ? 0.8f : 0.6f, 0.7f, 0.9f)));
                Text.SetColorAndOpacity(FSlateColor(EStyleColor::Foreground));
                Text.SetFontSize(Alternate ? 31.0f : 18.0f);
                return 1;
            }
            int SeedCombo(UComboBoxString Combo)
            {
                Combo.AddOption("Low");
                Combo.AddOption("Medium");
                Combo.AddOption("High");
                Combo.SetSelectedOption("High");
                return Combo.GetOptionCount() == 3 && Combo.GetSelectedOption() == "High" ? 1 : 0;
            }
            int ChangeCombo(UComboBoxString Combo)
            {
                FString CopiedSelection = Combo.GetSelectedOption();
                if (CopiedSelection != "High" || !Combo.RemoveOption("Medium")) return 0;
                Combo.AddOption("Ultra");
                Combo.SetSelectedOption("Ultra");
                CopiedSelection = "Independent";
                return Combo.GetOptionCount() == 3 && Combo.FindOptionIndex("Medium") == -1
                    && Combo.FindOptionIndex("Ultra") == 2 && Combo.GetSelectedOption() == "Ultra" ? 1 : 0;
            }
            int RemoveSelectedComboOption(UComboBoxString Combo)
            {
                if (!Combo.RemoveOption("Ultra")) return 0;
                return Combo.GetSelectedOption() == "" && Combo.GetOptionCount() == 2 ? 1 : 0;
            }
            int AttachNativeChildren(UPanelWidget Panel, UWidget First, UWidget Second)
            {
                if (Panel.AddChild(First) == nullptr || Panel.AddChild(Second) == nullptr) return 0;
                return Panel.GetChildrenCount() == 2 && First.GetParent() == Panel && Second.GetParent() == Panel ? 1 : 0;
            }
            int RemoveNativeChild(UPanelWidget Panel, UWidget Child)
            {
                if (!Panel.RemoveChild(Child)) return 0;
                return Child.GetParent() == nullptr && Panel.GetChildrenCount() == 1 ? 1 : 0;
            }
            int ClearNativeChildren(UPanelWidget Panel)
            {
                Panel.ClearChildren();
                return !Panel.HasAnyChildren() ? 1 : 0;
            }
)AS");
    static const FExpectedInt OriginalStyleCases[] = {
        {TEXT("int SlateColorAndBrushConstructors()"), TEXT("FSlateColor/FSlateBrush constructors should be callable from script and applicable to widgets"), 1},
        {TEXT("int ComboBoxStringOptions()"), TEXT("UComboBoxString option and selected option methods should execute"), 1},
        {TEXT("int PanelWidgetBaseOperations()"), TEXT("UPanelWidget AddChild/RemoveChild/ClearChildren should execute through the base type"), 1},
        {TEXT("int SizeBoxOverrideAccessors()"), TEXT("USizeBox override setters/getters should round-trip"), 1},
        {TEXT("int SlateBrushFieldRoundTrip()"), TEXT("FSlateBrush ImageSize/DrawAs/TintColor fields should be script-writable"), 1},
    };
    using FComboSlate = SComboBox<TSharedPtr<FString>>;
    bool CallStyle(FAutomationTestBase& Test, FStyleRuntime& Program, const TCHAR* Name,
        TArrayView<const TCHAR* const> Params, TArrayView<UObject* const> Objects, TOptional<bool> Alternate = {})
    {
        int32 Result = 0;
        const bool Executed = Execute(Test, Program, FindGlobal(Test, Program, Name, Params), [&](asIScriptContext& Context)
        {
            for (int32 Index=0; Index<Objects.Num(); ++Index)
                if (!Test.TestEqual(TEXT("Style object argument"), Context.SetArgObject(Index, Objects[Index]), int(asSUCCESS))) return false;
            return !Alternate.IsSet() || Test.TestEqual(TEXT("Style selector argument"), Context.SetArgByte(Objects.Num(), Alternate.GetValue()?1:0), int(asSUCCESS));
        }, Result);
        Test.AddInfo(FString::Printf(TEXT("Widget style helper [%s] Result=%d Expected=1"),Name,Result));
        return Executed && Test.TestEqual(TEXT("Style helper result"), Result, 1);
    }
    FString CompleteStyleBody() { return FString(OriginalStyleSource) + OriginalComboSource + AdditionalStyleSource; }
    struct FStyleFixture
    {
        FStyleRuntime Program;
        TStrongObjectPtr<UUserWidget> Widget;
        TArray<TStrongObjectPtr<UWidget>> Roots;
        UImage* Image=nullptr;
        UTextBlock* Text=nullptr;
        UComboBoxString* Combo=nullptr;
        UVerticalBox* Panel=nullptr;
        UTextBlock* First=nullptr;
        UTextBlock* Second=nullptr;
        TSharedPtr<SImage> ImageSlate;
        TSharedPtr<STextBlock> TextSlate;
        TSharedPtr<FComboSlate> ComboSlate;
        bool Initialize(FAutomationTestBase& Test)
        {
            if (!Program.LoadFixtureProgram(Test, CompleteStyleBody(), StyleControlClassSource)) return false;
            Widget.Reset(CreateWidgetFixture(Test, Program, TEXT("StyleControlFixture")));
            if (!Widget || !ExecuteBatchAndExpectInt(Test, Program, Program, MakeArrayView(OriginalStyleCases))) return false;
            const TCHAR* Names[]={TEXT("SlateStyleImageProbe"),TEXT("SlateStyleTextProbe"),TEXT("ComboProbe"),TEXT("PanelBaseProbe"),TEXT("PanelBaseFirst"),TEXT("PanelBaseSecond")};
            for (const TCHAR* Name:Names)
            {
                UWidget* Found=FindWidgetByName<UWidget>(*Widget.Get(),Name);
                if (!Test.TestNotNull(Name,Found)) return false;
                Roots.Emplace(Found);
            }
            Image=CastChecked<UImage>(Roots[0].Get()); Text=CastChecked<UTextBlock>(Roots[1].Get());
            Combo=CastChecked<UComboBoxString>(Roots[2].Get()); Panel=CastChecked<UVerticalBox>(Roots[3].Get());
            First=CastChecked<UTextBlock>(Roots[4].Get()); Second=CastChecked<UTextBlock>(Roots[5].Get());
            return true;
        }
        bool TakeSlate(FAutomationTestBase& Test)
        {
            const TSharedRef<SWidget> I=Image->TakeWidget(),T=Text->TakeWidget(),C=Combo->TakeWidget();
            if (!Test.TestEqual(TEXT("Actual style Image"),I->GetTypeAsString(),FString(TEXT("SImage")))
                || !Test.TestEqual(TEXT("Actual style Text"),T->GetTypeAsString(),FString(TEXT("STextBlock")))
                || !Test.TestEqual(TEXT("Actual style Combo"),C->GetTypeAsString(),FString(TEXT("SComboBox< TSharedPtr<FString> >")))) return false;
            ImageSlate=StaticCastSharedRef<SImage>(I); TextSlate=StaticCastSharedRef<STextBlock>(T); ComboSlate=StaticCastSharedRef<FComboSlate>(C);
            return true;
        }
        bool UpdateStyle(FAutomationTestBase& Test,bool Alternate)
        {
            const TCHAR* Params[]={TEXT("UImage"),TEXT("UTextBlock"),TEXT("bool")}; UObject* Objects[]={Image,Text};
            return CallStyle(Test,Program,TEXT("UpdateStyleValues"),MakeArrayView(Params),MakeArrayView(Objects),Alternate);
        }
        bool VerifyStyle(FAutomationTestBase& Test,bool Alternate,const FSlateBrush& CoreBefore)
        {
            const FVector2f Size=Alternate?FVector2f(96,40):FVector2f(48,24);
            const FLinearColor Tint(0.5f,Alternate?0.8f:0.6f,0.7f,0.9f);
            const FSlateColor Table(EStyleColor::Foreground);
            const FSlateBrush& Native=Image->GetBrush();
            ImageSlate->SlatePrepass();
            return Test.TestTrue(TEXT("Native named brush copied size"),Native.ImageSize.Equals(Size))
                && Test.TestEqual(TEXT("Native named brush copied draw type"),int32(Native.DrawAs.GetValue()),int32(ESlateBrushDrawType::Box))
                && Test.TestTrue(TEXT("Native named brush tint"),Native.TintColor.GetSpecifiedColor().Equals(Tint))
                && Test.TestTrue(TEXT("Named brush keeps core resource"),Native.GetResourceObject()==CoreBefore.GetResourceObject() && Native.GetResourceName()==CoreBefore.GetResourceName())
                && Test.TestTrue(TEXT("Actual Slate image copied brush desired size"),ImageSlate->GetDesiredSize().Equals(FVector2D(Size),KINDA_SMALL_NUMBER))
                && Test.TestTrue(TEXT("Native style-table color"),Text->GetColorAndOpacity()==Table)
                && Test.TestTrue(TEXT("Actual Slate style-table color"),TextSlate->GetColorAndOpacity()==Table)
                && Test.TestTrue(TEXT("Resolved Slate style-table color"),TextSlate->GetColorAndOpacity().GetColor(FWidgetStyle()).Equals(Table.GetColor(FWidgetStyle())))
                && Test.TestTrue(TEXT("Native font size"),FMath::IsNearlyEqual(Text->GetFontSize(),Alternate?31.0f:18.0f))
                && Test.TestTrue(TEXT("Actual Slate font size"),FMath::IsNearlyEqual(TextSlate->GetFont().Size,Text->GetFont().Size))
                && Test.TestTrue(TEXT("Core named style remains unchanged"),*FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))==CoreBefore);
        }
    };
    struct FNativeStyleFixture
    {
        FStyleRuntime Program;
        TStrongObjectPtr<UVerticalBox> Panel;
        TStrongObjectPtr<UComboBoxString> ComboRoot;
        TStrongObjectPtr<UImage> ImageRoot;
        TWeakObjectPtr<UComboBoxString> Combo;
        TWeakObjectPtr<UImage> Image;
        TSharedPtr<SWidget> Slate;
        bool Initialize(FAutomationTestBase& Test)
        {
            if (!Program.LoadFixtureProgram(Test,CompleteStyleBody(),StyleControlClassSource)) return false;
            Panel.Reset(NewObject<UVerticalBox>(GetTransientPackage(),NAME_None,RF_Transient));
            ComboRoot.Reset(NewObject<UComboBoxString>(GetTransientPackage(),NAME_None,RF_Transient));
            ImageRoot.Reset(NewObject<UImage>(GetTransientPackage(),NAME_None,RF_Transient));
            Combo=ComboRoot.Get(); Image=ImageRoot.Get();
            const TCHAR* SeedParams[]={TEXT("UComboBoxString")}; UObject* SeedObjects[]={Combo.Get()};
            if (!CallStyle(Test,Program,TEXT("SeedCombo"),MakeArrayView(SeedParams),MakeArrayView(SeedObjects))) return false;
            const TCHAR* Params[]={TEXT("UPanelWidget"),TEXT("UWidget"),TEXT("UWidget")}; UObject* Objects[]={Panel.Get(),Combo.Get(),Image.Get()};
            if (!CallStyle(Test,Program,TEXT("AttachNativeChildren"),MakeArrayView(Params),MakeArrayView(Objects))) return false;
            Slate=Panel->TakeWidget(); ComboRoot.Reset(); ImageRoot.Reset(); return true;
        }
        bool VerifyAlive(FAutomationTestBase& Test)
        {
            return Test.TestTrue(TEXT("Native panel keeps Combo and Image alive"),Combo.IsValid()&&Image.IsValid())
                && Test.TestEqual(TEXT("Native parent slot count"),Panel->GetChildrenCount(),2)
                && Test.TestEqual(TEXT("Actual Slate parent child count"),Slate->GetChildren()->Num(),2)
                && Test.TestEqual(TEXT("Native Combo selection survives"),Combo->GetSelectedOption(),FString(TEXT("High")));
        }
    };

TEST_CLASS_WITH_FLAGS(WidgetStyleControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NamedBrushCopiesAndTableColorReachActualSlateAcrossRebuild)
    {
        FStyleFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        const FSlateBrush CoreBefore=*FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.UpdateStyle(*TestRunner,false)));
        ASSERT_THAT(IsTrue(Fixture.VerifyStyle(*TestRunner,false,CoreBefore)));
        ASSERT_THAT(IsTrue(Fixture.UpdateStyle(*TestRunner,true)));
        ASSERT_THAT(IsTrue(Fixture.VerifyStyle(*TestRunner,true,CoreBefore)));
        TWeakPtr<SWidget> OldImage=Fixture.ImageSlate,OldText=Fixture.TextSlate,OldCombo=Fixture.ComboSlate;
        Fixture.Image->ReleaseSlateResources(true); Fixture.Text->ReleaseSlateResources(true); Fixture.Combo->ReleaseSlateResources(true);
        Fixture.ImageSlate.Reset(); Fixture.TextSlate.Reset(); Fixture.ComboSlate.Reset();
        ASSERT_THAT(IsFalse(OldImage.IsValid()||OldText.IsValid()||OldCombo.IsValid()));
        ASSERT_THAT(IsTrue(Fixture.UpdateStyle(*TestRunner,false)));
        ASSERT_THAT(IsFalse(Fixture.Image->GetCachedWidget().IsValid()||Fixture.Text->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.VerifyStyle(*TestRunner,false,CoreBefore)));
        TestRunner->AddInfo(TEXT("Widget style values: nativeAndSlate=1 namedCoreBrushUnchanged=1 localBrushCopyIndependent=1 tableColorResolved=1 twoUpdates=1 releasedRebuilt3=1 uncachedUpdate=1"));
    }
    TEST_METHOD(ComboSelectionAndBasePanelMutationReachActualSlate)
    {
        FStyleFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        ASSERT_THAT(AreEqual(2,Fixture.Combo->GetOptionCount()));
        ASSERT_THAT(AreEqual(INDEX_NONE,Fixture.Combo->FindOptionIndex(TEXT("Medium"))));
        Fixture.Combo->AddOption(TEXT("Medium"));
        ASSERT_THAT(AreEqual(3,Fixture.Combo->GetOptionCount()));
        ASSERT_THAT(AreEqual(2,Fixture.Combo->FindOptionIndex(TEXT("Medium"))));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.ComboSlate->GetSelectedItem().IsValid()));
        ASSERT_THAT(AreEqual(FString(TEXT("High")),*Fixture.ComboSlate->GetSelectedItem()));
        const TCHAR* Params[]={TEXT("UComboBoxString")}; UObject* Objects[]={Fixture.Combo};
        ASSERT_THAT(IsTrue(CallStyle(*TestRunner,Fixture.Program,TEXT("ChangeCombo"),MakeArrayView(Params),MakeArrayView(Objects))));
        ASSERT_THAT(AreEqual(3,Fixture.Combo->GetOptionCount()));
        ASSERT_THAT(AreEqual(FString(TEXT("Ultra")),Fixture.Combo->GetSelectedOption()));
        ASSERT_THAT(IsTrue(Fixture.ComboSlate->GetSelectedItem().IsValid()));
        ASSERT_THAT(AreEqual(FString(TEXT("Ultra")),*Fixture.ComboSlate->GetSelectedItem()));
        ASSERT_THAT(IsTrue(CallStyle(*TestRunner,Fixture.Program,TEXT("RemoveSelectedComboOption"),MakeArrayView(Params),MakeArrayView(Objects))));
        ASSERT_THAT(IsFalse(Fixture.ComboSlate->GetSelectedItem().IsValid()));
        ASSERT_THAT(AreEqual(FString(),Fixture.Combo->GetSelectedOption()));
        const TSharedRef<SWidget> PanelSlate=Fixture.Panel->TakeWidget();
        ASSERT_THAT(AreEqual(0,PanelSlate->GetChildren()->Num()));
        const TCHAR* AddParams[]={TEXT("UPanelWidget"),TEXT("UWidget"),TEXT("UWidget")}; UObject* AddObjects[]={Fixture.Panel,Fixture.First,Fixture.Second};
        ASSERT_THAT(IsTrue(CallStyle(*TestRunner,Fixture.Program,TEXT("AttachNativeChildren"),MakeArrayView(AddParams),MakeArrayView(AddObjects))));
        ASSERT_THAT(AreEqual(2,PanelSlate->GetChildren()->Num()));
        ASSERT_THAT(IsTrue(PanelSlate->GetChildren()->GetChildAt(0)==Fixture.First->GetCachedWidget()));
        ASSERT_THAT(IsTrue(PanelSlate->GetChildren()->GetChildAt(1)==Fixture.Second->GetCachedWidget()));
        const TCHAR* RemoveParams[]={TEXT("UPanelWidget"),TEXT("UWidget")}; UObject* RemoveObjects[]={Fixture.Panel,Fixture.First};
        ASSERT_THAT(IsTrue(CallStyle(*TestRunner,Fixture.Program,TEXT("RemoveNativeChild"),MakeArrayView(RemoveParams),MakeArrayView(RemoveObjects))));
        ASSERT_THAT(IsNull(Fixture.First->GetParent()));
        ASSERT_THAT(AreEqual(1,PanelSlate->GetChildren()->Num()));
        const TCHAR* ClearParams[]={TEXT("UPanelWidget")}; UObject* ClearObjects[]={Fixture.Panel};
        ASSERT_THAT(IsTrue(CallStyle(*TestRunner,Fixture.Program,TEXT("ClearNativeChildren"),MakeArrayView(ClearParams),MakeArrayView(ClearObjects))));
        ASSERT_THAT(IsNull(Fixture.Second->GetParent()));
        ASSERT_THAT(AreEqual(0,PanelSlate->GetChildren()->Num()));
        TestRunner->AddInfo(TEXT("Widget style combo: nativeAndSlateSelection=1 optionAddRemove=1 removeSelectedClears=1 stringCopyIndependent=1 basePanelAddRemoveClear=1 actualSlateChildren=1"));
    }
    TEST_METHOD(NativeBasePanelOwnsChildrenAcrossGcAndRuntimeRetirement)
    {
        FNativeStyleFixture First,Second;
        ASSERT_THAT(IsTrue(First.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(First.Panel.Get()!=Second.Panel.Get()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(First.VerifyAlive(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.VerifyAlive(*TestRunner)));
        First.Program.Runtime.Stop();
        ASSERT_THAT(IsNull(First.Program.Runtime.GetScriptEngine()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(First.VerifyAlive(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.VerifyAlive(*TestRunner)));
        const TCHAR* RemoveParams[]={TEXT("UPanelWidget"),TEXT("UWidget")}; UObject* RemoveObjects[]={Second.Panel.Get(),Second.Combo.Get()};
        ASSERT_THAT(IsTrue(CallStyle(*TestRunner,Second.Program,TEXT("RemoveNativeChild"),MakeArrayView(RemoveParams),MakeArrayView(RemoveObjects))));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(Second.Combo.IsValid()));
        ASSERT_THAT(IsTrue(Second.Image.IsValid()));
        const TCHAR* ClearParams[]={TEXT("UPanelWidget")}; UObject* ClearObjects[]={Second.Panel.Get()};
        ASSERT_THAT(IsTrue(CallStyle(*TestRunner,Second.Program,TEXT("ClearNativeChildren"),MakeArrayView(ClearParams),MakeArrayView(ClearObjects))));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(Second.Image.IsValid()));
        ASSERT_THAT(AreEqual(0,Second.Slate->GetChildren()->Num()));
        ASSERT_THAT(IsTrue(First.VerifyAlive(*TestRunner)));
        First.Panel->ClearChildren();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(First.Combo.IsValid()||First.Image.IsValid()));
        ASSERT_THAT(AreEqual(0,First.Slate->GetChildren()->Num()));
        TestRunner->AddInfo(TEXT("Widget style ownership: runtimes=2 parentRootsOnly=1 fourChildRootsRemoved=1 noWidgetTreeRetention=1 gcBeforeAfterRetirement=1 scriptRemoveClearCollects2=1 retiredNativeClearCollects2=1"));
    }

};
}
#endif
