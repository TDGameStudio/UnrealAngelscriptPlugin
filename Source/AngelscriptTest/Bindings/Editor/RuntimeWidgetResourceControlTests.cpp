#include "RuntimeWidgetResourceTestUtils.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Engine/Texture2D.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetResourceTests
{
    static const TCHAR* ResourceControlClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
    static const TCHAR* OriginalImageResourceSource = TEXT(R"AS(
			int ImageResourceBrushRoundTrip(UTexture2D Texture)
			{
				UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), FName("ImageResourceProbe")));
				if (Image == nullptr || Texture == nullptr)
				{
					return 0;
				}

				Image.SetBrushFromTexture(Texture, true);
				FSlateBrush TextureBrush(Texture, FVector2D(32.0f, 16.0f), FLinearColor(0.2f, 0.4f, 0.6f, 1.0f));
				Image.SetBrush(TextureBrush);
				return 1;
			}
			)AS");
    static const TCHAR* OriginalButtonStyleSource = TEXT(R"AS(
			int ButtonStyleRoundTrip()
			{
				UButton Button = Cast<UButton>(MakeWidget(UButton::StaticClass(), FName("ButtonStyleProbe")));
				if (Button == nullptr)
				{
					return 0;
				}

				FButtonStyle Style = Button.WidgetStyle;
				Style.Normal = FSlateBrush(FLinearColor(0.10f, 0.20f, 0.30f, 1.0f));
				Style.Hovered = FSlateBrush(FLinearColor(0.20f, 0.30f, 0.40f, 1.0f));
				Style.Pressed = FSlateBrush(FLinearColor(0.30f, 0.40f, 0.50f, 1.0f));
				Style.Disabled = FSlateBrush(FLinearColor(0.40f, 0.50f, 0.60f, 1.0f));
				Style.NormalPadding = FMargin(1.0f, 2.0f, 3.0f, 4.0f);
				Style.PressedPadding = FMargin(5.0f, 6.0f, 7.0f, 8.0f);
				Button.WidgetStyle = Style;

				FButtonStyle CopiedStyle = Button.WidgetStyle;
				CopiedStyle.Normal = FSlateBrush(FLinearColor(0.55f, 0.65f, 0.75f, 1.0f));
				CopiedStyle.PressedPadding = FMargin(9.0f, 10.0f, 11.0f, 12.0f);
				Button.SetStyle(CopiedStyle);
				return 1;
			}
			)AS");
    static const TCHAR* AdditionalResourceSource = TEXT(R"AS(            int MatchTextureSize(UImage Image, UTexture2D Texture)
            {
                Image.SetBrushFromTexture(Texture, true);
                return 1;
            }
            int CopyBrushToImage(UImage Image, UTexture2D Texture, bool Alternate)
            {
                FSlateBrush Source(Texture, FVector2D(Alternate ? 72.0f : 24.0f, Alternate ? 36.0f : 18.0f),
                    FLinearColor(Alternate ? 0.7f : 0.2f, Alternate ? 0.3f : 0.4f, Alternate ? 0.1f : 0.6f, Alternate ? 0.8f : 1.0f));
                FSlateBrush Copied = Source;
                Image.SetBrush(Copied);
                Source = FSlateBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
                Copied = Source;
                return 1;
            }
            int CopyStyleToButton(UButton Button, bool Alternate)
            {
                FButtonStyle Source = Button.WidgetStyle;
                Source.Normal = FSlateBrush(FLinearColor(0.1f, 0.2f, 0.3f, 1.0f));
                Source.Hovered = FSlateBrush(FLinearColor(Alternate ? 0.3f : 0.2f, Alternate ? 0.4f : 0.3f, Alternate ? 0.5f : 0.4f, 1.0f));
                Source.Pressed = FSlateBrush(FLinearColor(Alternate ? 0.4f : 0.3f, Alternate ? 0.5f : 0.4f, Alternate ? 0.6f : 0.5f, 1.0f));
                Source.Disabled = FSlateBrush(FLinearColor(Alternate ? 0.5f : 0.4f, Alternate ? 0.6f : 0.5f, Alternate ? 0.7f : 0.6f, 1.0f));
                Source.NormalPadding = FMargin(Alternate ? 2.0f : 1.0f, Alternate ? 3.0f : 2.0f, Alternate ? 4.0f : 3.0f, Alternate ? 5.0f : 4.0f);
                Source.PressedPadding = FMargin(5.0f, 6.0f, 7.0f, 8.0f);
                Button.WidgetStyle = Source;
                FButtonStyle Copied = Button.WidgetStyle;
                Copied.Normal = FSlateBrush(FLinearColor(Alternate ? 0.25f : 0.55f, Alternate ? 0.35f : 0.65f, Alternate ? 0.45f : 0.75f, Alternate ? 0.8f : 1.0f));
                Copied.PressedPadding = FMargin(Alternate ? 10.0f : 9.0f, Alternate ? 11.0f : 10.0f, Alternate ? 12.0f : 11.0f, Alternate ? 13.0f : 12.0f);
                Button.SetStyle(Copied);
                Source.Hovered = FSlateBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
                Copied.Normal = FSlateBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
                return 1;
            }
)AS");
    struct FResourceFixture
    {
        FResourceRuntime Program;
        TStrongObjectPtr<UUserWidget> Widget;
        TStrongObjectPtr<UTexture2D> Texture;
        TStrongObjectPtr<UImage> Image;
        TStrongObjectPtr<UButton> Button;
        TSharedPtr<SImage> ImageSlate;
        TSharedPtr<SButton> ButtonSlate;
        bool Initialize(FAutomationTestBase& Test)
        {
            const FString Body = FString(OriginalImageResourceSource) + OriginalButtonStyleSource + AdditionalResourceSource;
            if (!Program.LoadFixtureProgram(Test, Body, ResourceControlClassSource)) return false;
            Widget.Reset(CreateWidgetFixture(Test, Program, TEXT("ResourceControlFixture")));
            if (!Widget) return false;
            Texture.Reset(NewObject<UTexture2D>(GetTransientPackage(), NAME_None, RF_Transient));
            if (!Test.TestNotNull(TEXT("Native resource texture"), Texture.Get())) return false;
            int32 Result = 0;
            const TCHAR* TextureParams[] = { TEXT("UTexture2D") };
            if (!Execute(Test, Program, FindGlobal(Test, Program, TEXT("ImageResourceBrushRoundTrip"), MakeArrayView(TextureParams)),
                [&](asIScriptContext& Context) { return Test.TestEqual(TEXT("Original image texture argument"), Context.SetArgObject(0, Texture.Get()), int(asSUCCESS)); }, Result)
                || !Test.TestEqual(TEXT("Original image resource result"), Result, 1)
                || !ExecuteAndExpectInt(Test, Program, Program, TEXT("int ButtonStyleRoundTrip()"), TEXT("Original button style result"), 1)) return false;
            Image.Reset(FindWidgetByName<UImage>(*Widget.Get(), TEXT("ImageResourceProbe")));
            Button.Reset(FindWidgetByName<UButton>(*Widget.Get(), TEXT("ButtonStyleProbe")));
            return Test.TestNotNull(TEXT("Native retained Image"), Image.Get())
                && Test.TestNotNull(TEXT("Native retained Button"), Button.Get());
        }
        bool TakeSlate(FAutomationTestBase& Test)
        {
            TSharedRef<SWidget> ImageWidget = Image->TakeWidget();
            TSharedRef<SWidget> ButtonWidget = Button->TakeWidget();
            if (!Test.TestEqual(TEXT("Actual Image Slate type"), ImageWidget->GetTypeAsString(), FString(TEXT("SImage")))
                || !Test.TestEqual(TEXT("Actual Button Slate type"), ButtonWidget->GetTypeAsString(), FString(TEXT("SButton")))) return false;
            ImageSlate = StaticCastSharedRef<SImage>(ImageWidget);
            ButtonSlate = StaticCastSharedRef<SButton>(ButtonWidget);
            return true;
        }
        bool Call(FAutomationTestBase& Test, const TCHAR* Name, TArrayView<const TCHAR* const> Params,
            TArrayView<UObject* const> Objects, TOptional<bool> Alternate = {})
        {
            int32 Result = 0;
            return Execute(Test, Program, FindGlobal(Test, Program, Name, Params), [&](asIScriptContext& Context)
            {
                for (int32 Index = 0; Index < Objects.Num(); ++Index)
                {
                    if (!Test.TestEqual(TEXT("Resource native object argument"), Context.SetArgObject(Index, Objects[Index]), int(asSUCCESS))) return false;
                }
                return !Alternate.IsSet() || Test.TestEqual(TEXT("Resource selector argument"), Context.SetArgByte(Objects.Num(), Alternate.GetValue() ? 1 : 0), int(asSUCCESS));
            }, Result) && Test.TestEqual(TEXT("Resource control helper result"), Result, 1);
        }
        bool MatchSize(FAutomationTestBase& Test, UTexture2D* InTexture)
        {
            const TCHAR* Params[] = {TEXT("UImage"), TEXT("UTexture2D")};
            UObject* Objects[] = {Image.Get(), InTexture};
            return Call(Test, TEXT("MatchTextureSize"), MakeArrayView(Params), MakeArrayView(Objects));
        }
        bool SetImage(FAutomationTestBase& Test, UTexture2D* InTexture, bool Alternate)
        {
            const TCHAR* Params[] = {TEXT("UImage"), TEXT("UTexture2D"), TEXT("bool")};
            UObject* Objects[] = {Image.Get(), InTexture};
            return Call(Test, TEXT("CopyBrushToImage"), MakeArrayView(Params), MakeArrayView(Objects), Alternate);
        }
        bool SetButton(FAutomationTestBase& Test, bool Alternate)
        {
            const TCHAR* Params[] = {TEXT("UButton"), TEXT("bool")};
            UObject* Objects[] = {Button.Get()};
            return Call(Test, TEXT("CopyStyleToButton"), MakeArrayView(Params), MakeArrayView(Objects), Alternate);
        }
        bool VerifyImage(FAutomationTestBase& Test, UTexture2D* ExpectedTexture, bool Alternate)
        {
            const FSlateBrush& Brush = Image->GetBrush();
            const FVector2D Size = Alternate ? FVector2D(72, 36) : FVector2D(24, 18);
            const FLinearColor Tint = Alternate ? FLinearColor(0.7f, 0.3f, 0.1f, 0.8f) : FLinearColor(0.2f, 0.4f, 0.6f, 1);
            bool Passed = Test.TestTrue(TEXT("Image retains the selected native texture"), Brush.GetResourceObject() == ExpectedTexture)
                && Test.TestTrue(TEXT("Image retains copied brush size"), FVector2D(Brush.ImageSize).Equals(Size))
                && Test.TestTrue(TEXT("Image retains copied tint after local mutation"), Brush.TintColor.GetSpecifiedColor().Equals(Tint, KINDA_SMALL_NUMBER));
            if (ImageSlate)
            {
                ImageSlate->SlatePrepass();
                Passed = Test.TestTrue(TEXT("Actual SImage uses copied brush size"), ImageSlate->GetDesiredSize().Equals(Size)) && Passed;
            }
            return Passed;
        }
        bool VerifyButton(FAutomationTestBase& Test, bool Alternate)
        {
            const FButtonStyle& Style = Button->GetStyle();
            const FLinearColor Normal = Alternate ? FLinearColor(0.25f, 0.35f, 0.45f, 0.8f) : FLinearColor(0.55f, 0.65f, 0.75f, 1);
            const FLinearColor Hovered = Alternate ? FLinearColor(0.3f, 0.4f, 0.5f, 1) : FLinearColor(0.2f, 0.3f, 0.4f, 1);
            const FLinearColor Pressed = Alternate ? FLinearColor(0.4f, 0.5f, 0.6f, 1) : FLinearColor(0.3f, 0.4f, 0.5f, 1);
            const FLinearColor Disabled = Alternate ? FLinearColor(0.5f, 0.6f, 0.7f, 1) : FLinearColor(0.4f, 0.5f, 0.6f, 1);
            bool Passed = Test.TestTrue(TEXT("Native copied normal brush"), Style.Normal.TintColor.GetSpecifiedColor().Equals(Normal, KINDA_SMALL_NUMBER))
                && Test.TestTrue(TEXT("Native preserved hovered brush"), Style.Hovered.TintColor.GetSpecifiedColor().Equals(Hovered, KINDA_SMALL_NUMBER))
                && Test.TestTrue(TEXT("Native preserved pressed brush"), Style.Pressed.TintColor.GetSpecifiedColor().Equals(Pressed, KINDA_SMALL_NUMBER))
                && Test.TestTrue(TEXT("Native preserved disabled brush"), Style.Disabled.TintColor.GetSpecifiedColor().Equals(Disabled, KINDA_SMALL_NUMBER))
                && Test.TestTrue(TEXT("Native preserved normal margin"), Style.NormalPadding == (Alternate ? FMargin(2,3,4,5) : FMargin(1,2,3,4)))
                && Test.TestTrue(TEXT("Native copied pressed margin"), Style.PressedPadding == (Alternate ? FMargin(10,11,12,13) : FMargin(9,10,11,12)));
            if (ButtonSlate)
            {
                Button->SetIsEnabled(true);
                ButtonSlate->SlatePrepass();
                const FSlateBrush* NormalBrush = ButtonSlate->GetBorderImage();
                Passed = Test.TestTrue(TEXT("Actual SButton selects its copied normal brush"), NormalBrush == &Style.Normal && NormalBrush->TintColor.GetSpecifiedColor().Equals(Normal, KINDA_SMALL_NUMBER)) && Passed;
                Button->SetIsEnabled(false);
                ButtonSlate->SlatePrepass();
                const FSlateBrush* DisabledBrush = ButtonSlate->GetBorderImage();
                Passed = Test.TestTrue(TEXT("Actual SButton selects its copied disabled brush"), DisabledBrush == &Style.Disabled && DisabledBrush->TintColor.GetSpecifiedColor().Equals(Disabled, KINDA_SMALL_NUMBER)) && Passed;
                Button->SetIsEnabled(true);
                ButtonSlate->SlatePrepass();
            }
            return Passed;
        }
        bool ReleaseSlate(FAutomationTestBase& Test)
        {
            TWeakPtr<SImage> OldImage = ImageSlate;
            TWeakPtr<SButton> OldButton = ButtonSlate;
            Image->ReleaseSlateResources(true);
            Button->ReleaseSlateResources(true);
            ImageSlate.Reset(); ButtonSlate.Reset();
            return Test.TestFalse(TEXT("Old SImage released"), OldImage.IsValid())
                && Test.TestFalse(TEXT("Old SButton released"), OldButton.IsValid())
                && Test.TestFalse(TEXT("Image cache cleared"), Image->GetCachedWidget().IsValid())
                && Test.TestFalse(TEXT("Button cache cleared"), Button->GetCachedWidget().IsValid());
        }
    };

