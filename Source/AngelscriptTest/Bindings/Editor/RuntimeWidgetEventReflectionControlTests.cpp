#include "CQTest.h"
#include "RuntimeWidgetEventTestUtils.h"
#include "AngelscriptInclude.h"
#include "AngelscriptEngine.h"
#include "AngelscriptType.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableText.h"
#include "Components/Slider.h"
#include "Components/ComboBoxString.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StructOnScope.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetEventReflectionTests
{
    using AngelscriptWidgetEventTests::FEventRuntime;
    using AngelscriptWidgetEventTests::VerifyByPath;
    static const TCHAR* PublishedSource=TEXT(R"AS(UCLASS()
class UWidgetDynamicControl : UObject
{
    UPROPERTY(BlueprintAssignable) FOnButtonClickedEvent Clicked;
    UPROPERTY(BlueprintAssignable) FOnButtonPressedEvent Pressed;
    UPROPERTY(BlueprintAssignable) FOnButtonReleasedEvent Released;
    UPROPERTY(BlueprintAssignable) FOnButtonHoverEvent Hovered;
    UPROPERTY(BlueprintAssignable) FOnButtonHoverEvent Unhovered;
    UPROPERTY(BlueprintAssignable) FOnCheckBoxComponentStateChanged Checked;
    UPROPERTY(BlueprintAssignable) FOnEditableTextChangedEvent__EditableText Changed;
    UPROPERTY(BlueprintAssignable) FOnEditableTextCommittedEvent__EditableText Committed;
    UPROPERTY(BlueprintAssignable) FOnFloatValueChangedEvent Value;
    UPROPERTY(BlueprintAssignable) FOnSelectionChangedEvent__ComboBoxString Selection;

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
)AS")
        TEXT(R"AS(				void HandleSliderValueChanged(float32 Value)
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
)AS")
        TEXT(R"AS(int ClearAllWidgetEvents(UWidgetDynamicControl Harness, UButton Button, UCheckBox CheckBox, UEditableText Editable, USlider Slider, UComboBoxString Combo)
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

)AS")
        TEXT(R"AS(int CopyToReflected(UWidgetDynamicControl Harness,UButton Button,UCheckBox CheckBox,UEditableText Editable,USlider Slider,UComboBoxString Combo)
{
    Harness.Clicked = Button.OnClicked;
    Harness.Pressed = Button.OnPressed;
    Harness.Released = Button.OnReleased;
    Harness.Hovered = Button.OnHovered;
    Harness.Unhovered = Button.OnUnhovered;
    Harness.Checked = CheckBox.OnCheckStateChanged;
    Harness.Changed = Editable.OnTextChanged;
    Harness.Committed = Editable.OnTextCommitted;
    Harness.Value = Slider.OnValueChanged;
    Harness.Selection = Combo.OnSelectionChanged;
    return 1;
}
int ClearReflected(UWidgetDynamicControl Harness)
{
    Harness.Clicked.Clear();
    Harness.Pressed.Clear();
    Harness.Released.Clear();
    Harness.Hovered.Clear();
    Harness.Unhovered.Clear();
    Harness.Checked.Clear();
    Harness.Changed.Clear();
    Harness.Committed.Clear();
    Harness.Value.Clear();
    Harness.Selection.Clear();
    return 1;
}
)AS");
    static const TCHAR* HostSource=TEXT(R"AS(
UCLASS()
class UWidgetEventMetadata : UObject { UPROPERTY() int Marker = 1; }
int NativeEventsUnbound(UButton Button,UCheckBox CheckBox,UEditableText Editable,USlider Slider,UComboBoxString Combo)
{
    return (!Button.OnClicked.IsBound() && !Button.OnPressed.IsBound() && !Button.OnReleased.IsBound()
        && !Button.OnHovered.IsBound() && !Button.OnUnhovered.IsBound() && !CheckBox.OnCheckStateChanged.IsBound()
        && !Editable.OnTextChanged.IsBound() && !Editable.OnTextCommitted.IsBound()
        && !Slider.OnValueChanged.IsBound() && !Combo.OnSelectionChanged.IsBound()) ? 1 : 0;
}
)AS");
    struct FEventFact
    {
        UClass* Owner;
        const TCHAR* NativeName;
        const TCHAR* Type;
        const TCHAR* ReflectedName;
        const TCHAR* Counter;
    };
    TArray<FEventFact> EventFacts()
    {
        return {
            {UButton::StaticClass(),TEXT("OnClicked"),TEXT("FOnButtonClickedEvent"),TEXT("Clicked"),TEXT("ClickCount")},
            {UButton::StaticClass(),TEXT("OnPressed"),TEXT("FOnButtonPressedEvent"),TEXT("Pressed"),TEXT("PressCount")},
            {UButton::StaticClass(),TEXT("OnReleased"),TEXT("FOnButtonReleasedEvent"),TEXT("Released"),TEXT("ReleaseCount")},
            {UButton::StaticClass(),TEXT("OnHovered"),TEXT("FOnButtonHoverEvent"),TEXT("Hovered"),TEXT("HoverCount")},
            {UButton::StaticClass(),TEXT("OnUnhovered"),TEXT("FOnButtonHoverEvent"),TEXT("Unhovered"),TEXT("UnhoverCount")},
            {UCheckBox::StaticClass(),TEXT("OnCheckStateChanged"),TEXT("FOnCheckBoxComponentStateChanged"),TEXT("Checked"),TEXT("CheckChangedCount")},
            {UEditableText::StaticClass(),TEXT("OnTextChanged"),TEXT("FOnEditableTextChangedEvent__EditableText"),TEXT("Changed"),TEXT("TextChangedCount")},
            {UEditableText::StaticClass(),TEXT("OnTextCommitted"),TEXT("FOnEditableTextCommittedEvent__EditableText"),TEXT("Committed"),TEXT("TextCommittedCount")},
            {USlider::StaticClass(),TEXT("OnValueChanged"),TEXT("FOnFloatValueChangedEvent"),TEXT("Value"),TEXT("SliderChangedCount")},
            {UComboBoxString::StaticClass(),TEXT("OnSelectionChanged"),TEXT("FOnSelectionChangedEvent__ComboBoxString"),TEXT("Selection"),TEXT("ComboSelectionChangedCount")},
        };
    }
    struct FWidgets
    {
        TStrongObjectPtr<UButton> Button{NewObject<UButton>()};
        TStrongObjectPtr<UCheckBox> CheckBox{NewObject<UCheckBox>()};
        TStrongObjectPtr<UEditableText> Editable{NewObject<UEditableText>()};
        TStrongObjectPtr<USlider> Slider{NewObject<USlider>()};
        TStrongObjectPtr<UComboBoxString> Combo{NewObject<UComboBoxString>()};
        TArray<UObject*> Args(UObject* Target)const{return {Target,Button.Get(),CheckBox.Get(),Editable.Get(),Slider.Get(),Combo.Get()};}
        TArray<UObject*> Controls()const{return {Button.Get(),CheckBox.Get(),Editable.Get(),Slider.Get(),Combo.Get()};}
    };
    bool CallReflection(FAutomationTestBase& Test,FEventRuntime& Program,const TCHAR* Name,const TArray<UObject*>& Args)
    {
        auto* Sdk=Program.Runtime.GetScriptEngine();if(!Test.TestNotNull(TEXT("Event reflection SDK"),Sdk))return false;
        asIScriptFunction* Found=nullptr;
        for(asUINT M=0;M<Sdk->GetModuleCount();++M)
        {
            auto* Module=Sdk->GetModuleByIndex(M);if(!Module)continue;
            for(asUINT I=0;I<Module->GetFunctionCount();++I)
            {
                auto* Candidate=Module->GetFunctionByIndex(I);asDWORD Flags=0;
                if(!Candidate||Candidate->GetObjectType()||FCStringAnsi::Strlen(Candidate->GetNamespace())
                    ||FString(Name)!=UTF8_TO_TCHAR(Candidate->GetName())||Candidate->GetParamCount()!=asUINT(Args.Num())
                    ||Candidate->GetReturnTypeId(&Flags)!=asTYPEID_INT32||Flags!=0)continue;
                if(Found){Test.AddError(TEXT("Ambiguous event reflection export"));return false;}Found=Candidate;
            }
        }
        if(!Test.TestNotNull(Name,Found))return false;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Sdk);if(!Test.TestNotNull(TEXT("Owned reflection engine"),Owner))return false;
        FAngelscriptEngineScope Scope(*Owner);auto* Context=Sdk->CreateContext();if(!Test.TestNotNull(TEXT("Reflection execution context"),Context))return false;
        ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare event reflection export"),Context->Prepare(Found),int(asSUCCESS)))return false;
        for(int32 I=0;I<Args.Num();++I)
        {
            int TypeId=0;asDWORD Flags=0;if(Found->GetParam(I,&TypeId,&Flags)<0)return false;
            auto* Type=Sdk->GetTypeInfoById(TypeId);
            const FString TypeName=Type?UTF8_TO_TCHAR(Type->GetName()):TEXT("");
            UClass* ScriptClass=Program.Runtime.FindScriptClass(TypeName);
            const bool ExactClass=Args[I]&&(ScriptClass?ScriptClass==Args[I]->GetClass():
                TypeName==FString(Args[I]->GetClass()->GetPrefixCPP())+Args[I]->GetClass()->GetName());
            if(!Test.TestTrue(*FString::Printf(TEXT("Exact reflection object argument %d (%s)"),I,*TypeName),Type&&Flags==0&&ExactClass))return false;
            if(!Test.TestEqual(TEXT("Set event reflection argument"),Context->SetArgObject(I,Args[I]),int(asSUCCESS)))return false;
        }
        const int State=Context->Execute();const FString Error=UTF8_TO_TCHAR(Context->GetExceptionString()?Context->GetExceptionString():"");
        return Test.TestEqual(*Error,State,int(asEXECUTION_FINISHED))&&Test.TestEqual(Name,int32(Context->GetReturnDWord()),1);
    }
    bool CheckCounters(FAutomationTestBase& Test,UObject* Target,int32 Expected)
    {
        bool Passed=true;for(const auto& Fact:EventFacts())
        {
            Passed&=VerifyByPath<FIntProperty,int32>(Test,Target,Fact.Counter,Expected,Fact.Counter);
        }
        return Passed;
    }
    bool CheckValues(FAutomationTestBase& Test,UObject* Target)
    {
        const FString Text=TEXT("反射 delegate payload");bool Passed=true;
        Passed&=VerifyByPath<FBoolProperty,bool>(Test,Target,TEXT("bLastChecked"),true,TEXT("Reflected bool payload"));
        for(const TCHAR* Name:{TEXT("LastText"),TEXT("LastCommittedText"),TEXT("LastSelectedItem")})
        {
            Passed&=VerifyByPath<FStrProperty,FString>(Test,Target,Name,Text,Name);
        }
        Passed&=VerifyByPath<FDoubleProperty,double>(Test,Target,TEXT("LastSliderValue"),0.625,TEXT("Reflected float payload"));
        Passed&=VerifyByPath<FIntProperty,int32>(Test,Target,TEXT("LastCommitMethod"),int32(ETextCommit::OnEnter),TEXT("Reflected text commit enum"));
        Passed&=VerifyByPath<FIntProperty,int32>(Test,Target,TEXT("LastSelectionType"),int32(ESelectInfo::OnMouseClick),TEXT("Reflected selection enum"));return Passed;
    }
    FMulticastInlineDelegateProperty* ReflectedProperty(FAutomationTestBase& Test,UObject* Holder,const FEventFact& Fact)
    {
        auto* Property=Holder?FindFProperty<FMulticastInlineDelegateProperty>(Holder->GetClass(),Fact.ReflectedName):nullptr;
        if(!Test.TestNotNull(Fact.ReflectedName,Property))return nullptr;
        const auto* Native=FindFProperty<FMulticastDelegateProperty>(Fact.Owner,Fact.NativeName);
        if(!Test.TestTrue(TEXT("Reflected event keeps exact native signature"),Native&&Property->SignatureFunction==Native->SignatureFunction
            &&Property->HasAllPropertyFlags(CPF_BlueprintAssignable|CPF_BlueprintCallable)
            &&Property->GetSize()==sizeof(FMulticastScriptDelegate)))return nullptr;
        return Property;
    }
    bool BroadcastReflected(FAutomationTestBase& Test,UObject* Holder)
    {
        const FString Text=TEXT("反射 delegate payload");
        for(const auto& Fact:EventFacts())
        {
            auto* Property=ReflectedProperty(Test,Holder,Fact);if(!Property)return false;
            FStructOnScope Parameters(Property->SignatureFunction);void* Buffer=Parameters.GetStructMemory();
            for(TFieldIterator<FProperty> It(Property->SignatureFunction);It&&It->HasAnyPropertyFlags(CPF_Parm);++It)
            {
                FProperty* Parameter=*It;void* Address=Parameter->ContainerPtrToValuePtr<void>(Buffer);
                if(auto* Boolean=CastField<FBoolProperty>(Parameter))Boolean->SetPropertyValue(Address,true);
                else if(auto* String=CastField<FStrProperty>(Parameter))String->SetPropertyValue(Address,Text);
                else if(auto* Localized=CastField<FTextProperty>(Parameter))Localized->SetPropertyValue(Address,FText::FromString(Text));
                else if(auto* Float=CastField<FFloatProperty>(Parameter))Float->SetPropertyValue(Address,0.625f);
                else
                {
                    UEnum* Enum=nullptr;FNumericProperty* Storage=nullptr;
                    if(auto* Byte=CastField<FByteProperty>(Parameter)){Enum=Byte->Enum;Storage=Byte;}
                    else if(auto* EnumProperty=CastField<FEnumProperty>(Parameter)){Enum=EnumProperty->GetEnum();Storage=EnumProperty->GetUnderlyingProperty();}
                    if(!Test.TestTrue(TEXT("Known native event enum storage"),Enum&&Storage))return false;
                    const FString Name=Enum->GetName();
                    if(!Test.TestTrue(TEXT("Native event enum identity"),Name==TEXT("ETextCommit")||Name==TEXT("ESelectInfo")))return false;
                    Storage->SetIntPropertyValue(Address,Name==TEXT("ETextCommit")?uint64(ETextCommit::OnEnter):uint64(ESelectInfo::OnMouseClick));
                }
            }
            Property->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Holder)->ProcessDelegate<UObject>(Buffer);
        }
        return true;
    }
    bool ReflectedBound(FAutomationTestBase& Test,UObject* Holder,bool Expected)
    {
        bool Passed=true;for(const auto& Fact:EventFacts())
        {
            auto* Property=ReflectedProperty(Test,Holder,Fact);if(!Property)return false;
            Passed&=Test.TestEqual(Fact.ReflectedName,Property->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Holder)->IsBound(),Expected);
        }
        return Passed;
    }
