#include "RuntimeWidgetBorderMarginTestUtils.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Layout/ArrangedChildren.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSpacer.h"
#include "UObject/GarbageCollection.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetBorderMarginTests
{
    static const TCHAR* BorderControlClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
    static const TCHAR* RetainedBorderBody = TEXT(R"AS(
			int BorderAndMarginOperations()
			{
				UBorder Border = Cast<UBorder>(MakeWidget(UBorder::StaticClass(), FName("BorderProbe")));
				UTextBlock Content = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("BorderContentProbe")));
				if (Border == nullptr || Content == nullptr)
				{
					return 0;
				}

				FMargin Padding = FMargin(4.0f, 5.0f, 6.0f, 7.0f);
				if (Padding.GetTotalSpaceAlongHorizontal() != 10.0f
					|| Padding.GetTotalSpaceAlongVertical() != 12.0f)
				{
					return 10;
				}

				FSlateBrush Brush = FSlateBrush(FLinearColor(0.05f, 0.15f, 0.25f, 1.0f));
				Brush.DrawAs = ESlateBrushDrawType::Border;
				Brush.Margin = Padding;
				Brush.TintColor = FSlateColor(FLinearColor(0.35f, 0.45f, 0.55f, 1.0f));
				Border.SetBrush(Brush);
				Border.SetBrushColor(FLinearColor(0.65f, 0.55f, 0.45f, 1.0f));
				Border.SetContentColorAndOpacity(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f));
				Border.SetPadding(Padding);
				Border.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
				Border.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);
				return Border.SetContent(Content) != nullptr && Content.GetParent() == Border ? 1 : 20;
			}
			)AS");
    static const TCHAR* AdditionalBorderBody = TEXT(R"AS(int UpdateBorder(UBorder Border, bool Alternate)
{
    if (Border == nullptr)
        return 0;
    if (Alternate)
    {
        FMargin Margin = FMargin(2.0f, 3.0f, 8.0f, 9.0f);
        if (Margin.GetTotalSpaceAlongHorizontal() != 10.0f || Margin.GetTotalSpaceAlongVertical() != 12.0f)
            return 10;
        FSlateBrush Brush = FSlateBrush(FLinearColor(0.3f, 0.2f, 0.1f, 1.0f));
        Brush.DrawAs = ESlateBrushDrawType::Border;
        Brush.Margin = Margin;
        Brush.TintColor = FSlateColor(FLinearColor(0.8f, 0.6f, 0.4f, 0.7f));
        Border.SetBrush(Brush);
        Brush.Margin = FMargin(99.0f, 98.0f, 97.0f, 96.0f);
        Brush.TintColor = FSlateColor(FLinearColor(1.0f, 0.0f, 1.0f, 1.0f));
        Border.SetBrushColor(FLinearColor(0.2f, 0.4f, 0.6f, 0.8f));
        Border.SetContentColorAndOpacity(FLinearColor(0.7f, 0.5f, 0.3f, 0.6f));
        Border.SetPadding(Margin);
        Border.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Right);
        Border.SetVerticalAlignment(EVerticalAlignment::VAlign_Center);
    }
    else
    {
        FMargin Margin = FMargin(4.0f, 5.0f, 6.0f, 7.0f);
        if (Margin.GetTotalSpaceAlongHorizontal() != 10.0f || Margin.GetTotalSpaceAlongVertical() != 12.0f)
            return 20;
        FSlateBrush Brush = FSlateBrush(FLinearColor(0.05f, 0.15f, 0.25f, 1.0f));
        Brush.DrawAs = ESlateBrushDrawType::Border;
        Brush.Margin = Margin;
        Brush.TintColor = FSlateColor(FLinearColor(0.35f, 0.45f, 0.55f, 1.0f));
        Border.SetBrush(Brush);
        Brush.Margin = FMargin(91.0f, 92.0f, 93.0f, 94.0f);
        Brush.TintColor = FSlateColor(FLinearColor(0.0f, 1.0f, 0.0f, 1.0f));
        Border.SetBrushColor(FLinearColor(0.65f, 0.55f, 0.45f, 1.0f));
        Border.SetContentColorAndOpacity(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f));
        Border.SetPadding(Margin);
        Border.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
        Border.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);
    }
    return 1;
}

