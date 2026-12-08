#include "RuntimeWidgetFontTestUtils.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Materials/Material.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetFontTests
{
    static const TCHAR* FontControlClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
    static const TCHAR* AdditionalFontSource = TEXT(R"AS(            int UpdateFontFields(UTextBlock Text, UObject FontObject, UObject FontMaterial, UObject OutlineMaterial, bool Alternate)
            {
                FSlateFontInfo Source;
                Source.FontObject = FontObject;
                Source.FontMaterial = FontMaterial;
                Source.Size = Alternate ? 44.0f : 20.0f;
                if (Alternate)
                {
                    Source.TypefaceFontName = FName("Bold");
                }
                else
                {
                    Source.TypefaceFontName = FName("Regular");
                }
                Source.LetterSpacing = Alternate ? 7 : 2;
                Source.SkewAmount = Alternate ? 0.25f : 0.125f;
                Source.bForceMonospaced = Alternate;
                Source.bMaterialIsStencil = !Alternate;
                Source.MonospacedWidth = Alternate ? 1.5f : 1.25f;
                Source.OutlineSettings.OutlineSize = Alternate ? 5 : 2;
                Source.OutlineSettings.OutlineMaterial = OutlineMaterial;
                Source.OutlineSettings.OutlineColor = FLinearColor(Alternate ? 0.6f : 0.2f, 0.4f, Alternate ? 0.2f : 0.6f, 0.8f);
                Source.OutlineSettings.bMiteredCorners = Alternate;
                Source.OutlineSettings.bSeparateFillAlpha = !Alternate;
                Source.OutlineSettings.bApplyOutlineToDropShadows = Alternate;
                if (Source.bForceMonospaced != Alternate || Source.bMaterialIsStencil == Alternate
                    || Source.OutlineSettings.bMiteredCorners != Alternate
                    || Source.OutlineSettings.bSeparateFillAlpha == Alternate
                    || Source.OutlineSettings.bApplyOutlineToDropShadows != Alternate)
                {
                    return 2;
                }
                FSlateFontInfo Copy = Source;
                Text.SetFont(Copy);
                Source.Size = 1.0f;
                Source.FontObject = nullptr;
                Source.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
                Copy.OutlineSettings.OutlineSize = 0;
                Copy.FontMaterial = nullptr;
                Copy.OutlineSettings.OutlineMaterial = nullptr;
                return 1;
            }
)AS");
    struct FFontFixture
    {
        FFontRuntime Program;
        TStrongObjectPtr<UUserWidget> Widget;
        TStrongObjectPtr<UTextBlock> Text;
        TStrongObjectPtr<UFont> FontObject;
        TStrongObjectPtr<UMaterial> FontMaterial;
        TStrongObjectPtr<UMaterial> OutlineMaterial;
        TSharedPtr<STextBlock> Slate;
        bool Initialize(FAutomationTestBase& Test)
        {
            const FString Body = FFontRuntime::BuildOriginalFontBody() + AdditionalFontSource;
            if (!Program.LoadFixtureProgram(Test, Body, FontControlClassSource)) return false;
            Widget.Reset(CreateWidgetFixture(Test, Program, TEXT("FontControlFixture")));
            if (!Widget || !ExecuteAndExpectInt(Test, Program, Program, TEXT("int SetFontFromStruct()"), TEXT("Original font result"), 1)) return false;
            Text.Reset(FindWidgetByName<UTextBlock>(*Widget.Get(), TEXT("FontInfoProbe")));
            FontObject.Reset(NewObject<UFont>(GetTransientPackage(), NAME_None, RF_Transient));
            FontMaterial.Reset(NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient));
            OutlineMaterial.Reset(NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient));
            return Test.TestNotNull(TEXT("Native font text control"), Text.Get())
                && Test.TestNotNull(TEXT("Native font resource"), FontObject.Get())
                && Test.TestNotNull(TEXT("Native font material"), FontMaterial.Get())
                && Test.TestNotNull(TEXT("Native outline material"), OutlineMaterial.Get());
        }
        bool Update(FAutomationTestBase& Test, UObject* InFont, UObject* InMaterial, UObject* InOutlineMaterial, bool Alternate)
        {
            const TCHAR* Params[] = {TEXT("UTextBlock"), TEXT("UObject"), TEXT("UObject"), TEXT("UObject"), TEXT("bool")};
            UObject* Objects[] = {Text.Get(), InFont, InMaterial, InOutlineMaterial};
            int32 Result = 0;
            return Execute(Test, Program, FindGlobal(Test, Program, TEXT("UpdateFontFields"), MakeArrayView(Params)), [&](asIScriptContext& Context)
            {
                for (int32 Index = 0; Index < UE_ARRAY_COUNT(Objects); ++Index)
                {
                    if (!Test.TestEqual(TEXT("Font resource object argument"), Context.SetArgObject(Index, Objects[Index]), int(asSUCCESS))) return false;
                }
                return Test.TestEqual(TEXT("Font selector argument"), Context.SetArgByte(4, Alternate ? 1 : 0), int(asSUCCESS));
            }, Result) && Test.TestEqual(TEXT("Font control helper result"), Result, 1);
        }
        bool Update(FAutomationTestBase& Test, bool Alternate)
        { return Update(Test, FontObject.Get(), FontMaterial.Get(), OutlineMaterial.Get(), Alternate); }
        bool TakeSlate(FAutomationTestBase& Test)
        {
            const TSharedRef<SWidget> NativeSlate = Text->TakeWidget();
            if (!Test.TestEqual(TEXT("Actual font Slate type"), NativeSlate->GetTypeAsString(), FString(TEXT("STextBlock")))) return false;
            Slate = StaticCastSharedRef<STextBlock>(NativeSlate);
            return true;
        }
        bool VerifyValue(FAutomationTestBase& Test, const FSlateFontInfo& Font, UObject* InFont, UObject* InMaterial, UObject* InOutlineMaterial, bool Alternate, const TCHAR* Label)
        {
            const FName Typeface = Alternate ? FName(TEXT("Bold")) : FName(TEXT("Regular"));
            const FLinearColor Color = Alternate ? FLinearColor(0.6f,0.4f,0.2f,0.8f) : FLinearColor(0.2f,0.4f,0.6f,0.8f);
            return Test.TestTrue(Label, Font.FontObject.Get() == InFont && Font.FontMaterial.Get() == InMaterial && Font.OutlineSettings.OutlineMaterial.Get() == InOutlineMaterial)
                && Test.TestTrue(TEXT("Copied font size"), FMath::IsNearlyEqual(Font.Size, Alternate ? 44.0f : 20.0f))
                && Test.TestTrue(TEXT("Copied typeface"), Font.TypefaceFontName == Typeface)
                && Test.TestEqual(TEXT("Copied letter spacing"), Font.LetterSpacing, Alternate ? 7 : 2)
                && Test.TestTrue(TEXT("Copied skew"), FMath::IsNearlyEqual(Font.SkewAmount, Alternate ? 0.25f : 0.125f))
                && Test.TestEqual(TEXT("Independent mono flag"), Font.bForceMonospaced, Alternate)
                && Test.TestEqual(TEXT("Independent stencil flag"), Font.bMaterialIsStencil, !Alternate)
                && Test.TestTrue(TEXT("Copied mono width"), FMath::IsNearlyEqual(Font.MonospacedWidth, Alternate ? 1.5f : 1.25f))
                && Test.TestEqual(TEXT("Copied nested outline size"), Font.OutlineSettings.OutlineSize, Alternate ? 5 : 2)
                && Test.TestTrue(TEXT("Copied nested outline color"), Font.OutlineSettings.OutlineColor.Equals(Color, KINDA_SMALL_NUMBER))
                && Test.TestEqual(TEXT("Independent miter flag"), Font.OutlineSettings.bMiteredCorners, Alternate)
                && Test.TestEqual(TEXT("Independent fill flag"), Font.OutlineSettings.bSeparateFillAlpha, !Alternate)
                && Test.TestEqual(TEXT("Independent shadow flag"), Font.OutlineSettings.bApplyOutlineToDropShadows, Alternate);
        }
        bool Verify(FAutomationTestBase& Test, UObject* InFont, UObject* InMaterial, UObject* InOutlineMaterial, bool Alternate)
        {
            if (!VerifyValue(Test, Text->GetFont(), InFont, InMaterial, InOutlineMaterial, Alternate, TEXT("Native font resource identity"))) return false;
            return !Slate || VerifyValue(Test, Slate->GetFont(), InFont, InMaterial, InOutlineMaterial, Alternate, TEXT("Actual Slate font resource identity"));
        }
        bool Verify(FAutomationTestBase& Test, bool Alternate)
        { return Verify(Test, FontObject.Get(), FontMaterial.Get(), OutlineMaterial.Get(), Alternate); }
        bool ReleaseSlate(FAutomationTestBase& Test)
        {
            TWeakPtr<STextBlock> Weak = Slate;
            Text->ReleaseSlateResources(true); Slate.Reset();
            return Test.TestFalse(TEXT("Old text Slate resource expires"), Weak.IsValid())
                && Test.TestFalse(TEXT("Text Slate cache cleared"), Text->GetCachedWidget().IsValid());
        }
    };

