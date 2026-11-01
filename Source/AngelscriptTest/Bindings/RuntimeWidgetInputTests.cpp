#include "CQTest.h"
#include "Blueprint/UserWidget.h"
#include "Components/SlateWrapperTypes.h"
#include "HAL/FileManager.h"
#include "Input/Events.h"
#include "Layout/Geometry.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Runtime/AngelscriptRuntime.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetInputTests
{
    struct FWidgetRuntime
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        UClass* LoadWidgetClass(FAutomationTestBase& Test, const FString& Source,
            const TCHAR* Filename, const TCHAR* ClassName)
        {
            const FString Root = FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restored-widget-input") / Id);
            if (!Test.TestTrue(TEXT("Write retained widget input source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename)))) return nullptr;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetInput_") + Id;
            Runtime.Start(Request);
            if (!Test.TestTrue(*Runtime.GetDiagnostic(), Runtime.IsReady())) return nullptr;
            UClass* WidgetClass = Runtime.FindScriptClass(ClassName);
            if (!Test.TestNotNull(*FString::Printf(TEXT("%s should compile"), ClassName), WidgetClass)) return nullptr;
            if (!Test.TestTrue(*FString::Printf(TEXT("%s should derive from UUserWidget"), ClassName),
                WidgetClass->IsChildOf(UUserWidget::StaticClass()))) return nullptr;
            return WidgetClass;
        }
    };

TEST_CLASS_WITH_FLAGS(WidgetInput, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(WidgetInputEventOverrideReflection)
    {
        FWidgetRuntime Fixture;
        UClass* WidgetClass = Fixture.LoadWidgetClass(*TestRunner, TEXT(R"AS(
			UCLASS()
			class UCoverageInputEventWidget : UUserWidget
			{
				UPROPERTY()
				int MouseDownCount = 0;

				UPROPERTY()
				int MouseUpCount = 0;

				UPROPERTY()
				int MouseMoveCount = 0;

				UPROPERTY()
				int MouseEnterCount = 0;

				UPROPERTY()
				int MouseLeaveCount = 0;

				UPROPERTY()
				int KeyDownCount = 0;

				UPROPERTY()
				int KeyUpCount = 0;

				UFUNCTION(BlueprintOverride)
				FEventReply OnMouseButtonDown(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
				{
					MouseDownCount++;
					return FEventReply::Handled();
				}

				UFUNCTION(BlueprintOverride)
				FEventReply OnMouseButtonUp(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
				{
					MouseUpCount++;
					return FEventReply::Handled();
				}

				UFUNCTION(BlueprintOverride)
				FEventReply OnMouseMove(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
				{
					MouseMoveCount++;
					return FEventReply::Unhandled();
				}

				UFUNCTION(BlueprintOverride)
				void OnMouseEnter(FGeometry MyGeometry, const FPointerEvent& MouseEvent)
				{
					MouseEnterCount++;
				}

				UFUNCTION(BlueprintOverride)
				void OnMouseLeave(const FPointerEvent& MouseEvent)
				{
					MouseLeaveCount++;
				}

				UFUNCTION(BlueprintOverride)
				FEventReply OnKeyDown(FGeometry MyGeometry, FKeyEvent InKeyEvent)
				{
					KeyDownCount++;
					return FEventReply::Handled();
				}

				UFUNCTION(BlueprintOverride)
				FEventReply OnKeyUp(FGeometry MyGeometry, FKeyEvent InKeyEvent)
				{
					KeyUpCount++;
					return FEventReply::Unhandled();
				}
			}
			)AS"),
            TEXT("ASCoverageWidgetInputEventOverrides.as"), TEXT("UCoverageInputEventWidget"));
        if (!WidgetClass) return;
		const FIntProperty* MouseDownCountProperty = FindFProperty<FIntProperty>(WidgetClass, TEXT("MouseDownCount"));
		const FIntProperty* MouseUpCountProperty = FindFProperty<FIntProperty>(WidgetClass, TEXT("MouseUpCount"));
		const FIntProperty* MouseMoveCountProperty = FindFProperty<FIntProperty>(WidgetClass, TEXT("MouseMoveCount"));
		const FIntProperty* MouseEnterCountProperty = FindFProperty<FIntProperty>(WidgetClass, TEXT("MouseEnterCount"));
		const FIntProperty* MouseLeaveCountProperty = FindFProperty<FIntProperty>(WidgetClass, TEXT("MouseLeaveCount"));
		const FIntProperty* KeyDownCountProperty = FindFProperty<FIntProperty>(WidgetClass, TEXT("KeyDownCount"));
		const FIntProperty* KeyUpCountProperty = FindFProperty<FIntProperty>(WidgetClass, TEXT("KeyUpCount"));
		ASSERT_THAT(IsNotNull(MouseDownCountProperty, TEXT("OnMouseButtonDown sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(MouseUpCountProperty, TEXT("OnMouseButtonUp sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(MouseMoveCountProperty, TEXT("OnMouseMove sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(MouseEnterCountProperty, TEXT("OnMouseEnter sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(MouseLeaveCountProperty, TEXT("OnMouseLeave sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(KeyDownCountProperty, TEXT("OnKeyDown sentinel property should be reflected")));
		ASSERT_THAT(IsNotNull(KeyUpCountProperty, TEXT("OnKeyUp sentinel property should be reflected")));

		UFunction* MouseDownFunction = WidgetClass->FindFunctionByName(TEXT("OnMouseButtonDown"));
		UFunction* MouseUpFunction = WidgetClass->FindFunctionByName(TEXT("OnMouseButtonUp"));
		UFunction* MouseMoveFunction = WidgetClass->FindFunctionByName(TEXT("OnMouseMove"));
		UFunction* MouseEnterFunction = WidgetClass->FindFunctionByName(TEXT("OnMouseEnter"));
		UFunction* MouseLeaveFunction = WidgetClass->FindFunctionByName(TEXT("OnMouseLeave"));
		UFunction* KeyDownFunction = WidgetClass->FindFunctionByName(TEXT("OnKeyDown"));
		UFunction* KeyUpFunction = WidgetClass->FindFunctionByName(TEXT("OnKeyUp"));
		ASSERT_THAT(IsNotNull(MouseDownFunction, TEXT("OnMouseButtonDown override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(MouseUpFunction, TEXT("OnMouseButtonUp override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(MouseMoveFunction, TEXT("OnMouseMove override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(MouseEnterFunction, TEXT("OnMouseEnter override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(MouseLeaveFunction, TEXT("OnMouseLeave override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(KeyDownFunction, TEXT("OnKeyDown override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(KeyUpFunction, TEXT("OnKeyUp override should generate a UFunction")));
		if (MouseDownFunction == nullptr
			|| MouseUpFunction == nullptr
			|| MouseMoveFunction == nullptr
			|| MouseEnterFunction == nullptr
			|| MouseLeaveFunction == nullptr
			|| KeyDownFunction == nullptr
			|| KeyUpFunction == nullptr)
		{
			return;
		}

		auto CountParameters = [](const UFunction* Function) -> int32
		{
			int32 Count = 0;
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (!ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					++Count;
				}
			}
			return Count;
		};
		auto HasStructParameter = [](const UFunction* Function, const UScriptStruct* ExpectedStruct) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				const FStructProperty* StructParam = CastField<FStructProperty>(*ParamIt);
				if (StructParam != nullptr && StructParam->Struct == ExpectedStruct)
				{
					return true;
				}
			}
			return false;
		};
		auto HasEventReplyReturn = [](const UFunction* Function) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				const FStructProperty* StructParam = CastField<FStructProperty>(*ParamIt);
				if (StructParam != nullptr
					&& StructParam->HasAnyPropertyFlags(CPF_ReturnParm)
					&& StructParam->Struct == FEventReply::StaticStruct())
				{
					return true;
				}
			}
			return false;
		};

		ASSERT_THAT(AreEqual(2, CountParameters(MouseDownFunction), TEXT("OnMouseButtonDown should expose geometry and pointer parameters")));
		ASSERT_THAT(AreEqual(2, CountParameters(MouseUpFunction), TEXT("OnMouseButtonUp should expose geometry and pointer parameters")));
		ASSERT_THAT(AreEqual(2, CountParameters(MouseMoveFunction), TEXT("OnMouseMove should expose geometry and pointer parameters")));
		ASSERT_THAT(AreEqual(2, CountParameters(MouseEnterFunction), TEXT("OnMouseEnter should expose geometry and pointer parameters")));
		ASSERT_THAT(AreEqual(1, CountParameters(MouseLeaveFunction), TEXT("OnMouseLeave should expose one pointer parameter")));
		ASSERT_THAT(AreEqual(2, CountParameters(KeyDownFunction), TEXT("OnKeyDown should expose geometry and key parameters")));
		ASSERT_THAT(AreEqual(2, CountParameters(KeyUpFunction), TEXT("OnKeyUp should expose geometry and key parameters")));

		ASSERT_THAT(IsTrue(HasStructParameter(MouseDownFunction, FGeometry::StaticStruct()), TEXT("OnMouseButtonDown should expose FGeometry")));
		ASSERT_THAT(IsTrue(HasStructParameter(MouseDownFunction, FPointerEvent::StaticStruct()), TEXT("OnMouseButtonDown should expose FPointerEvent")));
		ASSERT_THAT(IsTrue(HasStructParameter(MouseUpFunction, FPointerEvent::StaticStruct()), TEXT("OnMouseButtonUp should expose FPointerEvent")));
		ASSERT_THAT(IsTrue(HasStructParameter(MouseMoveFunction, FPointerEvent::StaticStruct()), TEXT("OnMouseMove should expose FPointerEvent")));
		ASSERT_THAT(IsTrue(HasStructParameter(MouseEnterFunction, FPointerEvent::StaticStruct()), TEXT("OnMouseEnter should expose FPointerEvent")));
		ASSERT_THAT(IsTrue(HasStructParameter(MouseLeaveFunction, FPointerEvent::StaticStruct()), TEXT("OnMouseLeave should expose FPointerEvent")));
		ASSERT_THAT(IsTrue(HasStructParameter(KeyDownFunction, FKeyEvent::StaticStruct()), TEXT("OnKeyDown should expose FKeyEvent")));
		ASSERT_THAT(IsTrue(HasStructParameter(KeyUpFunction, FKeyEvent::StaticStruct()), TEXT("OnKeyUp should expose FKeyEvent")));

		ASSERT_THAT(IsTrue(HasEventReplyReturn(MouseDownFunction), TEXT("OnMouseButtonDown should return FEventReply")));
		ASSERT_THAT(IsTrue(HasEventReplyReturn(MouseUpFunction), TEXT("OnMouseButtonUp should return FEventReply")));
		ASSERT_THAT(IsTrue(HasEventReplyReturn(MouseMoveFunction), TEXT("OnMouseMove should return FEventReply")));
		ASSERT_THAT(IsTrue(HasEventReplyReturn(KeyDownFunction), TEXT("OnKeyDown should return FEventReply")));
		ASSERT_THAT(IsTrue(HasEventReplyReturn(KeyUpFunction), TEXT("OnKeyUp should return FEventReply")));
        TestRunner->AddInfo(TEXT("Retained Widget input reflection: originalAssertions=34 scriptUnchanged=1 callbacks=7"));
    }
};
}
#endif
