/**
 * @summary Covers UCheckBox state and delegate, UComboBoxString option management, and UComboBoxKey FName options.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin checkbox-state-and-delegate
 * @summary Verifies UCheckBox checked state transitions, ECheckBoxState updates, and OnCheckStateChanged delegate lifecycle.
 */
class UCheckBoxStateObserver : UObject
{
	int32 ToggleCount = 0;
	bool bLastChecked = false;

	UFUNCTION()
	void HandleCheckChanged(bool bIsChecked)
	{
		ToggleCount += 1;
		bLastChecked = bIsChecked;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UCheckBox ToggleBox = Cast<UCheckBox>(NewObject(GetTransientPackage(), UCheckBox::StaticClass()));
	UCheckBoxStateObserver Observer = Cast<UCheckBoxStateObserver>(NewObject(GetTransientPackage(), UCheckBoxStateObserver::StaticClass()));
	if (ToggleBox == nullptr || Observer == nullptr)
	{
		return 2;
	}

	ToggleBox.SetIsChecked(true);
	if (!ToggleBox.IsChecked())
	{
		return 3;
	}

	ToggleBox.SetCheckedState(ECheckBoxState::Unchecked);
	if (ToggleBox.IsChecked())
	{
		return 4;
	}

	ToggleBox.SetCheckedState(ECheckBoxState::Checked);
	if (!ToggleBox.IsChecked())
	{
		return 5;
	}

	ToggleBox.SetCheckedState(ECheckBoxState::Undetermined);
	if (ToggleBox.IsChecked())
	{
		return 6;
	}

	if (ToggleBox.OnCheckStateChanged.IsBound())
	{
		return 7;
	}

	ToggleBox.OnCheckStateChanged.AddUFunction(Observer, FName("HandleCheckChanged"));
	if (!ToggleBox.OnCheckStateChanged.IsBound())
	{
		return 8;
	}

	ToggleBox.OnCheckStateChanged.Unbind(Observer, FName("HandleCheckChanged"));
	if (ToggleBox.OnCheckStateChanged.IsBound())
	{
		return 9;
	}

	ToggleBox.OnCheckStateChanged.AddUFunction(Observer, FName("HandleCheckChanged"));
	ToggleBox.OnCheckStateChanged.UnbindObject(Observer);
	if (ToggleBox.OnCheckStateChanged.IsBound())
	{
		return 10;
	}

	ToggleBox.OnCheckStateChanged.AddUFunction(Observer, FName("HandleCheckChanged"));
	ToggleBox.OnCheckStateChanged.Clear();
	if (ToggleBox.OnCheckStateChanged.IsBound())
	{
		return 11;
	}

	return 0;
}
/** @end */

/**
 * @begin combobox-string-options-and-delegate
 * @summary Verifies UComboBoxString add, find, select, remove, count, and OnSelectionChanged delegate binding.
 */
class UComboStringObserver : UObject
{
	int32 ChangeCount = 0;
	FString LastSelection;

	UFUNCTION()
	void HandleSelectionChanged(FString SelectedItem, ESelectInfo SelectionType)
	{
		ChangeCount += 1;
		LastSelection = SelectedItem;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UComboBoxString QualityBox = Cast<UComboBoxString>(NewObject(GetTransientPackage(), UComboBoxString::StaticClass()));
	UComboStringObserver Observer = Cast<UComboStringObserver>(NewObject(GetTransientPackage(), UComboStringObserver::StaticClass()));
	if (QualityBox == nullptr || Observer == nullptr)
	{
		return 2;
	}

	QualityBox.AddOption("Low");
	QualityBox.AddOption("Medium");
	QualityBox.AddOption("High");
	QualityBox.AddOption("Epic");

	if (QualityBox.GetOptionCount() != 4)
	{
		return 3;
	}
	if (QualityBox.FindOptionIndex("High") != 2)
	{
		return 4;
	}
	if (QualityBox.FindOptionIndex("Missing") != -1)
	{
		return 5;
	}

	QualityBox.SetSelectedOption("High");
	if (QualityBox.GetSelectedOption() != "High")
	{
		return 6;
	}

	if (!QualityBox.RemoveOption("Medium"))
	{
		return 7;
	}
	if (QualityBox.GetOptionCount() != 3 || QualityBox.FindOptionIndex("Medium") != -1)
	{
		return 8;
	}

	if (QualityBox.OnSelectionChanged.IsBound())
	{
		return 9;
	}

	QualityBox.OnSelectionChanged.AddUFunction(Observer, FName("HandleSelectionChanged"));
	if (!QualityBox.OnSelectionChanged.IsBound())
	{
		return 10;
	}

	QualityBox.OnSelectionChanged.Unbind(Observer, FName("HandleSelectionChanged"));
	if (QualityBox.OnSelectionChanged.IsBound())
	{
		return 11;
	}

	QualityBox.OnSelectionChanged.AddUFunction(Observer, FName("HandleSelectionChanged"));
	QualityBox.OnSelectionChanged.UnbindObject(Observer);
	if (QualityBox.OnSelectionChanged.IsBound())
	{
		return 12;
	}

	QualityBox.OnSelectionChanged.AddUFunction(Observer, FName("HandleSelectionChanged"));
	QualityBox.OnSelectionChanged.Clear();
	if (QualityBox.OnSelectionChanged.IsBound())
	{
		return 13;
	}

	return 0;
}
/** @end */

/**
 * @begin combobox-key-options-and-selection
 * @summary Verifies UComboBoxKey FName option add, select, remove, clear selection, clear options, and IsOpen query.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UComboBoxKey KeyBox = Cast<UComboBoxKey>(NewObject(GetTransientPackage(), UComboBoxKey::StaticClass()));
	if (KeyBox == nullptr)
	{
		return 2;
	}

	KeyBox.AddOption(FName("WeaponPrimary"));
	KeyBox.AddOption(FName("WeaponSecondary"));
	KeyBox.AddOption(FName("Consumable"));

	KeyBox.SetSelectedOption(FName("WeaponSecondary"));
	if (KeyBox.GetSelectedOption() != FName("WeaponSecondary"))
	{
		return 3;
	}

	if (KeyBox.IsOpen())
	{
		return 4;
	}

	if (!KeyBox.RemoveOption(FName("Consumable")))
	{
		return 5;
	}
	if (KeyBox.RemoveOption(FName("NonExistentKey")))
	{
		return 6;
	}

	KeyBox.ClearSelection();
	KeyBox.SetSelectedOption(NAME_None);
	if (KeyBox.GetSelectedOption() != NAME_None)
	{
		return 7;
	}

	KeyBox.ClearOptions();
	if (KeyBox.RemoveOption(FName("WeaponPrimary")))
	{
		return 8;
	}

	return 0;
}
/** @end */