TEST_CLASS_WITH_FLAGS(WidgetResourceControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(TextureBrushCopiesUpdateActualNativeAndSlateState)
    {
        FResourceFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        TStrongObjectPtr<UTexture2D> First(UTexture2D::CreateTransient(64, 32, PF_B8G8R8A8));
        TStrongObjectPtr<UTexture2D> Second(UTexture2D::CreateTransient(128, 48, PF_B8G8R8A8));
        ASSERT_THAT(IsNotNull(First.Get()));
        ASSERT_THAT(IsNotNull(Second.Get()));
        for (UTexture2D* Texture : {First.Get(), Second.Get()})
        {
            ASSERT_THAT(IsTrue(Fixture.MatchSize(*TestRunner, Texture)));
            const FVector2D Size(Texture->GetSizeX(), Texture->GetSizeY());
            ASSERT_THAT(IsTrue(Fixture.Image->GetBrush().GetResourceObject() == Texture));
            ASSERT_THAT(IsTrue(FVector2D(Fixture.Image->GetBrush().ImageSize).Equals(Size)));
            Fixture.ImageSlate->SlatePrepass();
            ASSERT_THAT(IsTrue(Fixture.ImageSlate->GetDesiredSize().Equals(Size)));
        }
        ASSERT_THAT(IsTrue(Fixture.SetImage(*TestRunner, First.Get(), false)));
        ASSERT_THAT(IsTrue(Fixture.VerifyImage(*TestRunner, First.Get(), false)));
        ASSERT_THAT(IsTrue(Fixture.SetImage(*TestRunner, Second.Get(), true)));
        ASSERT_THAT(IsTrue(Fixture.VerifyImage(*TestRunner, Second.Get(), true)));
        TestRunner->AddInfo(TEXT("Widget image resources: textureMatchSize=1 twoAssignments=1 nativeResourceTintSize=1 slateDesiredSize=1 localCopiesIndependent=1"));
    }
    TEST_METHOD(ButtonStyleCopiesReachSlateAndSurviveResourceRebuild)
    {
        FResourceFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.SetButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.VerifyButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.SetButton(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.VerifyButton(*TestRunner, true)));
        ASSERT_THAT(IsTrue(Fixture.SetImage(*TestRunner, Fixture.Texture.Get(), true)));
        ASSERT_THAT(IsTrue(Fixture.ReleaseSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.SetButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.SetImage(*TestRunner, Fixture.Texture.Get(), false)));
        ASSERT_THAT(IsTrue(Fixture.VerifyButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.VerifyImage(*TestRunner, Fixture.Texture.Get(), false)));
        ASSERT_THAT(IsFalse(Fixture.Image->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsFalse(Fixture.Button->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.VerifyButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Fixture.VerifyImage(*TestRunner, Fixture.Texture.Get(), false)));
        TestRunner->AddInfo(TEXT("Widget button style: twoAssignments=1 sixNativeFields=1 slateNormalDisabledBrush=1 releasedRebuilt=1 uncachedAssignment=1 localCopiesIndependent=1"));
    }
    TEST_METHOD(NativeBrushOwnsTextureAcrossGcAndRuntimeRetirement)
    {
        FResourceFixture First, Second;
        ASSERT_THAT(IsTrue(First.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(First.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Second.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(First.SetImage(*TestRunner, First.Texture.Get(), false)));
        ASSERT_THAT(IsTrue(Second.SetImage(*TestRunner, Second.Texture.Get(), true)));
        ASSERT_THAT(IsTrue(First.SetButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Second.SetButton(*TestRunner, true)));
        ASSERT_THAT(IsTrue(First.Image.Get() != Second.Image.Get() && First.Button.Get() != Second.Button.Get()));
        ASSERT_THAT(IsTrue(First.ImageSlate != Second.ImageSlate && First.ButtonSlate != Second.ButtonSlate));
        TWeakObjectPtr<UTexture2D> FirstTexture(First.Texture.Get()), SecondTexture(Second.Texture.Get());
        First.Texture.Reset(); Second.Texture.Reset();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(FirstTexture.IsValid() && SecondTexture.IsValid()));
        First.Program.Runtime.Stop();
        ASSERT_THAT(IsNull(First.Program.Runtime.GetScriptEngine()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(FirstTexture.IsValid() && SecondTexture.IsValid()));
        ASSERT_THAT(IsTrue(First.VerifyImage(*TestRunner, FirstTexture.Get(), false)));
        ASSERT_THAT(IsTrue(Second.VerifyImage(*TestRunner, SecondTexture.Get(), true)));
        ASSERT_THAT(IsTrue(First.VerifyButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Second.VerifyButton(*TestRunner, true)));
        First.Image->SetBrush(FSlateBrush());
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(FirstTexture.IsValid()));
        ASSERT_THAT(IsTrue(SecondTexture.IsValid()));
        ASSERT_THAT(IsTrue(Second.SetImage(*TestRunner, SecondTexture.Get(), false)));
        ASSERT_THAT(IsTrue(Second.SetButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(Second.VerifyImage(*TestRunner, SecondTexture.Get(), false)));
        ASSERT_THAT(IsTrue(Second.VerifyButton(*TestRunner, false)));
        ASSERT_THAT(IsTrue(First.VerifyButton(*TestRunner, false)));
        ASSERT_THAT(IsNull(First.Image->GetBrush().GetResourceObject()));
        TestRunner->AddInfo(TEXT("Widget resource isolation: runtimes=2 controls=4 explicitControlRoots=1 gcBeforeAfterRetirement=1 nativeBrushRetainsTexture=1 clearingRetiredBrushReleasesTexture=1 survivorUpdates=1"));
    }

};
}
#endif
