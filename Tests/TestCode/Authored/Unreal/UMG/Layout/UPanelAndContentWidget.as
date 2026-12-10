/**
 * @summary Covers UPanelWidget child container operations, UContentWidget single-child hosting, and UWidgetSwitcher active indexing.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin panel-widget-child-lifecycle
 * @summary Verifies all seven UPanelWidget methods for adding, querying, indexing, removing, and clearing children.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UPanelWidget Panel = Cast<UVerticalBox>(NewObject(GetTransientPackage(), UVerticalBox::StaticClass()));
	UTextBlock First = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	UTextBlock Second = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	UTextBlock Third = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (Panel == nullptr || First == nullptr || Second == nullptr || Third == nullptr)
	{
		return 2;
	}

	if (Panel.HasAnyChildren() || Panel.GetChildrenCount() != 0)
	{
		return 3;
	}

	UPanelSlot SlotA = Panel.AddChild(First);
	UPanelSlot SlotB = Panel.AddChild(Second);
	UPanelSlot SlotC = Panel.AddChild(Third);
	if (SlotA == nullptr || SlotB == nullptr || SlotC == nullptr)
	{
		return 4;
	}

	if (!Panel.HasAnyChildren() || Panel.GetChildrenCount() != 3)
	{
		return 5;
	}
	if (Panel.GetChildAt(0) != First || Panel.GetChildAt(1) != Second || Panel.GetChildAt(2) != Third)
	{
		return 6;
	}

	if (!Panel.RemoveChildAt(1) || Panel.GetChildrenCount() != 2 || Panel.GetChildAt(1) != Third)
	{
		return 7;
	}

	if (!Panel.RemoveChild(First) || Panel.GetChildrenCount() != 1 || Panel.GetChildAt(0) != Third)
	{
		return 8;
	}

	Panel.ClearChildren();
	if (Panel.HasAnyChildren() || Panel.GetChildrenCount() != 0)
	{
		return 9;
	}

	return 0;
}
/** @end */

/**
 * @begin content-widget-set-and-replace
 * @summary Verifies UContentWidget SetContent and GetContent replacement behavior on a UBorder host.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UContentWidget Host = Cast<UBorder>(NewObject(GetTransientPackage(), UBorder::StaticClass()));
	UTextBlock InitialChild = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	UButton ReplacementChild = Cast<UButton>(NewObject(GetTransientPackage(), UButton::StaticClass()));
	if (Host == nullptr || InitialChild == nullptr || ReplacementChild == nullptr)
	{
		return 2;
	}

	if (Host.GetContent() != nullptr)
	{
		return 3;
	}

	UPanelSlot FirstSlot = Host.SetContent(InitialChild);
	if (FirstSlot == nullptr || Host.GetContent() != InitialChild)
	{
		return 4;
	}

	UPanelSlot SecondSlot = Host.SetContent(ReplacementChild);
	if (SecondSlot == nullptr || Host.GetContent() != ReplacementChild)
	{
		return 5;
	}
	if (InitialChild.GetParent() != nullptr || ReplacementChild.GetParent() != Host)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin widget-switcher-active-selection
 * @summary Verifies UWidgetSwitcher widget count, index-based activation, and widget-based activation.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UWidgetSwitcher Switcher = Cast<UWidgetSwitcher>(NewObject(GetTransientPackage(), UWidgetSwitcher::StaticClass()));
	UTextBlock PageZero = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	UTextBlock PageOne = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	UTextBlock PageTwo = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (Switcher == nullptr || PageZero == nullptr || PageOne == nullptr || PageTwo == nullptr)
	{
		return 2;
	}

	Switcher.AddChild(PageZero);
	Switcher.AddChild(PageOne);
	Switcher.AddChild(PageTwo);

	if (Switcher.GetNumWidgets() != 3)
	{
		return 3;
	}
	if (Switcher.GetWidgetAtIndex(1) != PageOne)
	{
		return 4;
	}

	Switcher.SetActiveWidgetIndex(2);
	if (Switcher.GetActiveWidgetIndex() != 2 || Switcher.GetActiveWidget() != PageTwo)
	{
		return 5;
	}

	Switcher.SetActiveWidget(PageOne);
	if (Switcher.GetActiveWidgetIndex() != 1 || Switcher.GetActiveWidget() != PageOne)
	{
		return 6;
	}

	return 0;
}
/** @end */
