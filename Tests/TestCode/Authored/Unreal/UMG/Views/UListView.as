/**
 * @summary Covers UListViewBase entry widget class and regeneration alongside UListView item list management APIs.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin listview-add-query-remove-and-clear
 * @summary Verifies UListView AddItem, GetNumItems, GetItemAt, RemoveItem, ClearListItems, and UListViewBase calls.
 */
class UListRowItem : UObject
{
	int32 ItemId = 0;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UListView ListView = Cast<UListView>(NewObject(GetTransientPackage(), UListView::StaticClass()));
	UListRowItem First = Cast<UListRowItem>(NewObject(GetTransientPackage(), UListRowItem::StaticClass()));
	UListRowItem Second = Cast<UListRowItem>(NewObject(GetTransientPackage(), UListRowItem::StaticClass()));
	UListRowItem Third = Cast<UListRowItem>(NewObject(GetTransientPackage(), UListRowItem::StaticClass()));
	if (ListView == nullptr || First == nullptr || Second == nullptr || Third == nullptr)
	{
		return 2;
	}

	First.ItemId = 10;
	Second.ItemId = 20;
	Third.ItemId = 30;

	if (ListView.GetNumItems() != 0)
	{
		return 3;
	}

	ListView.AddItem(First);
	ListView.AddItem(Second);
	ListView.AddItem(Third);

	if (ListView.GetNumItems() != 3)
	{
		return 4;
	}
	if (ListView.GetItemAt(0) != First || ListView.GetItemAt(1) != Second || ListView.GetItemAt(2) != Third)
	{
		return 5;
	}

	ListView.RemoveItem(Second);
	if (ListView.GetNumItems() != 2 || ListView.GetItemAt(1) != Third)
	{
		return 6;
	}

	ListView.RegenerateAllEntries();
	TSubclassOf<UUserWidget> EntryClass = ListView.GetEntryWidgetClass();
	if (EntryClass.Get() != nullptr && !EntryClass.Get().IsChildOf(UUserWidget::StaticClass()))
	{
		return 7;
	}

	ListView.ClearListItems();
	if (ListView.GetNumItems() != 0)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin listview-bulk-set-list-items
 * @summary Verifies UListView SetListItems replacing existing entries with a new transient UObject array.
 */
class UBatchListItem : UObject
{
	FString Label;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UListView ListView = Cast<UListView>(NewObject(GetTransientPackage(), UListView::StaticClass()));
	UBatchListItem Alpha = Cast<UBatchListItem>(NewObject(GetTransientPackage(), UBatchListItem::StaticClass()));
	UBatchListItem Beta = Cast<UBatchListItem>(NewObject(GetTransientPackage(), UBatchListItem::StaticClass()));
	UBatchListItem Gamma = Cast<UBatchListItem>(NewObject(GetTransientPackage(), UBatchListItem::StaticClass()));
	if (ListView == nullptr || Alpha == nullptr || Beta == nullptr || Gamma == nullptr)
	{
		return 2;
	}

	Alpha.Label = "Alpha";
	Beta.Label = "Beta";
	Gamma.Label = "Gamma";

	TArray<UObject> InitialBatch;
	InitialBatch.Add(Alpha);
	InitialBatch.Add(Beta);
	ListView.SetListItems(InitialBatch);

	if (ListView.GetNumItems() != 2 || ListView.GetItemAt(0) != Alpha || ListView.GetItemAt(1) != Beta)
	{
		return 3;
	}

	TArray<UObject> ReplacementBatch;
	ReplacementBatch.Add(Gamma);
	ListView.SetListItems(ReplacementBatch);

	if (ListView.GetNumItems() != 1 || ListView.GetItemAt(0) != Gamma)
	{
		return 4;
	}

	return 0;
}
/** @end */