int AttachNativeBorder(UBorder Border, UWidget Child, UTexture2D Texture)
{
    if (Border == nullptr || Child == nullptr || Texture == nullptr)
        return 0;
    FSlateBrush Brush = FSlateBrush(Texture, FVector2D(16.0, 24.0));
    Border.SetBrush(Brush);
    return Border.SetContent(Child) != nullptr && Child.GetParent() == Border ? 1 : 10;
}

int ClearNativeBorder(UBorder Border)
{
    if (Border == nullptr)
        return 0;
    Border.SetContent(nullptr);
    Border.SetBrush(FSlateBrush(FLinearColor(0.2f, 0.3f, 0.4f, 1.0f)));
    return Border.GetContent() == nullptr ? 1 : 10;
}
)AS");

    bool CallBorder(FAutomationTestBase& Test,FBorderMarginRuntime& Program,const TCHAR* Name,
        TArrayView<const TCHAR* const> Params,TArrayView<UObject* const> Objects,TOptional<bool> Alternate={})
    {
        int32 Result=0;
        const bool Executed=Execute(Test,Program,FindGlobal(Test,Program,Name,Params),[&](asIScriptContext& Context)
        {
            for(int32 Index=0;Index<Objects.Num();++Index)
            {
                if(!Test.TestEqual(TEXT("Border object argument"),Context.SetArgObject(Index,Objects[Index]),int(asSUCCESS)))return false;
            }
            return !Alternate.IsSet()||Test.TestEqual(TEXT("Border selector argument"),Context.SetArgByte(Objects.Num(),Alternate.GetValue()?1:0),int(asSUCCESS));
        },Result);
        Test.AddInfo(FString::Printf(TEXT("Widget border helper [%s] Result=%d Expected=1"),Name,Result));
        return Executed&&Test.TestEqual(TEXT("Border helper result"),Result,1);
    }
    struct FBorderFixture
    {
        FBorderMarginRuntime Program;
        TStrongObjectPtr<UUserWidget> Widget;
        TStrongObjectPtr<UBorder> Border;
        TStrongObjectPtr<UTextBlock> Content;
        TSharedPtr<SBorder> Slate;
        bool Initialize(FAutomationTestBase& Test)
        {
            if(!Program.LoadFixtureProgram(Test,FString(RetainedBorderBody)+AdditionalBorderBody,BorderControlClassSource))return false;
            Widget.Reset(CreateWidgetFixture(Test,Program,TEXT("BorderControlFixture")));
            if(!Widget||!ExecuteAndExpectInt(Test,Program,Program,TEXT("int BorderAndMarginOperations()"),TEXT("Retained Border body result"),1))return false;
            Border.Reset(FindWidgetByName<UBorder>(*Widget.Get(),TEXT("BorderProbe")));
            Content.Reset(FindWidgetByName<UTextBlock>(*Widget.Get(),TEXT("BorderContentProbe")));
            return Test.TestNotNull(TEXT("Native Border probe"),Border.Get())&&Test.TestNotNull(TEXT("Native Border content"),Content.Get());
        }
        bool TakeSlate(FAutomationTestBase& Test)
        {
            const TSharedRef<SWidget> Actual=Border->TakeWidget();
            if(!Test.TestEqual(TEXT("Actual Border Slate type"),Actual->GetTypeAsString(),FString(TEXT("SBorder"))))return false;
            Slate=StaticCastSharedRef<SBorder>(Actual);return true;
        }
        bool Update(FAutomationTestBase& Test,bool Alternate)
        {
            const TCHAR* Params[]={TEXT("UBorder"),TEXT("bool")};UObject* Objects[]={Border.Get()};
            return CallBorder(Test,Program,TEXT("UpdateBorder"),MakeArrayView(Params),MakeArrayView(Objects),Alternate);
        }
        bool Verify(FAutomationTestBase& Test,bool Alternate)
        {
            const FMargin Margin=Alternate?FMargin(2,3,8,9):FMargin(4,5,6,7);
            const FLinearColor Tint=Alternate?FLinearColor(0.8f,0.6f,0.4f,0.7f):FLinearColor(0.35f,0.45f,0.55f,1);
            const FLinearColor BrushColor=Alternate?FLinearColor(0.2f,0.4f,0.6f,0.8f):FLinearColor(0.65f,0.55f,0.45f,1);
            const FLinearColor ContentColor=Alternate?FLinearColor(0.7f,0.5f,0.3f,0.6f):FLinearColor(0.25f,0.5f,0.75f,1);
            const EHorizontalAlignment Horizontal=Alternate?HAlign_Right:HAlign_Center;
            const EVerticalAlignment Vertical=Alternate?VAlign_Center:VAlign_Bottom;
            if(!Test.TestTrue(TEXT("Native copied brush margin"),Border->Background.Margin==Margin)
                ||!Test.TestTrue(TEXT("Native copied brush tint"),Border->Background.TintColor.GetSpecifiedColor().Equals(Tint,KINDA_SMALL_NUMBER))
                ||!Test.TestTrue(TEXT("Native padding"),Border->GetPadding()==Margin)
                ||!Test.TestEqual(TEXT("Native horizontal alignment"),Border->GetHorizontalAlignment(),Horizontal)
                ||!Test.TestEqual(TEXT("Native vertical alignment"),Border->GetVerticalAlignment(),Vertical)
                ||!Test.TestTrue(TEXT("Native brush color"),Border->GetBrushColor().Equals(BrushColor,KINDA_SMALL_NUMBER))
                ||!Test.TestTrue(TEXT("Native content color"),Border->GetContentColorAndOpacity().Equals(ContentColor,KINDA_SMALL_NUMBER))
                ||!Test.TestTrue(TEXT("Actual Slate copied brush pointer"),Slate->GetBorderImage()==&Border->Background)
                ||!Test.TestTrue(TEXT("Actual Slate background color"),Slate->GetBorderBackgroundColor().GetSpecifiedColor().Equals(BrushColor,KINDA_SMALL_NUMBER))
                ||!Test.TestTrue(TEXT("Actual Slate content color"),Slate->GetColorAndOpacity().Equals(ContentColor,KINDA_SMALL_NUMBER)))return false;
            Slate->SlatePrepass();
            const TSharedRef<SBorder> Oracle=SNew(SBorder).Padding(Margin).HAlign(Horizontal).VAlign(Vertical)
                [SNew(SSpacer).Size(Slate->GetContent()->GetDesiredSize())];
            Oracle->SlatePrepass();
            const FGeometry Geometry=FGeometry::MakeRoot(FVector2D(160,120),FSlateLayoutTransform());
            FArrangedChildren Actual(EVisibility::Visible),Expected(EVisibility::Visible);
            Slate->ArrangeChildren(Geometry,Actual);Oracle->ArrangeChildren(Geometry,Expected);
            if(!Test.TestEqual(TEXT("Actual Border arranged child"),Actual.Num(),1)||!Test.TestEqual(TEXT("Native oracle arranged child"),Expected.Num(),1))return false;
            return Test.TestTrue(TEXT("Actual Border child identity"),Actual[0].Widget==Content->GetCachedWidget())
                &&Test.TestTrue(TEXT("Actual Border arranged position matches native"),Actual[0].Geometry.GetAbsolutePosition().Equals(Expected[0].Geometry.GetAbsolutePosition(),KINDA_SMALL_NUMBER))
                &&Test.TestTrue(TEXT("Actual Border arranged size matches native"),Actual[0].Geometry.GetLocalSize().Equals(Expected[0].Geometry.GetLocalSize(),KINDA_SMALL_NUMBER));
        }
    };
    struct FNativeBorderFixture
    {
        FBorderMarginRuntime Program;
        TStrongObjectPtr<UBorder> Parent;
        TWeakObjectPtr<UTextBlock> Child;
        TWeakObjectPtr<UTexture2D> Texture;
        TSharedPtr<SBorder> Slate;
        bool Initialize(FAutomationTestBase& Test)
        {
            if(!Program.WriteAndStart(Test,AdditionalBorderBody,TEXT("NativeBorder.as"))||!Test.TestTrue(*Program.Runtime.GetDiagnostic(),Program.Runtime.IsReady()))return false;
            Parent.Reset(NewObject<UBorder>(GetTransientPackage(),NAME_None,RF_Transient));
            TStrongObjectPtr<UTextBlock> ChildRoot(NewObject<UTextBlock>(GetTransientPackage(),NAME_None,RF_Transient));
            TStrongObjectPtr<UTexture2D> TextureRoot(NewObject<UTexture2D>(GetTransientPackage(),NAME_None,RF_Transient));
            Child=ChildRoot.Get();Texture=TextureRoot.Get();
            const TCHAR* Params[]={TEXT("UBorder"),TEXT("UWidget"),TEXT("UTexture2D")};UObject* Objects[]={Parent.Get(),ChildRoot.Get(),TextureRoot.Get()};
            if(!CallBorder(Test,Program,TEXT("AttachNativeBorder"),MakeArrayView(Params),MakeArrayView(Objects)))return false;
            const TSharedRef<SWidget> Actual=Parent->TakeWidget();
            if(!Test.TestEqual(TEXT("Native owner actual Slate type"),Actual->GetTypeAsString(),FString(TEXT("SBorder"))))return false;
            Slate=StaticCastSharedRef<SBorder>(Actual);return true;
        }
        bool VerifyAlive(FAutomationTestBase& Test)
        {
            return Test.TestTrue(TEXT("Native Border keeps child and texture alive"),Child.IsValid()&&Texture.IsValid())
                &&Test.TestTrue(TEXT("Native Border retains exact child"),Parent->GetContent()==Child.Get())
                &&Test.TestTrue(TEXT("Native brush retains exact texture"),Parent->Background.GetResourceObject()==Texture.Get())
                &&Test.TestTrue(TEXT("Actual Slate retains exact child"),Slate->GetContent()==Child->GetCachedWidget());
        }
    };
