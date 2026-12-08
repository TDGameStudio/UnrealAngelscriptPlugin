#include "RuntimeWidgetFontTestUtils.h"
#include "Components/TextBlock.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetFontTests
{
    static const TCHAR* FontFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
TEST_CLASS_WITH_FLAGS(WidgetFont, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(TextBlockSetFontAppliesSlateFontInfoFields)
	{
		FFontRuntime Engine;
        if (!Engine.LoadOriginalFixtureProgram(*TestRunner, FontFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetFontFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget font fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}

		AngelscriptWidgetFontTests::FScopedRootedObject WidgetRoot(Widget);

		UScriptStruct* SlateFontInfoStruct = FSlateFontInfo::StaticStruct();
		ASSERT_THAT(IsNotNull(SlateFontInfoStruct, TEXT("FSlateFontInfo should have reflected struct metadata")));
		if (SlateFontInfoStruct == nullptr)
		{
			return;
		}

		FProperty* SizeProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("Size"));
		FProperty* TypefaceProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("TypefaceFontName"));
		FProperty* LetterSpacingProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("LetterSpacing"));
		FProperty* SkewAmountProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("SkewAmount"));
		FProperty* ForceMonospacedProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("bForceMonospaced"));
		FProperty* MonospacedWidthProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("MonospacedWidth"));
		FProperty* MaterialIsStencilProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("bMaterialIsStencil"));
		FProperty* CompositeFontProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("CompositeFont"));
		FProperty* FontFallbackProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("FontFallback"));
		FProperty* FontObjectProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("FontObject"));
		FProperty* FontMaterialProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("FontMaterial"));
		FStructProperty* OutlineSettingsProperty = FindFProperty<FStructProperty>(SlateFontInfoStruct, TEXT("OutlineSettings"));
		ASSERT_THAT(IsNotNull(SizeProperty, TEXT("FSlateFontInfo.Size should be reflected")));
		ASSERT_THAT(IsNotNull(TypefaceProperty, TEXT("FSlateFontInfo.TypefaceFontName should be reflected")));
		ASSERT_THAT(IsNotNull(FontObjectProperty, TEXT("FSlateFontInfo.FontObject should be reflected")));
		ASSERT_THAT(IsNotNull(FontMaterialProperty, TEXT("FSlateFontInfo.FontMaterial should be reflected")));
		ASSERT_THAT(IsNotNull(OutlineSettingsProperty, TEXT("FSlateFontInfo.OutlineSettings should be reflected")));
		if (SizeProperty == nullptr
			|| TypefaceProperty == nullptr
			|| FontObjectProperty == nullptr
			|| FontMaterialProperty == nullptr
			|| OutlineSettingsProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(OutlineSettingsProperty != nullptr && OutlineSettingsProperty->Struct == FFontOutlineSettings::StaticStruct(), TEXT("FSlateFontInfo.OutlineSettings should be typed as FFontOutlineSettings")));
		ASSERT_THAT(IsTrue(SizeProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.Size should be script-readable and writable")));
		ASSERT_THAT(IsTrue(TypefaceProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.TypefaceFontName should be script-readable and writable")));
		ASSERT_THAT(IsTrue(FontObjectProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.FontObject should be script-readable and writable")));
		ASSERT_THAT(IsTrue(FontMaterialProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.FontMaterial should be script-readable and writable")));
		ASSERT_THAT(IsTrue(OutlineSettingsProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.OutlineSettings should be script-readable and writable")));
		ASSERT_THAT(IsTrue(LetterSpacingProperty == nullptr || LetterSpacingProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.LetterSpacing should be script-readable when reflected")));
		ASSERT_THAT(IsTrue(SkewAmountProperty == nullptr || SkewAmountProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.SkewAmount should be script-readable when reflected")));
		ASSERT_THAT(IsTrue(ForceMonospacedProperty == nullptr || ForceMonospacedProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.bForceMonospaced should be script-readable when reflected")));
		ASSERT_THAT(IsTrue(MonospacedWidthProperty == nullptr || MonospacedWidthProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.MonospacedWidth should be script-readable when reflected")));
		ASSERT_THAT(IsTrue(MaterialIsStencilProperty == nullptr || MaterialIsStencilProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FSlateFontInfo.bMaterialIsStencil should be script-readable when reflected")));
		ASSERT_THAT(IsNull(CompositeFontProperty, TEXT("FSlateFontInfo.CompositeFont is not a reflected script field")));
		ASSERT_THAT(IsNull(FontFallbackProperty, TEXT("FSlateFontInfo.FontFallback is not a reflected script field")));

		UScriptStruct* FontOutlineSettingsStruct = FFontOutlineSettings::StaticStruct();
		ASSERT_THAT(IsNotNull(FontOutlineSettingsStruct, TEXT("FFontOutlineSettings should have reflected struct metadata")));
		if (FontOutlineSettingsStruct == nullptr)
		{
			return;
		}
		FProperty* OutlineSizeProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("OutlineSize"));
		FProperty* MiteredCornersProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bMiteredCorners"));
		FProperty* SeparateFillAlphaProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bSeparateFillAlpha"));
		FProperty* ApplyOutlineToDropShadowsProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bApplyOutlineToDropShadows"));
		FProperty* OutlineMaterialProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("OutlineMaterial"));
		FStructProperty* OutlineColorProperty = FindFProperty<FStructProperty>(FontOutlineSettingsStruct, TEXT("OutlineColor"));
		ASSERT_THAT(IsNotNull(OutlineSizeProperty, TEXT("FFontOutlineSettings.OutlineSize should be reflected")));
		ASSERT_THAT(IsNotNull(OutlineMaterialProperty, TEXT("FFontOutlineSettings.OutlineMaterial should be reflected")));
		ASSERT_THAT(IsNotNull(OutlineColorProperty, TEXT("FFontOutlineSettings.OutlineColor should be reflected")));
		if (OutlineSizeProperty == nullptr
			|| OutlineMaterialProperty == nullptr
			|| OutlineColorProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(OutlineColorProperty != nullptr && OutlineColorProperty->Struct == TBaseStructure<FLinearColor>::Get(), TEXT("FFontOutlineSettings.OutlineColor should be typed as FLinearColor")));
		ASSERT_THAT(IsTrue(MiteredCornersProperty == nullptr || MiteredCornersProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FFontOutlineSettings.bMiteredCorners should be script-readable when reflected")));
		ASSERT_THAT(IsTrue(SeparateFillAlphaProperty == nullptr || SeparateFillAlphaProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FFontOutlineSettings.bSeparateFillAlpha should be script-readable when reflected")));
		ASSERT_THAT(IsTrue(ApplyOutlineToDropShadowsProperty == nullptr || ApplyOutlineToDropShadowsProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("FFontOutlineSettings.bApplyOutlineToDropShadows should be script-readable when reflected")));

		FString ScriptBody = TEXT(R"AS(
			int SetFontFromStruct()
			{
				UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("FontInfoProbe")));
				if (Text == nullptr)
				{
					return 0;
				}

				FSlateFontInfo Font;
				Font.Size = 31.0f;
				Font.TypefaceFontName = FName("Bold");
				__SET_OPTIONAL_FONT_FIELDS__
				Font.OutlineSettings.OutlineSize = 2;
				Font.OutlineSettings.OutlineColor = FLinearColor(0.2f, 0.4f, 0.6f, 0.8f);
				__SET_OPTIONAL_OUTLINE_FIELDS__

				if (Font.FontObject != nullptr || Font.FontMaterial != nullptr)
				{
					return 5;
				}
				if (Font.Size != 31.0f)
				{
					return 10;
				}
				if (Font.TypefaceFontName != FName("Bold"))
				{
					return 20;
				}
				__CHECK_OPTIONAL_FONT_FIELDS__
				if (Font.OutlineSettings.OutlineSize != 2
					|| Font.OutlineSettings.OutlineMaterial != nullptr)
				{
					return 45;
				}
				__CHECK_OPTIONAL_OUTLINE_FIELDS__
				if (Font.OutlineSettings.OutlineColor.R != 0.2f
					|| Font.OutlineSettings.OutlineColor.G != 0.4f
					|| Font.OutlineSettings.OutlineColor.B != 0.6f
					|| Font.OutlineSettings.OutlineColor.A != 0.8f)
				{
					return 46;
				}

				Font.Size += 1.0f;
				__MUTATE_OPTIONAL_FONT_FIELDS__
				Font.OutlineSettings.OutlineSize += 1;
				FSlateFontInfo CopiedFont = Font;
				Text.SetFont(CopiedFont);
				return 1;
			}
			)AS");
		AngelscriptWidgetFontTests::ReplaceToken(
			ScriptBody,
			TEXT("__SET_OPTIONAL_FONT_FIELDS__"),
			FString()
			+ (LetterSpacingProperty != nullptr ? TEXT("\n\t\t\t\tFont.LetterSpacing = 4;") : TEXT(""))
			+ (SkewAmountProperty != nullptr ? TEXT("\n\t\t\t\tFont.SkewAmount = 0.125f;") : TEXT(""))
			+ (ForceMonospacedProperty != nullptr ? TEXT("\n\t\t\t\tFont.bForceMonospaced = true;") : TEXT(""))
			+ (MaterialIsStencilProperty != nullptr ? TEXT("\n\t\t\t\tFont.bMaterialIsStencil = true;") : TEXT(""))
			+ (MonospacedWidthProperty != nullptr ? TEXT("\n\t\t\t\tFont.MonospacedWidth = 1.25f;") : TEXT("")));
		AngelscriptWidgetFontTests::ReplaceToken(
			ScriptBody,
			TEXT("__SET_OPTIONAL_OUTLINE_FIELDS__"),
			FString()
			+ (MiteredCornersProperty != nullptr ? TEXT("\n\t\t\t\tFont.OutlineSettings.bMiteredCorners = true;") : TEXT(""))
			+ (SeparateFillAlphaProperty != nullptr ? TEXT("\n\t\t\t\tFont.OutlineSettings.bSeparateFillAlpha = true;") : TEXT(""))
			+ (ApplyOutlineToDropShadowsProperty != nullptr ? TEXT("\n\t\t\t\tFont.OutlineSettings.bApplyOutlineToDropShadows = true;") : TEXT("")));
		AngelscriptWidgetFontTests::ReplaceToken(
			ScriptBody,
			TEXT("__CHECK_OPTIONAL_FONT_FIELDS__"),
			FString()
			+ (LetterSpacingProperty != nullptr ? TEXT("\n\t\t\t\tif (Font.LetterSpacing != 4)\n\t\t\t\t{\n\t\t\t\t\treturn 30;\n\t\t\t\t}") : TEXT(""))
			+ (SkewAmountProperty != nullptr ? TEXT("\n\t\t\t\tif (Font.SkewAmount != 0.125f)\n\t\t\t\t{\n\t\t\t\t\treturn 31;\n\t\t\t\t}") : TEXT(""))
			+ (ForceMonospacedProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.bForceMonospaced)\n\t\t\t\t{\n\t\t\t\t\treturn 35;\n\t\t\t\t}") : TEXT(""))
			+ (MaterialIsStencilProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.bMaterialIsStencil)\n\t\t\t\t{\n\t\t\t\t\treturn 36;\n\t\t\t\t}") : TEXT(""))
			+ (MonospacedWidthProperty != nullptr ? TEXT("\n\t\t\t\tif (Font.MonospacedWidth != 1.25f)\n\t\t\t\t{\n\t\t\t\t\treturn 37;\n\t\t\t\t}") : TEXT("")));
		AngelscriptWidgetFontTests::ReplaceToken(
			ScriptBody,
			TEXT("__CHECK_OPTIONAL_OUTLINE_FIELDS__"),
			FString()
			+ (MiteredCornersProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.OutlineSettings.bMiteredCorners)\n\t\t\t\t{\n\t\t\t\t\treturn 47;\n\t\t\t\t}") : TEXT(""))
			+ (SeparateFillAlphaProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.OutlineSettings.bSeparateFillAlpha)\n\t\t\t\t{\n\t\t\t\t\treturn 48;\n\t\t\t\t}") : TEXT(""))
			+ (ApplyOutlineToDropShadowsProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.OutlineSettings.bApplyOutlineToDropShadows)\n\t\t\t\t{\n\t\t\t\t\treturn 49;\n\t\t\t\t}") : TEXT("")));
		AngelscriptWidgetFontTests::ReplaceToken(
			ScriptBody,
			TEXT("__MUTATE_OPTIONAL_FONT_FIELDS__"),
			FString()
			+ (LetterSpacingProperty != nullptr ? TEXT("\n\t\t\t\tFont.LetterSpacing += 2;") : TEXT(""))
			+ (SkewAmountProperty != nullptr ? TEXT("\n\t\t\t\tFont.SkewAmount += 0.125f;") : TEXT(""))
			+ (MonospacedWidthProperty != nullptr ? TEXT("\n\t\t\t\tFont.MonospacedWidth += 0.25f;") : TEXT("")));
		FFontModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_SlateFontInfoSetFont"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("FSlateFontInfo SetFont script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FFontRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteAndExpectInt(
			*TestRunner,
			Engine,
			Module,
			TEXT("int SetFontFromStruct()"),
			TEXT("UTextBlock.SetFont should accept script-populated FSlateFontInfo"),
			1);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("FSlateFontInfo SetFont case should execute")));
		if (!bExecuted)
		{
			return;
		}

		UTextBlock* TextProbe = FindWidgetByName<UTextBlock>(*Widget, TEXT("FontInfoProbe"));
		ASSERT_THAT(IsNotNull(TextProbe, TEXT("FontInfoProbe should remain in the widget tree")));
		if (TextProbe == nullptr)
		{
			return;
		}

		const FSlateFontInfo& AppliedFont = TextProbe->GetFont();
		auto ReadIntProperty = [](const FProperty* Property, const void* Container, int64& OutValue) -> bool
		{
			const FNumericProperty* NumericProperty = CastField<FNumericProperty>(Property);
			if (NumericProperty == nullptr || !NumericProperty->IsInteger())
			{
				return false;
			}

			const void* ValuePtr = NumericProperty->ContainerPtrToValuePtr<void>(Container);
			OutValue = NumericProperty->GetSignedIntPropertyValue(ValuePtr);
			return true;
		};
		auto ReadFloatProperty = [](const FProperty* Property, const void* Container, double& OutValue) -> bool
		{
			const FNumericProperty* NumericProperty = CastField<FNumericProperty>(Property);
			if (NumericProperty == nullptr || !NumericProperty->IsFloatingPoint())
			{
				return false;
			}

			const void* ValuePtr = NumericProperty->ContainerPtrToValuePtr<void>(Container);
			OutValue = NumericProperty->GetFloatingPointPropertyValue(ValuePtr);
			return true;
		};
		auto ReadBoolProperty = [](const FProperty* Property, const void* Container, bool& bOutValue) -> bool
		{
			const FBoolProperty* BoolProperty = CastField<FBoolProperty>(Property);
			if (BoolProperty == nullptr)
			{
				return false;
			}

			bOutValue = BoolProperty->GetPropertyValue_InContainer(Container);
			return true;
		};

		ASSERT_THAT(IsNull(AppliedFont.FontObject.Get(), TEXT("SetFont should apply FSlateFontInfo.FontObject null state")));
		ASSERT_THAT(IsNull(AppliedFont.FontMaterial.Get(), TEXT("SetFont should apply FSlateFontInfo.FontMaterial null state")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(AppliedFont.Size, 32.0f), TEXT("SetFont should apply mutated FSlateFontInfo.Size to native font state")));
		ASSERT_THAT(AreEqual(FString(TEXT("Bold")), AppliedFont.TypefaceFontName.ToString(), TEXT("SetFont should apply FSlateFontInfo.TypefaceFontName to native font state")));
		if (LetterSpacingProperty != nullptr)
		{
			int64 LetterSpacing = 0;
			ASSERT_THAT(IsTrue(ReadIntProperty(LetterSpacingProperty, &AppliedFont, LetterSpacing), TEXT("FSlateFontInfo.LetterSpacing should read as an integer property")));
			ASSERT_THAT(AreEqual(6, static_cast<int32>(LetterSpacing), TEXT("SetFont should apply mutated FSlateFontInfo.LetterSpacing to native font state")));
		}
		if (SkewAmountProperty != nullptr)
		{
			double SkewAmount = 0.0;
			ASSERT_THAT(IsTrue(ReadFloatProperty(SkewAmountProperty, &AppliedFont, SkewAmount), TEXT("FSlateFontInfo.SkewAmount should read as a floating-point property")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SkewAmount, 0.25), TEXT("SetFont should apply mutated FSlateFontInfo.SkewAmount to native font state")));
		}
		if (ForceMonospacedProperty != nullptr)
		{
			bool bForceMonospaced = false;
			ASSERT_THAT(IsTrue(ReadBoolProperty(ForceMonospacedProperty, &AppliedFont, bForceMonospaced), TEXT("FSlateFontInfo.bForceMonospaced should read as a bool property")));
			ASSERT_THAT(IsTrue(bForceMonospaced, TEXT("SetFont should apply FSlateFontInfo.bForceMonospaced to native font state")));
		}
		if (MaterialIsStencilProperty != nullptr)
		{
			bool bMaterialIsStencil = false;
			ASSERT_THAT(IsTrue(ReadBoolProperty(MaterialIsStencilProperty, &AppliedFont, bMaterialIsStencil), TEXT("FSlateFontInfo.bMaterialIsStencil should read as a bool property")));
			ASSERT_THAT(IsTrue(bMaterialIsStencil, TEXT("SetFont should apply FSlateFontInfo.bMaterialIsStencil to native font state")));
		}
		if (MonospacedWidthProperty != nullptr)
		{
			double MonospacedWidth = 0.0;
			ASSERT_THAT(IsTrue(ReadFloatProperty(MonospacedWidthProperty, &AppliedFont, MonospacedWidth), TEXT("FSlateFontInfo.MonospacedWidth should read as a floating-point property")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(MonospacedWidth, 1.5), TEXT("SetFont should apply mutated FSlateFontInfo.MonospacedWidth to native font state")));
		}
		ASSERT_THAT(AreEqual(3, AppliedFont.OutlineSettings.OutlineSize, TEXT("SetFont should apply mutated FSlateFontInfo.OutlineSettings.OutlineSize to native font state")));
		if (MiteredCornersProperty != nullptr)
		{
			bool bMiteredCorners = false;
			ASSERT_THAT(IsTrue(ReadBoolProperty(MiteredCornersProperty, &AppliedFont.OutlineSettings, bMiteredCorners), TEXT("FFontOutlineSettings.bMiteredCorners should read as a bool property")));
			ASSERT_THAT(IsTrue(bMiteredCorners, TEXT("SetFont should apply FFontOutlineSettings.bMiteredCorners to native font state")));
		}
		if (SeparateFillAlphaProperty != nullptr)
		{
			bool bSeparateFillAlpha = false;
			ASSERT_THAT(IsTrue(ReadBoolProperty(SeparateFillAlphaProperty, &AppliedFont.OutlineSettings, bSeparateFillAlpha), TEXT("FFontOutlineSettings.bSeparateFillAlpha should read as a bool property")));
			ASSERT_THAT(IsTrue(bSeparateFillAlpha, TEXT("SetFont should apply FFontOutlineSettings.bSeparateFillAlpha to native font state")));
		}
		if (ApplyOutlineToDropShadowsProperty != nullptr)
		{
			bool bApplyOutlineToDropShadows = false;
			ASSERT_THAT(IsTrue(ReadBoolProperty(ApplyOutlineToDropShadowsProperty, &AppliedFont.OutlineSettings, bApplyOutlineToDropShadows), TEXT("FFontOutlineSettings.bApplyOutlineToDropShadows should read as a bool property")));
			ASSERT_THAT(IsTrue(bApplyOutlineToDropShadows, TEXT("SetFont should apply FFontOutlineSettings.bApplyOutlineToDropShadows to native font state")));
		}
		ASSERT_THAT(IsNull(AppliedFont.OutlineSettings.OutlineMaterial.Get(), TEXT("SetFont should apply FSlateFontInfo.OutlineSettings.OutlineMaterial null state")));
		ASSERT_THAT(IsTrue(AppliedFont.OutlineSettings.OutlineColor.Equals(FLinearColor(0.2f, 0.4f, 0.6f, 0.8f), KINDA_SMALL_NUMBER), TEXT("SetFont should apply FSlateFontInfo.OutlineSettings.OutlineColor to native font state")));
        TestRunner->AddInfo(FString::Printf(TEXT("Retained Widget font: originalAssertions=54 optionalMask=%u replacements=5 Result=1 nativeChecks=1"), FFontRuntime::OriginalOptionalMask()));
	}

};
}
#endif