TEST_CLASS_WITH_FLAGS(WidgetEventReflectionControls,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(HostFieldsRoundTripNativePropertyTypesAndKeepNominalIdentity)
    {
        FEventRuntime Program;auto* Class=Program.LoadClass(*TestRunner,HostSource,TEXT("UWidgetEventMetadata"));ASSERT_THAT(IsNotNull(Class));
        FWidgets Widgets;ASSERT_THAT(IsTrue(CallReflection(*TestRunner,Program,TEXT("NativeEventsUnbound"),Widgets.Controls())));
        auto* Sdk=Program.Runtime.GetScriptEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Sdk);ASSERT_THAT(IsNotNull(Owner));
        {
            FAngelscriptEngineScope Scope(*Owner);TSet<int32> NominalTypes;bool RoundTrips=true;
            for(const auto& Fact:EventFacts())
            {
                auto* Native=FindFProperty<FMulticastInlineDelegateProperty>(Fact.Owner,Fact.NativeName);ASSERT_THAT(IsNotNull(Native));
                auto* HostType=Sdk->GetTypeInfoByName(TCHAR_TO_UTF8(*FString::Printf(TEXT("%s%s"),Fact.Owner->GetPrefixCPP(),*Fact.Owner->GetName())));ASSERT_THAT(IsNotNull(HostType));
                auto* DelegateType=Sdk->GetTypeInfoByName(TCHAR_TO_UTF8(Fact.Type));ASSERT_THAT(IsNotNull(DelegateType));
                int32 Matches=0;
                for(asUINT I=0;I<HostType->GetPropertyCount();++I)
                {
                    const char* Name=nullptr;int TypeId=0,Offset=-1;HostType->GetProperty(I,&Name,&TypeId,nullptr,nullptr,&Offset);
                    if(!Name||FString(Fact.NativeName)!=UTF8_TO_TCHAR(Name))continue;
                    ++Matches;ASSERT_THAT(AreEqual(DelegateType->GetTypeId(),TypeId));ASSERT_THAT(AreEqual(int32(Native->GetOffset_ForInternal()),Offset));
                }
                ASSERT_THAT(AreEqual(1,Matches));ASSERT_THAT(AreEqual(int32(sizeof(FMulticastScriptDelegate)),int32(DelegateType->GetSize())));
                const auto Usage=FAngelscriptTypeUsage::FromTypeId(DelegateType->GetTypeId());ASSERT_THAT(IsTrue(Usage.IsValid()));
                ASSERT_THAT(IsTrue(Usage.Type->GetData()==Native->SignatureFunction));
                const auto NativeUsage=FAngelscriptTypeUsage::FromProperty(*Owner->GetTypeDatabase(),Native);
                if(!TestRunner->TestTrue(*FString::Printf(TEXT("Native-to-AS event type %s.%s"),*Fact.Owner->GetName(),Fact.NativeName),NativeUsage.IsValid())){RoundTrips=false;continue;}
                ASSERT_THAT(IsTrue(NativeUsage.Type==Usage.Type));ASSERT_THAT(AreEqual(FString(Fact.Type),NativeUsage.GetAngelscriptDeclaration()));
                ASSERT_THAT(IsTrue(Usage.MatchesProperty(Native,FAngelscriptType::EPropertyMatchType::TypeFinder)));
                NominalTypes.Add(DelegateType->GetTypeId());
            }
            ASSERT_THAT(IsTrue(RoundTrips));ASSERT_THAT(AreEqual(9,NominalTypes.Num()));
        }
        // Equal no-argument shapes still have distinct nominal delegate identities.
        FEventRuntime Invalid;
        const FString BadSource=TEXT(R"AS(
UCLASS() class UWidgetNominalRejected : UObject {}
int Wrong(UButton Button) { FOnButtonPressedEvent Pressed = Button.OnClicked; return Pressed.IsBound() ? 1 : 0; }
)AS");
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/widget-event-nominal")/Invalid.Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(BadSource,*(Root/TEXT("WrongNominal.as")))));
        FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASWidgetNominal_")+Invalid.Id;Invalid.Runtime.Start(Request);
        ASSERT_THAT(IsFalse(Invalid.Runtime.IsReady()));ASSERT_THAT(IsTrue(Invalid.Runtime.GetDiagnostic().Contains(TEXT("Stage 5"))));
        ASSERT_THAT(IsNull(Invalid.Runtime.FindScriptClass(TEXT("UWidgetNominalRejected"))));
        TestRunner->AddInfo(TEXT("Widget event reflection Host: fields=10 nativeOffsets=10 nativeToAsAdapters=10 nominalTypes=9 equalShapeAssignmentRejected=1 diskFieldUse=1"));
    }
    TEST_METHOD(PublishedNativeEventPropertiesKeepSignaturesAndIndependentBindings)
    {
        FEventRuntime Program;auto* Class=Program.LoadClass(*TestRunner,PublishedSource,TEXT("UWidgetDynamicControl"));ASSERT_THAT(IsNotNull(Class));
        FWidgets Widgets;TStrongObjectPtr<UObject> Target(NewObject<UObject>(GetTransientPackage(),Class));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,Program,TEXT("BindAllWidgetEvents"),Widgets.Args(Target.Get()))));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,Program,TEXT("CopyToReflected"),Widgets.Args(Target.Get()))));
        ASSERT_THAT(IsTrue(ReflectedBound(*TestRunner,Target.Get(),true)));ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,Target.Get())));
        ASSERT_THAT(IsTrue(CheckCounters(*TestRunner,Target.Get(),1)));ASSERT_THAT(IsTrue(CheckValues(*TestRunner,Target.Get())));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,Program,TEXT("ClearAllWidgetEvents"),Widgets.Args(Target.Get()))));
        ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,Target.Get())));ASSERT_THAT(IsTrue(CheckCounters(*TestRunner,Target.Get(),2)));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,Program,TEXT("ClearReflected"),{Target.Get()})));
        ASSERT_THAT(IsTrue(ReflectedBound(*TestRunner,Target.Get(),false)));ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,Target.Get())));
        ASSERT_THAT(IsTrue(CheckCounters(*TestRunner,Target.Get(),2)));
        TestRunner->AddInfo(TEXT("Widget event reflection publication: properties=10 exactNativeSignatures=10 assignableCallable=1 nativeStorage=1 nativeBroadcasts=20 typedPayloads=1 copiedBindingsIndependent=1 scriptClear=1"));
    }
    TEST_METHOD(ReflectedEventTargetsStayWeakAcrossRuntimeRetirementAndGc)
    {
        FEventRuntime A,B;auto* ClassA=A.LoadClass(*TestRunner,PublishedSource,TEXT("UWidgetDynamicControl"));auto* ClassB=B.LoadClass(*TestRunner,PublishedSource,TEXT("UWidgetDynamicControl"));
        ASSERT_THAT(IsNotNull(ClassA));ASSERT_THAT(IsNotNull(ClassB));ASSERT_THAT(IsTrue(ClassA!=ClassB));
        FWidgets Widgets;TStrongObjectPtr<UObject> HolderA(NewObject<UObject>(GetTransientPackage(),ClassA)),HolderB(NewObject<UObject>(GetTransientPackage(),ClassB));
        TStrongObjectPtr<UObject> TargetA(NewObject<UObject>(GetTransientPackage(),ClassA)),TargetB(NewObject<UObject>(GetTransientPackage(),ClassB));
        TWeakObjectPtr<UObject> WeakA(TargetA.Get()),WeakB(TargetB.Get());
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,A,TEXT("BindAllWidgetEvents"),Widgets.Args(TargetA.Get()))));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,A,TEXT("CopyToReflected"),Widgets.Args(HolderA.Get()))));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,A,TEXT("ClearAllWidgetEvents"),Widgets.Args(HolderA.Get()))));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,B,TEXT("BindAllWidgetEvents"),Widgets.Args(TargetB.Get()))));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,B,TEXT("CopyToReflected"),Widgets.Args(HolderB.Get()))));
        ASSERT_THAT(IsTrue(CallReflection(*TestRunner,B,TEXT("ClearAllWidgetEvents"),Widgets.Args(HolderB.Get()))));
        ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,HolderA.Get())));ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,HolderB.Get())));
        ASSERT_THAT(IsTrue(CheckCounters(*TestRunner,TargetA.Get(),1)));ASSERT_THAT(IsTrue(CheckCounters(*TestRunner,TargetB.Get(),1)));
        A.Runtime.Stop();A.Runtime.Stop();CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,HolderA.Get())));ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,HolderB.Get())));
        ASSERT_THAT(IsTrue(CheckCounters(*TestRunner,TargetA.Get(),1)));ASSERT_THAT(IsTrue(CheckCounters(*TestRunner,TargetB.Get(),2)));
        TargetA.Reset();CollectGarbage(RF_NoFlags,true);ASSERT_THAT(IsFalse(WeakA.IsValid()));
        ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,HolderA.Get())));ASSERT_THAT(IsTrue(ReflectedBound(*TestRunner,HolderA.Get(),false)));
        ASSERT_THAT(IsTrue(WeakB.IsValid()));TargetB.Reset();CollectGarbage(RF_NoFlags,true);ASSERT_THAT(IsFalse(WeakB.IsValid()));
        ASSERT_THAT(IsTrue(BroadcastReflected(*TestRunner,HolderB.Get())));ASSERT_THAT(IsTrue(ReflectedBound(*TestRunner,HolderB.Get(),false)));
        TestRunner->AddInfo(TEXT("Widget event reflection lifetime: runtimes=2 holders=2 listenerRootsRemoved=2 properties=20 nativeSignaturesStable=1 gcAcrossRetirement=1 retiredTargetStops=1 survivorContinues=1 reflectedBindingsWeak=1"));
    }
};
}
#endif