TEST_CLASS_WITH_FLAGS(WidgetFontControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(FontAndOutlineCopiesReachSlateWithIndependentBooleanFields)
    {
        FFontFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.Update(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.Update(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner, true)));
        TestRunner->AddInfo(TEXT("Widget font live values: nativeAndSlate=1 scalarNameOutline=1 threeResources=1 fiveBooleanFieldsIndependent=1 twoAssignments=1 localCopiesIndependent=1"));
    }
    TEST_METHOD(UncachedFontStateAndNestedCopiesSurviveSlateRebuild)
    {
        FFontFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        ASSERT_THAT(IsFalse(Fixture.Text->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsTrue(Fixture.Update(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner, true)));
        ASSERT_THAT(IsFalse(Fixture.Text->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.ReleaseSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.Update(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner, false)));
        ASSERT_THAT(IsFalse(Fixture.Text->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner, false)));
        TestRunner->AddInfo(TEXT("Widget font resources: noImplicitSlate=1 releasedRebuilt=1 nativeAndSlateValuesPreserved=1 nestedCopyIndependent=1 laterUpdate=1"));
    }
    TEST_METHOD(FontObjectsAndMaterialsFollowNativeTextAcrossGcAndRetirement)
    {
        FFontFixture First, Second;
        ASSERT_THAT(IsTrue(First.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(First.Update(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Second.Update(*TestRunner, true)));
        ASSERT_THAT(IsTrue(First.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(First.Text.Get() != Second.Text.Get() && First.Slate != Second.Slate));
        TWeakObjectPtr<UFont> FirstFont(First.FontObject.Get()), SecondFont(Second.FontObject.Get());
        TWeakObjectPtr<UMaterial> FirstMaterial(First.FontMaterial.Get()), SecondMaterial(Second.FontMaterial.Get());
        TWeakObjectPtr<UMaterial> FirstOutline(First.OutlineMaterial.Get()), SecondOutline(Second.OutlineMaterial.Get());
        First.FontObject.Reset(); First.FontMaterial.Reset(); First.OutlineMaterial.Reset();
        Second.FontObject.Reset(); Second.FontMaterial.Reset(); Second.OutlineMaterial.Reset();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(FirstFont.IsValid() && FirstMaterial.IsValid() && FirstOutline.IsValid()));
        ASSERT_THAT(IsTrue(SecondFont.IsValid() && SecondMaterial.IsValid() && SecondOutline.IsValid()));
        First.Program.Runtime.Stop();
        ASSERT_THAT(IsNull(First.Program.Runtime.GetScriptEngine()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(FirstFont.IsValid() && FirstMaterial.IsValid() && FirstOutline.IsValid()));
        ASSERT_THAT(IsTrue(SecondFont.IsValid() && SecondMaterial.IsValid() && SecondOutline.IsValid()));
        ASSERT_THAT(IsTrue(First.Verify(*TestRunner, FirstFont.Get(), FirstMaterial.Get(), FirstOutline.Get(), false)));
        ASSERT_THAT(IsTrue(Second.Verify(*TestRunner, SecondFont.Get(), SecondMaterial.Get(), SecondOutline.Get(), true)));
        First.Text->SetFont(FSlateFontInfo());
        ASSERT_THAT(IsNull(First.Slate->GetFont().FontObject.Get()));
        ASSERT_THAT(IsNull(First.Slate->GetFont().FontMaterial.Get()));
        ASSERT_THAT(IsNull(First.Slate->GetFont().OutlineSettings.OutlineMaterial.Get()));
        ASSERT_THAT(IsTrue(First.ReleaseSlate(*TestRunner)));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(FirstFont.IsValid()));
        ASSERT_THAT(IsFalse(FirstMaterial.IsValid()));
        ASSERT_THAT(IsFalse(FirstOutline.IsValid()));
        ASSERT_THAT(IsTrue(SecondFont.IsValid() && SecondMaterial.IsValid() && SecondOutline.IsValid()));
        ASSERT_THAT(IsTrue(Second.Update(*TestRunner, SecondFont.Get(), SecondMaterial.Get(), SecondOutline.Get(), false)));
        ASSERT_THAT(IsTrue(Second.Verify(*TestRunner, SecondFont.Get(), SecondMaterial.Get(), SecondOutline.Get(), false)));
        TestRunner->AddInfo(TEXT("Widget font isolation: runtimes=2 explicitTextRoots=1 sixResourceRootsRemoved=1 gcBeforeAfterRetirement=1 clearingRetiredFontAndSlateReleasesThreeResources=1 survivorUpdates=1"));
    }

};
}
#endif
