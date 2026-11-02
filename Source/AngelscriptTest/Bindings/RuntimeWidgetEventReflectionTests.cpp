#include "CQTest.h"
#include "Components/Button.h"
#include "Components/EditableText.h"
#include "Components/Slider.h"
#include "Components/ComboBoxString.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetEventReflectionTests
{
TEST_CLASS_WITH_FLAGS(WidgetEventReflection,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ButtonEventDelegateReflectionSurfaces)
	{
		auto FindButtonDelegateProperty = [](const TCHAR* PropertyName) -> FMulticastDelegateProperty*
		{
			return FindFProperty<FMulticastDelegateProperty>(UButton::StaticClass(), PropertyName);
		};
		auto CountSignatureParameters = [](const UFunction* SignatureFunction) -> int32
		{
			int32 Count = 0;
			for (TFieldIterator<FProperty> ParamIt(SignatureFunction); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (!ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					++Count;
				}
			}
			return Count;
		};

		FMulticastDelegateProperty* ClickedProperty = FindButtonDelegateProperty(TEXT("OnClicked"));
		FMulticastDelegateProperty* PressedProperty = FindButtonDelegateProperty(TEXT("OnPressed"));
		FMulticastDelegateProperty* ReleasedProperty = FindButtonDelegateProperty(TEXT("OnReleased"));
		FMulticastDelegateProperty* HoveredProperty = FindButtonDelegateProperty(TEXT("OnHovered"));
		FMulticastDelegateProperty* UnhoveredProperty = FindButtonDelegateProperty(TEXT("OnUnhovered"));
		ASSERT_THAT(IsNotNull(ClickedProperty, TEXT("UButton.OnClicked should remain reflected")));
		ASSERT_THAT(IsNotNull(PressedProperty, TEXT("UButton.OnPressed should remain reflected")));
		ASSERT_THAT(IsNotNull(ReleasedProperty, TEXT("UButton.OnReleased should remain reflected")));
		ASSERT_THAT(IsNotNull(HoveredProperty, TEXT("UButton.OnHovered should remain reflected")));
		ASSERT_THAT(IsNotNull(UnhoveredProperty, TEXT("UButton.OnUnhovered should remain reflected")));
		if (ClickedProperty == nullptr
			|| PressedProperty == nullptr
			|| ReleasedProperty == nullptr
			|| HoveredProperty == nullptr
			|| UnhoveredProperty == nullptr)
		{
			return;
		}

		UFunction* ClickedSignature = ClickedProperty->SignatureFunction;
		UFunction* PressedSignature = PressedProperty->SignatureFunction;
		UFunction* ReleasedSignature = ReleasedProperty->SignatureFunction;
		UFunction* HoveredSignature = HoveredProperty->SignatureFunction;
		UFunction* UnhoveredSignature = UnhoveredProperty->SignatureFunction;
		ASSERT_THAT(IsNotNull(ClickedSignature, TEXT("UButton.OnClicked should expose a delegate signature")));
		ASSERT_THAT(IsNotNull(PressedSignature, TEXT("UButton.OnPressed should expose a delegate signature")));
		ASSERT_THAT(IsNotNull(ReleasedSignature, TEXT("UButton.OnReleased should expose a delegate signature")));
		ASSERT_THAT(IsNotNull(HoveredSignature, TEXT("UButton.OnHovered should expose a delegate signature")));
		ASSERT_THAT(IsNotNull(UnhoveredSignature, TEXT("UButton.OnUnhovered should expose a delegate signature")));
		if (ClickedSignature == nullptr
			|| PressedSignature == nullptr
			|| ReleasedSignature == nullptr
			|| HoveredSignature == nullptr
			|| UnhoveredSignature == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(0, CountSignatureParameters(ClickedSignature), TEXT("UButton.OnClicked should expose no payload parameters")));
		ASSERT_THAT(AreEqual(0, CountSignatureParameters(PressedSignature), TEXT("UButton.OnPressed should expose no payload parameters")));
		ASSERT_THAT(AreEqual(0, CountSignatureParameters(ReleasedSignature), TEXT("UButton.OnReleased should expose no payload parameters")));
		ASSERT_THAT(AreEqual(0, CountSignatureParameters(HoveredSignature), TEXT("UButton.OnHovered should expose no payload parameters")));
		ASSERT_THAT(AreEqual(0, CountSignatureParameters(UnhoveredSignature), TEXT("UButton.OnUnhovered should expose no payload parameters")));
		TestRunner->AddInfo(TEXT("Retained Widget event reflection: ButtonEventDelegateReflectionSurfaces assertions=15 nativeOnly=1"));
	}


	TEST_METHOD(WidgetAdditionalEventDelegateReflectionSurfaces)
	{
		auto FindMulticastDelegateProperty = [](UClass* Class, const TCHAR* PropertyName) -> FMulticastDelegateProperty*
		{
			return FindFProperty<FMulticastDelegateProperty>(Class, PropertyName);
		};
		auto CountSignatureParameters = [](const UFunction* SignatureFunction) -> int32
		{
			int32 Count = 0;
			for (TFieldIterator<FProperty> ParamIt(SignatureFunction); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (!ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					++Count;
				}
			}
			return Count;
		};
		auto SignatureHasPropertyType = [](const UFunction* SignatureFunction, const FFieldClass* PropertyClass) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(SignatureFunction); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (!ParamIt->HasAnyPropertyFlags(CPF_ReturnParm) && ParamIt->IsA(PropertyClass))
				{
					return true;
				}
			}
			return false;
		};
		auto SignatureHasEnumParameter = [](const UFunction* SignatureFunction, const TCHAR* EnumName) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(SignatureFunction); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				const FByteProperty* ByteParam = CastField<FByteProperty>(*ParamIt);
				if (ByteParam != nullptr && ByteParam->Enum != nullptr && ByteParam->Enum->GetName() == EnumName)
				{
					return true;
				}

				const FEnumProperty* EnumParam = CastField<FEnumProperty>(*ParamIt);
				if (EnumParam != nullptr && EnumParam->GetEnum() != nullptr && EnumParam->GetEnum()->GetName() == EnumName)
				{
					return true;
				}
			}
			return false;
		};

		FMulticastDelegateProperty* EditableTextCommittedProperty = FindMulticastDelegateProperty(UEditableText::StaticClass(), TEXT("OnTextCommitted"));
		FMulticastDelegateProperty* SliderValueChangedProperty = FindMulticastDelegateProperty(USlider::StaticClass(), TEXT("OnValueChanged"));
		FMulticastDelegateProperty* ComboSelectionChangedProperty = FindMulticastDelegateProperty(UComboBoxString::StaticClass(), TEXT("OnSelectionChanged"));
		ASSERT_THAT(IsNotNull(EditableTextCommittedProperty, TEXT("UEditableText.OnTextCommitted should remain reflected")));
		ASSERT_THAT(IsNotNull(SliderValueChangedProperty, TEXT("USlider.OnValueChanged should remain reflected")));
		ASSERT_THAT(IsNotNull(ComboSelectionChangedProperty, TEXT("UComboBoxString.OnSelectionChanged should remain reflected")));
		if (EditableTextCommittedProperty == nullptr
			|| SliderValueChangedProperty == nullptr
			|| ComboSelectionChangedProperty == nullptr)
		{
			return;
		}

		UFunction* EditableTextCommittedSignature = EditableTextCommittedProperty->SignatureFunction;
		UFunction* SliderValueChangedSignature = SliderValueChangedProperty->SignatureFunction;
		UFunction* ComboSelectionChangedSignature = ComboSelectionChangedProperty->SignatureFunction;
		ASSERT_THAT(IsNotNull(EditableTextCommittedSignature, TEXT("UEditableText.OnTextCommitted should expose a delegate signature")));
		ASSERT_THAT(IsNotNull(SliderValueChangedSignature, TEXT("USlider.OnValueChanged should expose a delegate signature")));
		ASSERT_THAT(IsNotNull(ComboSelectionChangedSignature, TEXT("UComboBoxString.OnSelectionChanged should expose a delegate signature")));
		if (EditableTextCommittedSignature == nullptr
			|| SliderValueChangedSignature == nullptr
			|| ComboSelectionChangedSignature == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(2, CountSignatureParameters(EditableTextCommittedSignature), TEXT("UEditableText.OnTextCommitted should expose text and commit method parameters")));
		ASSERT_THAT(IsTrue(SignatureHasPropertyType(EditableTextCommittedSignature, FTextProperty::StaticClass()), TEXT("UEditableText.OnTextCommitted should expose an FText parameter")));
		ASSERT_THAT(IsTrue(SignatureHasEnumParameter(EditableTextCommittedSignature, TEXT("ETextCommit")), TEXT("UEditableText.OnTextCommitted should expose ETextCommit")));

		ASSERT_THAT(AreEqual(1, CountSignatureParameters(SliderValueChangedSignature), TEXT("USlider.OnValueChanged should expose one value parameter")));
		ASSERT_THAT(IsTrue(
			SignatureHasPropertyType(SliderValueChangedSignature, FFloatProperty::StaticClass())
				|| SignatureHasPropertyType(SliderValueChangedSignature, FDoubleProperty::StaticClass()),
			TEXT("USlider.OnValueChanged should expose a float/double value parameter")));

		ASSERT_THAT(AreEqual(2, CountSignatureParameters(ComboSelectionChangedSignature), TEXT("UComboBoxString.OnSelectionChanged should expose item and selection type parameters")));
		ASSERT_THAT(IsTrue(SignatureHasPropertyType(ComboSelectionChangedSignature, FStrProperty::StaticClass()), TEXT("UComboBoxString.OnSelectionChanged should expose a string item parameter")));
		ASSERT_THAT(IsTrue(SignatureHasEnumParameter(ComboSelectionChangedSignature, TEXT("ESelectInfo")), TEXT("UComboBoxString.OnSelectionChanged should expose ESelectInfo")));
		TestRunner->AddInfo(TEXT("Retained Widget event reflection: WidgetAdditionalEventDelegateReflectionSurfaces assertions=14 nativeOnly=1"));
	}


};
}
#endif
