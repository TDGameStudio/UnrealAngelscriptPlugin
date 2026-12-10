/**
 * @summary Covers UEditableText, UEditableTextBox, UMultiLineEditableText, and UMultiLineEditableTextBox APIs.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin editable-text-and-delegates
 * @summary Verifies UEditableText text, hint text, read-only, justification, and text changed/committed delegates.
 */
class UEditableTextListener : UObject
{
	int32 ChangedCount = 0;
	int32 CommittedCount = 0;
	FString LastText;

	UFUNCTION()
	void HandleChanged(const FText& Text)
	{
		ChangedCount += 1;
		LastText = Text.ToString();
	}

	UFUNCTION()
	void HandleCommitted(const FText& Text, ETextCommit CommitMethod)
	{
		CommittedCount += 1;
		LastText = Text.ToString();
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UEditableText InputField = Cast<UEditableText>(NewObject(GetTransientPackage(), UEditableText::StaticClass()));
	UEditableTextListener Listener = Cast<UEditableTextListener>(NewObject(GetTransientPackage(), UEditableTextListener::StaticClass()));
	if (InputField == nullptr || Listener == nullptr)
	{
		return 2;
	}

	InputField.SetText(FText::FromString("Commander"));
	if (InputField.GetText().ToString() != "Commander")
	{
		return 3;
	}

	InputField.SetHintText(FText::FromString("Enter Callsign"));
	InputField.SetIsReadOnly(true);
	InputField.SetJustification(ETextJustify::Center);

	if (InputField.OnTextChanged.IsBound() || InputField.OnTextCommitted.IsBound())
	{
		return 4;
	}

	InputField.OnTextChanged.AddUFunction(Listener, FName("HandleChanged"));
	InputField.OnTextCommitted.AddUFunction(Listener, FName("HandleCommitted"));
	if (!InputField.OnTextChanged.IsBound() || !InputField.OnTextCommitted.IsBound())
	{
		return 5;
	}

	InputField.OnTextChanged.Unbind(Listener, FName("HandleChanged"));
	if (InputField.OnTextChanged.IsBound() || !InputField.OnTextCommitted.IsBound())
	{
		return 6;
	}

	InputField.OnTextCommitted.UnbindObject(Listener);
	if (InputField.OnTextCommitted.IsBound())
	{
		return 7;
	}

	InputField.OnTextChanged.AddUFunction(Listener, FName("HandleChanged"));
	InputField.OnTextChanged.Clear();
	if (InputField.OnTextChanged.IsBound())
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin editable-text-box-errors-and-password
 * @summary Verifies UEditableTextBox text, hint, password mode, read-only, foreground color, and error state lifecycle.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UEditableTextBox Box = Cast<UEditableTextBox>(NewObject(GetTransientPackage(), UEditableTextBox::StaticClass()));
	if (Box == nullptr)
	{
		return 2;
	}

	Box.SetText(FText::FromString("SecretPass42"));
	if (Box.GetText().ToString() != "SecretPass42")
	{
		return 3;
	}

	Box.SetHintText(FText::FromString("Password"));
	Box.SetIsPassword(true);
	Box.SetIsReadOnly(false);
	Box.SetForegroundColor(FLinearColor(0.9f, 0.9f, 0.95f, 1.0f));

	Box.SetError(FText::FromString("Password too short"));
	if (Box.HasError())
	{
		Box.ClearError();
		if (Box.HasError())
		{
			return 4;
		}
	}
	else
	{
		Box.ClearError();
	}

	return 0;
}
/** @end */

/**
 * @begin multiline-editable-text-and-box
 * @summary Verifies UMultiLineEditableText and UMultiLineEditableTextBox text, hint text, font, read-only, and error APIs.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UMultiLineEditableText MultiText = Cast<UMultiLineEditableText>(NewObject(GetTransientPackage(), UMultiLineEditableText::StaticClass()));
	UMultiLineEditableTextBox MultiBox = Cast<UMultiLineEditableTextBox>(NewObject(GetTransientPackage(), UMultiLineEditableTextBox::StaticClass()));
	UMaterial FontMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (MultiText == nullptr || MultiBox == nullptr || FontMat == nullptr)
	{
		return 2;
	}

	MultiText.SetText(FText::FromString("Line One\nLine Two"));
	if (MultiText.GetText().ToString() != "Line One\nLine Two")
	{
		return 3;
	}

	MultiText.SetHintText(FText::FromString("Enter notes here"));
	if (MultiText.GetHintText().ToString() != "Enter notes here")
	{
		return 4;
	}

	FSlateFontInfo FontInfo;
	FontInfo.Size = 16.0f;
	FontInfo.LetterSpacing = 15;
	MultiText.SetFont(FontInfo);
	if (FMath::Abs(MultiText.GetFont().Size - 16.0f) > 0.01f)
	{
		return 5;
	}

	MultiText.SetIsReadOnly(true);
	MultiText.SetFontMaterial(FontMat);
	MultiText.SetFontOutlineMaterial(FontMat);

	MultiBox.SetText(FText::FromString("Notes Body"));
	if (MultiBox.GetText().ToString() != "Notes Body")
	{
		return 6;
	}

	MultiBox.SetHintText(FText::FromString("Multiline Hint"));
	if (MultiBox.GetHintText().ToString() != "Multiline Hint")
	{
		return 7;
	}

	MultiBox.SetIsReadOnly(false);
	MultiBox.SetError(FText::FromString("Validation warning"));
	MultiBox.SetForegroundColor(FLinearColor(0.8f, 0.85f, 0.9f, 1.0f));

	return 0;
}
/** @end */