TEST_CLASS_WITH_FLAGS(WidgetBorderMarginControls,"Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(HostDeclarationsKeepNativeMarginAndBorderParameterTypes)
    {
        FBorderMarginRuntime Program;ASSERT_THAT(IsTrue(Program.LoadFixtureProgram(*TestRunner,TEXT(""),BorderControlClassSource)));
        asIScriptEngine* Sdk=Program.Runtime.GetScriptEngine();ASSERT_THAT(IsNotNull(Sdk));
        struct FFact{const char* Owner;const char* Name;const char* Parameter;asDWORD Flags;bool FloatReturn;};
        const FFact BorderFacts[]={
            {"FMargin","GetTotalSpaceAlongHorizontal",nullptr,0,true},{"FMargin","GetTotalSpaceAlongVertical",nullptr,0,true},
            {"UBorder","SetBrush","FSlateBrush",asTM_INREF|asTM_CONST,false},{"UBorder","SetBrushColor","FLinearColor",0,false},
            {"UBorder","SetContentColorAndOpacity","FLinearColor",0,false},{"UBorder","SetPadding","FMargin",0,false},
            {"UBorder","SetHorizontalAlignment","EHorizontalAlignment",0,false},{"UBorder","SetVerticalAlignment","EVerticalAlignment",0,false}};
        bool Valid=true;
        for(const FFact& Fact:BorderFacts)
        {
            asITypeInfo* Type=Sdk->GetTypeInfoByName(Fact.Owner);asIScriptFunction* Found=nullptr;
            if(!TestRunner->TestNotNull(UTF8_TO_TCHAR(Fact.Owner),Type)){Valid=false;continue;}
            for(asUINT Index=0;Index<Type->GetMethodCount();++Index)
            {
                auto* Candidate=Type->GetMethodByIndex(Index);
                if(Candidate&&FCStringAnsi::Strcmp(Candidate->GetName(),Fact.Name)==0&&Candidate->GetParamCount()==asUINT(Fact.Parameter?1:0))
                {
                    if(Found){TestRunner->AddError(TEXT("Ambiguous Border Host method"));Valid=false;}
                    Found=Candidate;
                }
            }
            if(!TestRunner->TestNotNull(*FString::Printf(TEXT("Border Host method %s.%s"),UTF8_TO_TCHAR(Fact.Owner),UTF8_TO_TCHAR(Fact.Name)),Found)){Valid=false;continue;}
            Valid&=TestRunner->TestEqual(TEXT("Native method return width"),Found->GetReturnTypeId(),Fact.FloatReturn?int(asTYPEID_FLOAT):int(asTYPEID_VOID));
            if(Fact.Parameter)
            {
                int TypeId=0;asDWORD Flags=0;Found->GetParam(0,&TypeId,&Flags);auto* Parameter=Sdk->GetTypeInfoById(TypeId);
                Valid&=TestRunner->TestTrue(TEXT("Native parameter identity"),Parameter&&FCStringAnsi::Strcmp(Parameter->GetName(),Fact.Parameter)==0);
                Valid&=TestRunner->TestEqual(TEXT("Native parameter qualifiers"),Flags,Fact.Flags);
            }
        }
        auto* Margin=Sdk->GetTypeInfoByName("FMargin");ASSERT_THAT(IsNotNull(Margin));
        ASSERT_THAT(AreEqual(int32(sizeof(FMargin)),int32(Margin->GetSize())));ASSERT_THAT(IsTrue(Valid));
        TestRunner->AddInfo(TEXT("Widget border Host: methods=8 float32Returns=2 marginNativeSize=1 exactParameterTypes=1 brushConstRef=1"));
    }
    TEST_METHOD(ScriptBrushCopiesAndPaddingReachLiveSlateAcrossRebuild)
    {
        FBorderFixture Fixture;ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        for(bool Alternate:{false,true})
        {
            ASSERT_THAT(IsTrue(Fixture.Update(*TestRunner,Alternate)));ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner,Alternate)));
        }
        TWeakPtr<SBorder> Previous=Fixture.Slate;
        Fixture.Border->ReleaseSlateResources(true);Fixture.Content->ReleaseSlateResources(true);Fixture.Slate.Reset();
        ASSERT_THAT(IsFalse(Previous.IsValid()));ASSERT_THAT(IsFalse(Fixture.Border->GetCachedWidget().IsValid()));
        ASSERT_THAT(IsTrue(Fixture.Update(*TestRunner,false)));ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner,false)));
        ASSERT_THAT(IsTrue(Fixture.Update(*TestRunner,true)));ASSERT_THAT(IsTrue(Fixture.Verify(*TestRunner,true)));
        TestRunner->AddInfo(TEXT("Widget border Slate: originalBody=1 copiedBrushIndependent=1 nativeAndSlateColors=1 arrangedIdentityPositionSize=1 nativeOracle=1 twoStates=1 releasedRebuilt=1 uncachedUpdate=1"));
    }
    TEST_METHOD(NativeBorderKeepsContentAndTextureAcrossGcAndRuntimeRetirement)
    {
        FNativeBorderFixture A,B;ASSERT_THAT(IsTrue(A.Initialize(*TestRunner)));ASSERT_THAT(IsTrue(B.Initialize(*TestRunner)));
        CollectGarbage(RF_NoFlags);ASSERT_THAT(IsTrue(A.VerifyAlive(*TestRunner)));ASSERT_THAT(IsTrue(B.VerifyAlive(*TestRunner)));
        A.Program.Runtime.Stop();CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(A.VerifyAlive(*TestRunner)));ASSERT_THAT(IsTrue(B.VerifyAlive(*TestRunner)));
        const TCHAR* Params[]={TEXT("UBorder")};UObject* Objects[]={B.Parent.Get()};
        ASSERT_THAT(IsTrue(CallBorder(*TestRunner,B.Program,TEXT("ClearNativeBorder"),MakeArrayView(Params),MakeArrayView(Objects))));
        CollectGarbage(RF_NoFlags);ASSERT_THAT(IsFalse(B.Child.IsValid()||B.Texture.IsValid()));ASSERT_THAT(IsTrue(A.VerifyAlive(*TestRunner)));
        A.Parent->SetContent(nullptr);FSlateBrush Empty;A.Parent->SetBrush(Empty);CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(A.Child.IsValid()||A.Texture.IsValid()));
        TestRunner->AddInfo(TEXT("Widget border ownership: runtimes=2 nativeParentsOnly=1 noWidgetTreeRetention=1 childAndTexture=2 gcBeforeAfterRetirement=1 survivorScriptClearCollects=1 retiredNativeClearCollects=1"));
    }
};
}
#endif
