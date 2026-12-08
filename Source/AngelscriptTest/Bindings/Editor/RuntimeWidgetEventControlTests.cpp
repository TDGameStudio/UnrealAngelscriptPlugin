#include "RuntimeWidgetEventTestUtils.h"
#include "AngelscriptInclude.h"
#include "Core/AngelscriptEngine.h"
#include "AngelscriptType.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableText.h"
#include "Components/Slider.h"
#include "Components/ComboBoxString.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetEventTests
{
    static const TCHAR* ControlSource=TEXT(R"AS(UCLASS()
class UWidgetDynamicControl : UObject
{
				UPROPERTY()
				int ClickCount = 0;

				UPROPERTY()
				int PressCount = 0;

				UPROPERTY()
				int ReleaseCount = 0;

				UPROPERTY()
				int HoverCount = 0;

				UPROPERTY()
				int UnhoverCount = 0;

				UPROPERTY()
				int CheckChangedCount = 0;

				UPROPERTY()
				int TextChangedCount = 0;

				UPROPERTY()
				bool bLastChecked = false;

				UPROPERTY()
				FString LastText;

				UFUNCTION()
				void HandleClicked()
				{
					ClickCount += 1;
				}

				UFUNCTION()
				void HandlePressed()
				{
					PressCount += 1;
				}

				UFUNCTION()
				void HandleReleased()
				{
					ReleaseCount += 1;
				}

				UFUNCTION()
				void HandleHovered()
				{
					HoverCount += 1;
				}

				UFUNCTION()
				void HandleUnhovered()
				{
					UnhoverCount += 1;
				}

				UFUNCTION()
				void HandleCheckStateChanged(bool bChecked)
				{
					CheckChangedCount += 1;
					bLastChecked = bChecked;
				}

				UFUNCTION()
				void HandleTextChanged(const FText& Text)
				{
					TextChangedCount += 1;
					LastText = Text.ToString();
				}

			
				UPROPERTY()
				int TextCommittedCount = 0;

				UPROPERTY()
				int SliderChangedCount = 0;

				UPROPERTY()
				int ComboSelectionChangedCount = 0;

				UPROPERTY()
				FString LastCommittedText;

				UPROPERTY()
				int LastCommitMethod = -1;

				UPROPERTY()
				float LastSliderValue = 0.0f;

				UPROPERTY()
				FString LastSelectedItem;

				UPROPERTY()
				int LastSelectionType = -1;

				UFUNCTION()
				void HandleTextCommitted(const FText& Text, ETextCommit CommitMethod)
				{
					TextCommittedCount += 1;
					LastCommittedText = Text.ToString();
					LastCommitMethod = int(CommitMethod);
				}

				UFUNCTION()
				void HandleSliderValueChanged(float32 Value)
				{
					SliderChangedCount += 1;
					LastSliderValue = Value;
				}

				UFUNCTION()
				void HandleSelectionChanged(FString SelectedItem, ESelectInfo SelectionType)
				{
					ComboSelectionChangedCount += 1;
					LastSelectedItem = SelectedItem;
					LastSelectionType = int(SelectionType);
				}
			
    UFUNCTION() void InvalidClicked(int Value) { ClickCount += Value; }
}

int BindAllWidgetEvents(UWidgetDynamicControl Harness, UButton Button, UCheckBox CheckBox, UEditableText Editable, USlider Slider, UComboBoxString Combo)
{
    Button.OnClicked.AddUFunction(Harness,FName("HandleClicked"));
    Button.OnPressed.AddUFunction(Harness,FName("HandlePressed"));
    Button.OnReleased.AddUFunction(Harness,FName("HandleReleased"));
    Button.OnHovered.AddUFunction(Harness,FName("HandleHovered"));
    Button.OnUnhovered.AddUFunction(Harness,FName("HandleUnhovered"));
    CheckBox.OnCheckStateChanged.AddUFunction(Harness,FName("HandleCheckStateChanged"));
    Editable.OnTextChanged.AddUFunction(Harness,FName("HandleTextChanged"));
    Editable.OnTextCommitted.AddUFunction(Harness,FName("HandleTextCommitted"));
    Slider.OnValueChanged.AddUFunction(Harness,FName("HandleSliderValueChanged"));
    Combo.OnSelectionChanged.AddUFunction(Harness,FName("HandleSelectionChanged"));
    return (Button.OnClicked.IsBound() && Button.OnPressed.IsBound() && Button.OnReleased.IsBound() && Button.OnHovered.IsBound() && Button.OnUnhovered.IsBound() && CheckBox.OnCheckStateChanged.IsBound() && Editable.OnTextChanged.IsBound() && Editable.OnTextCommitted.IsBound() && Slider.OnValueChanged.IsBound() && Combo.OnSelectionChanged.IsBound()) ? 1 : 0;
}
int UnbindClicked(UWidgetDynamicControl Harness,UButton Button)
{
    Button.OnClicked.Unbind(Harness,FName("HandleClicked"));
    return 1;
}
int UnbindAllWidgetEvents(UWidgetDynamicControl Harness, UButton Button, UCheckBox CheckBox, UEditableText Editable, USlider Slider, UComboBoxString Combo)
{
    Button.OnClicked.UnbindObject(Harness);
    Button.OnPressed.UnbindObject(Harness);
    Button.OnReleased.UnbindObject(Harness);
    Button.OnHovered.UnbindObject(Harness);
    Button.OnUnhovered.UnbindObject(Harness);
    CheckBox.OnCheckStateChanged.UnbindObject(Harness);
    Editable.OnTextChanged.UnbindObject(Harness);
    Editable.OnTextCommitted.UnbindObject(Harness);
    Slider.OnValueChanged.UnbindObject(Harness);
    Combo.OnSelectionChanged.UnbindObject(Harness);
    return 1;
}
int ClearAllWidgetEvents(UWidgetDynamicControl Harness, UButton Button, UCheckBox CheckBox, UEditableText Editable, USlider Slider, UComboBoxString Combo)
{
    Button.OnClicked.Clear();
    Button.OnPressed.Clear();
    Button.OnReleased.Clear();
    Button.OnHovered.Clear();
    Button.OnUnhovered.Clear();
    CheckBox.OnCheckStateChanged.Clear();
    Editable.OnTextChanged.Clear();
    Editable.OnTextCommitted.Clear();
    Slider.OnValueChanged.Clear();
    Combo.OnSelectionChanged.Clear();
    return 1;
}
int CopyAndClearWidgetEvents(UWidgetDynamicControl Harness, UButton Button, UCheckBox CheckBox, UEditableText Editable, USlider Slider, UComboBoxString Combo)
{
    FOnButtonClickedEvent Copy0 = Button.OnClicked;
    Copy0.Clear();
    if (Copy0.IsBound() || !Button.OnClicked.IsBound()) return 0;
    FOnButtonPressedEvent Copy1 = Button.OnPressed;
    Copy1.Clear();
    if (Copy1.IsBound() || !Button.OnPressed.IsBound()) return 0;
    FOnButtonReleasedEvent Copy2 = Button.OnReleased;
    Copy2.Clear();
    if (Copy2.IsBound() || !Button.OnReleased.IsBound()) return 0;
    FOnButtonHoverEvent Copy3 = Button.OnHovered;
    Copy3.Clear();
    if (Copy3.IsBound() || !Button.OnHovered.IsBound()) return 0;
    FOnButtonHoverEvent Copy4 = Button.OnUnhovered;
    Copy4.Clear();
    if (Copy4.IsBound() || !Button.OnUnhovered.IsBound()) return 0;
    FOnCheckBoxComponentStateChanged Copy5 = CheckBox.OnCheckStateChanged;
    Copy5.Clear();
    if (Copy5.IsBound() || !CheckBox.OnCheckStateChanged.IsBound()) return 0;
    FOnEditableTextChangedEvent__EditableText Copy6 = Editable.OnTextChanged;
    Copy6.Clear();
    if (Copy6.IsBound() || !Editable.OnTextChanged.IsBound()) return 0;
    FOnEditableTextCommittedEvent__EditableText Copy7 = Editable.OnTextCommitted;
    Copy7.Clear();
    if (Copy7.IsBound() || !Editable.OnTextCommitted.IsBound()) return 0;
    FOnFloatValueChangedEvent Copy8 = Slider.OnValueChanged;
    Copy8.Clear();
    if (Copy8.IsBound() || !Slider.OnValueChanged.IsBound()) return 0;
    FOnSelectionChangedEvent__ComboBoxString Copy9 = Combo.OnSelectionChanged;
    Copy9.Clear();
    if (Copy9.IsBound() || !Combo.OnSelectionChanged.IsBound()) return 0;
    return 1;
}
int BindInvalidWidgetEvent(UWidgetDynamicControl Harness,UButton Button,const FName& Name)
{
    Button.OnClicked.AddUFunction(Harness,Name);
    return 1;
}
)AS");
    struct FEventWidgets
    {
        TStrongObjectPtr<UButton> Button{NewObject<UButton>()};
        TStrongObjectPtr<UCheckBox> CheckBox{NewObject<UCheckBox>()};
        TStrongObjectPtr<UEditableText> Editable{NewObject<UEditableText>()};
        TStrongObjectPtr<USlider> Slider{NewObject<USlider>()};
        TStrongObjectPtr<UComboBoxString> Combo{NewObject<UComboBoxString>()};
        TArray<UObject*> Arguments(UObject* Harness)const{return {Harness,Button.Get(),CheckBox.Get(),Editable.Get(),Slider.Get(),Combo.Get()};}
        void Broadcast(bool Checked=true,const FString& Text=TEXT("事件 Changed"),float Value=0.625f)const
        {
            Button->OnClicked.Broadcast();Button->OnPressed.Broadcast();Button->OnReleased.Broadcast();
            Button->OnHovered.Broadcast();Button->OnUnhovered.Broadcast();
            CheckBox->OnCheckStateChanged.Broadcast(Checked);
            Editable->OnTextChanged.Broadcast(FText::FromString(Text));
            Editable->OnTextCommitted.Broadcast(FText::FromString(Text),ETextCommit::OnEnter);
            Slider->OnValueChanged.Broadcast(Value);
            Combo->OnSelectionChanged.Broadcast(Text,ESelectInfo::OnMouseClick);
        }
        bool AllBound(bool Expected)const
        {
            return Button->OnClicked.IsBound()==Expected&&Button->OnPressed.IsBound()==Expected
                &&Button->OnReleased.IsBound()==Expected&&Button->OnHovered.IsBound()==Expected&&Button->OnUnhovered.IsBound()==Expected
                &&CheckBox->OnCheckStateChanged.IsBound()==Expected&&Editable->OnTextChanged.IsBound()==Expected
                &&Editable->OnTextCommitted.IsBound()==Expected&&Slider->OnValueChanged.IsBound()==Expected&&Combo->OnSelectionChanged.IsBound()==Expected;
        }
    };
    asIScriptFunction* FindEventControl(FAutomationTestBase& Test,FEventRuntime& Program,const TCHAR* Name,int32 Count)
    {
        auto* Engine=Program.Runtime.GetScriptEngine();if(!Test.TestNotNull(TEXT("Widget event owned SDK"),Engine))return nullptr;
        asIScriptFunction* Found=nullptr;
        for(asUINT M=0;M<Engine->GetModuleCount();++M)
        {
            auto* Module=Engine->GetModuleByIndex(M);if(!Module)continue;
            for(asUINT F=0;F<Module->GetFunctionCount();++F)
            {
                auto* Function=Module->GetFunctionByIndex(F);asDWORD Flags=0;
                if(!Function||Function->GetObjectType()||FCStringAnsi::Strlen(Function->GetNamespace())
                    ||FString(Name)!=UTF8_TO_TCHAR(Function->GetName())||Function->GetParamCount()!=asUINT(Count)
                    ||Function->GetReturnTypeId(&Flags)!=asTYPEID_INT32||Flags!=0)continue;
                if(Found){Test.AddError(TEXT("Ambiguous Widget event control export"));return nullptr;}
                Found=Function;
            }
        }
        Test.TestNotNull(Name,Found);return Found;
    }
    bool EventCall(FAutomationTestBase& Test,FEventRuntime& Program,const TCHAR* Name,TArray<UObject*> Objects,
        const FName* TargetName=nullptr,const TCHAR* ExpectedException=nullptr)
    {
        auto* Function=FindEventControl(Test,Program,Name,Objects.Num()+(TargetName?1:0));if(!Function)return false;
        auto* Engine=Program.Runtime.GetScriptEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if(!Test.TestNotNull(TEXT("Widget event exact SDK owner"),Owner))return false;
        FAngelscriptEngineScope Scope(*Owner);
        auto* Context=Engine->CreateContext();if(!Test.TestNotNull(TEXT("Widget event execution context"),Context))return false;
        ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare Widget event control"),Context->Prepare(Function),int(asSUCCESS)))return false;
        for(int32 P=0;P<Objects.Num();++P)
        {
            int TypeId=0;asDWORD Flags=0;
            if(Function->GetParam(P,&TypeId,&Flags)<0)return false;
            asITypeInfo* Type=Engine->GetTypeInfoById(TypeId);
            const TCHAR* Expected=P==0?TEXT("UWidgetDynamicControl"):Objects.Num()==2?TEXT("UButton"):
                P==1?TEXT("UButton"):P==2?TEXT("UCheckBox"):P==3?TEXT("UEditableText"):P==4?TEXT("USlider"):TEXT("UComboBoxString");
            if(!Test.TestTrue(TEXT("Exact Widget event object signature"),Type&&Flags==0&&FString(Expected)==UTF8_TO_TCHAR(Type->GetName())))return false;
            if(!Test.TestEqual(TEXT("Set Widget event object argument"),Context->SetArgObject(P,Objects[P]),int(asSUCCESS)))return false;
        }
        if(TargetName)
        {
            int TypeId=0;asDWORD Flags=0;Function->GetParam(Objects.Num(),&TypeId,&Flags);
            auto* Type=Engine->GetTypeInfoById(TypeId);
            if(!Test.TestTrue(TEXT("Exact Widget event FName argument"),Type&&FString(TEXT("FName"))==UTF8_TO_TCHAR(Type->GetName())&&Flags==(asTM_INREF|asTM_CONST)))return false;
            if(!Test.TestEqual(TEXT("Set Widget event FName"),Context->SetArgAddress(Objects.Num(),const_cast<FName*>(TargetName)),int(asSUCCESS)))return false;
        }
        const int State=Context->Execute();const FString Exception=UTF8_TO_TCHAR(Context->GetExceptionString()?Context->GetExceptionString():"");
        if(ExpectedException)return Test.TestEqual(TEXT("Invalid Widget event binding fails in script"),State,int(asEXECUTION_EXCEPTION))
            &&Test.TestTrue(*Exception,Exception.Contains(ExpectedException));
        return Test.TestEqual(*Exception,State,int(asEXECUTION_FINISHED))&&Test.TestEqual(Name,int32(Context->GetReturnDWord()),1);
    }
    bool EventCounters(FAutomationTestBase& Test,UObject* Target,int32 Click,int32 Other)
    {
        const TCHAR* Names[]={TEXT("ClickCount"),TEXT("PressCount"),TEXT("ReleaseCount"),TEXT("HoverCount"),TEXT("UnhoverCount"),TEXT("CheckChangedCount"),TEXT("TextChangedCount"),TEXT("TextCommittedCount"),TEXT("SliderChangedCount"),TEXT("ComboSelectionChangedCount")};
        bool Passed=true;for(int32 I=0;I<UE_ARRAY_COUNT(Names);++I)
        {
            Passed&=VerifyByPath<FIntProperty,int32>(Test,Target,Names[I],I==0?Click:Other,Names[I]);
        }
        return Passed;
    }
    bool EventValues(FAutomationTestBase& Test,UObject* Target,bool Checked,const FString& Text,double Value)
    {
        bool Passed=VerifyByPath<FBoolProperty,bool>(Test,Target,TEXT("bLastChecked"),Checked,TEXT("Native bool callback"));
        Passed&=VerifyByPath<FStrProperty,FString>(Test,Target,TEXT("LastText"),Text,TEXT("Native changed Unicode text"));
        Passed&=VerifyByPath<FStrProperty,FString>(Test,Target,TEXT("LastCommittedText"),Text,TEXT("Native committed Unicode text"));
        Passed&=VerifyByPath<FStrProperty,FString>(Test,Target,TEXT("LastSelectedItem"),Text,TEXT("Native by-value selected string"));
        Passed&=VerifyByPath<FDoubleProperty,double>(Test,Target,TEXT("LastSliderValue"),Value,TEXT("Native float32 callback to source float"));
        Passed&=VerifyByPath<FIntProperty,int32>(Test,Target,TEXT("LastCommitMethod"),int32(ETextCommit::OnEnter),TEXT("Native text enum"));
        Passed&=VerifyByPath<FIntProperty,int32>(Test,Target,TEXT("LastSelectionType"),int32(ESelectInfo::OnMouseClick),TEXT("Native selection enum"));return Passed;
    }
TEST_CLASS_WITH_FLAGS(WidgetEventControls,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(DuplicateBindingsAndSelectiveUnbindPreserveOtherTargets)
    {
        FEventRuntime Program;auto* Class=Program.LoadClass(*TestRunner,ControlSource,TEXT("UWidgetDynamicControl"));ASSERT_THAT(IsNotNull(Class));
        FEventWidgets Widgets;TStrongObjectPtr<UObject> A(NewObject<UObject>(GetTransientPackage(),Class)),B(NewObject<UObject>(GetTransientPackage(),Class));
        for(UObject* Target:{A.Get(),B.Get()})
        {
            ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindAllWidgetEvents"),Widgets.Arguments(Target))));
            ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindAllWidgetEvents"),Widgets.Arguments(Target))));
        }
        ASSERT_THAT(IsTrue(Widgets.AllBound(true)));Widgets.Broadcast();
        ASSERT_THAT(IsTrue(EventCounters(*TestRunner,A.Get(),1,1)));ASSERT_THAT(IsTrue(EventCounters(*TestRunner,B.Get(),1,1)));
        ASSERT_THAT(IsTrue(EventValues(*TestRunner,A.Get(),true,TEXT("事件 Changed"),0.625)));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("UnbindClicked"),{A.Get(),Widgets.Button.Get()})));
        Widgets.Broadcast(false,TEXT("二次 Changed"),0.375f);
        ASSERT_THAT(IsTrue(EventCounters(*TestRunner,A.Get(),1,2)));ASSERT_THAT(IsTrue(EventCounters(*TestRunner,B.Get(),2,2)));
        ASSERT_THAT(IsTrue(EventValues(*TestRunner,A.Get(),false,TEXT("二次 Changed"),0.375)));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("UnbindAllWidgetEvents"),Widgets.Arguments(A.Get()))));
        Widgets.Broadcast();ASSERT_THAT(IsTrue(EventCounters(*TestRunner,A.Get(),1,2)));ASSERT_THAT(IsTrue(EventCounters(*TestRunner,B.Get(),3,3)));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("ClearAllWidgetEvents"),Widgets.Arguments(B.Get()))));
        ASSERT_THAT(IsTrue(Widgets.AllBound(false)));Widgets.Broadcast();
        ASSERT_THAT(IsTrue(EventCounters(*TestRunner,A.Get(),1,2)));ASSERT_THAT(IsTrue(EventCounters(*TestRunner,B.Get(),3,3)));
        TestRunner->AddInfo(TEXT("Widget events operations: events=10 duplicateUnique=1 targets=2 selectiveUnbind=1 unbindObject=1 clear=1 twoParameterUpdates=1 unicode=1"));
    }
    TEST_METHOD(EventValueCopiesAndInvalidBindingsLeaveNativeSourcesIntact)
    {
        FEventRuntime Program;auto* Class=Program.LoadClass(*TestRunner,ControlSource,TEXT("UWidgetDynamicControl"));ASSERT_THAT(IsNotNull(Class));
        FEventWidgets Widgets;TStrongObjectPtr<UObject> Target(NewObject<UObject>(GetTransientPackage(),Class));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindAllWidgetEvents"),Widgets.Arguments(Target.Get()))));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("CopyAndClearWidgetEvents"),Widgets.Arguments(Target.Get()))));
        {
            auto* Sdk=Program.Runtime.GetScriptEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Sdk);ASSERT_THAT(IsNotNull(Owner));
            FAngelscriptEngineScope Scope(*Owner);
            struct FNativeFact{const TCHAR* Name;const TCHAR* Header;const TCHAR* CppType;};
            const FNativeFact Facts[]={
                {TEXT("FOnButtonClickedEvent"),TEXT("Components/Button.h"),TEXT("FOnButtonClickedEvent")},
                {TEXT("FOnButtonPressedEvent"),TEXT("Components/Button.h"),TEXT("FOnButtonPressedEvent")},
                {TEXT("FOnButtonReleasedEvent"),TEXT("Components/Button.h"),TEXT("FOnButtonReleasedEvent")},
                {TEXT("FOnButtonHoverEvent"),TEXT("Components/Button.h"),TEXT("FOnButtonHoverEvent")},
                {TEXT("FOnCheckBoxComponentStateChanged"),TEXT("Components/CheckBox.h"),TEXT("FOnCheckBoxComponentStateChanged")},
                {TEXT("FOnEditableTextChangedEvent__EditableText"),TEXT("Components/EditableText.h"),TEXT("UEditableText::FOnEditableTextChangedEvent")},
                {TEXT("FOnEditableTextCommittedEvent__EditableText"),TEXT("Components/EditableText.h"),TEXT("UEditableText::FOnEditableTextCommittedEvent")},
                {TEXT("FOnFloatValueChangedEvent"),TEXT("Components/Slider.h"),TEXT("FOnFloatValueChangedEvent")},
                {TEXT("FOnSelectionChangedEvent__ComboBoxString"),TEXT("Components/ComboBoxString.h"),TEXT("UComboBoxString::FOnSelectionChangedEvent")},
            };
            for(const auto& Fact:Facts)
            {
                auto* Type=Sdk->GetTypeInfoByName(TCHAR_TO_UTF8(Fact.Name));ASSERT_THAT(IsNotNull(Type));
                const auto Usage=FAngelscriptTypeUsage::FromTypeId(Type->GetTypeId());ASSERT_THAT(IsTrue(Usage.IsValid()));
                FAngelscriptType::FCppForm Form;ASSERT_THAT(IsTrue(Usage.GetCppForm(Form)));
                ASSERT_THAT(AreEqual(FString(Fact.CppType),Form.CppType));
                ASSERT_THAT(AreEqual(FString::Printf(TEXT("#include \"%s\""),Fact.Header),Form.CppHeader));
            }
        }

        auto Copy=Widgets.Button->OnClicked;Copy.Clear();ASSERT_THAT(IsTrue(Widgets.AllBound(true)));ASSERT_THAT(IsFalse(Copy.IsBound()));
        Widgets.Broadcast();ASSERT_THAT(IsTrue(EventCounters(*TestRunner,Target.Get(),1,1)));
        const FName Missing(TEXT("MissingWidgetHandler")),Wrong(TEXT("InvalidClicked")),Valid(TEXT("HandleClicked"));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindInvalidWidgetEvent"),{Target.Get(),Widgets.Button.Get()},&Missing,TEXT("Could not find"))));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindInvalidWidgetEvent"),{Target.Get(),Widgets.Button.Get()},&Wrong,TEXT("not compatible"))));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindInvalidWidgetEvent"),{nullptr,Widgets.Button.Get()},&Valid,TEXT("Null object"))));
        ASSERT_THAT(IsTrue(Widgets.AllBound(true)));Widgets.Broadcast();ASSERT_THAT(IsTrue(EventCounters(*TestRunner,Target.Get(),2,2)));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindInvalidWidgetEvent"),{Target.Get(),Widgets.Button.Get()},&Valid)));
        Widgets.Broadcast();ASSERT_THAT(IsTrue(EventCounters(*TestRunner,Target.Get(),3,3)));
        TestRunner->AddInfo(TEXT("Widget events copies: scriptCopies=10 nativeCopy=1 independentClear=1 nativeCppFacts=9 invalidMissingWrongNull=3 noNativeMutation=1 laterValidBinding=1"));
    }
    TEST_METHOD(NativeWidgetEventsKeepTargetsWeakAcrossGarbageCollection)
    {
        FEventRuntime Program;auto* Class=Program.LoadClass(*TestRunner,ControlSource,TEXT("UWidgetDynamicControl"));ASSERT_THAT(IsNotNull(Class));
        FEventWidgets Widgets;TStrongObjectPtr<UObject> A(NewObject<UObject>(GetTransientPackage(),Class)),B(NewObject<UObject>(GetTransientPackage(),Class));
        TWeakObjectPtr<UObject> WeakA(A.Get()),WeakB(B.Get());
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindAllWidgetEvents"),Widgets.Arguments(A.Get()))));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,Program,TEXT("BindAllWidgetEvents"),Widgets.Arguments(B.Get()))));
        A.Reset();CollectGarbage(RF_NoFlags,true);ASSERT_THAT(IsFalse(WeakA.IsValid()));ASSERT_THAT(IsTrue(WeakB.IsValid()));
        Widgets.Broadcast();ASSERT_THAT(IsTrue(EventCounters(*TestRunner,B.Get(),1,1)));ASSERT_THAT(IsTrue(Widgets.AllBound(true)));
        B.Reset();CollectGarbage(RF_NoFlags,true);ASSERT_THAT(IsFalse(WeakB.IsValid()));
        Widgets.Broadcast();ASSERT_THAT(IsTrue(Widgets.AllBound(false)));
        TestRunner->AddInfo(TEXT("Widget events ownership: events=10 nativeWidgetRootsOnly=1 twoTargetRootsRemoved=1 collectedOneThenBoth=1 broadcastsAfterGc=1 weakDelegates=1"));
    }
    TEST_METHOD(RetiredRuntimeTargetsStopWhileOtherRuntimeStillReceivesEvents)
    {
        FEventRuntime A,B;auto* ClassA=A.LoadClass(*TestRunner,ControlSource,TEXT("UWidgetDynamicControl"));auto* ClassB=B.LoadClass(*TestRunner,ControlSource,TEXT("UWidgetDynamicControl"));
        ASSERT_THAT(IsNotNull(ClassA));ASSERT_THAT(IsNotNull(ClassB));ASSERT_THAT(IsTrue(ClassA!=ClassB));
        FEventWidgets Widgets;TStrongObjectPtr<UObject> TargetA(NewObject<UObject>(GetTransientPackage(),ClassA)),TargetB(NewObject<UObject>(GetTransientPackage(),ClassB));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,A,TEXT("BindAllWidgetEvents"),Widgets.Arguments(TargetA.Get()))));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,B,TEXT("BindAllWidgetEvents"),Widgets.Arguments(TargetB.Get()))));
        Widgets.Broadcast();ASSERT_THAT(IsTrue(EventCounters(*TestRunner,TargetA.Get(),1,1)));ASSERT_THAT(IsTrue(EventCounters(*TestRunner,TargetB.Get(),1,1)));
        A.Runtime.Stop();A.Runtime.Stop();ASSERT_THAT(IsFalse(A.Runtime.IsReady()));ASSERT_THAT(IsTrue(B.Runtime.IsReady()));
        CollectGarbage(RF_NoFlags,true);Widgets.Broadcast(false,TEXT("surviving runtime"),0.375f);
        ASSERT_THAT(IsTrue(EventCounters(*TestRunner,TargetA.Get(),1,1)));ASSERT_THAT(IsTrue(EventCounters(*TestRunner,TargetB.Get(),2,2)));
        ASSERT_THAT(IsTrue(EventValues(*TestRunner,TargetB.Get(),false,TEXT("surviving runtime"),0.375)));
        ASSERT_THAT(IsTrue(EventCall(*TestRunner,B,TEXT("ClearAllWidgetEvents"),Widgets.Arguments(TargetB.Get()))));
        ASSERT_THAT(IsTrue(Widgets.AllBound(false)));Widgets.Broadcast();
        ASSERT_THAT(IsTrue(EventCounters(*TestRunner,TargetA.Get(),1,1)));ASSERT_THAT(IsTrue(EventCounters(*TestRunner,TargetB.Get(),2,2)));
        TestRunner->AddInfo(TEXT("Widget events retirement: runtimes=2 sharedWidgets=5 events=10 repeatedStop=1 retiredTargetUnchanged=1 survivingTargetReceives=1 gcAcrossStop=1 survivorClear=1"));
    }
};
}
#endif
