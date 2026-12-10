/**
 * @summary Covers UTileView entry dimensions and item storage alongside UTreeView item expansion controls.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin tileview-entry-dimensions-and-items
 * @summary Verifies UTileView SetEntryWidth, SetEntryHeight, GetEntryWidth, GetEntryHeight, and inherited list items.
 */
class UTileEntryData : UObject
{
	int32 TileCode = 0;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UTileView TileView = Cast<UTileView>(NewObject(GetTransientPackage(), UTileView::StaticClass()));
	UTileEntryData TileA = Cast<UTileEntryData>(NewObject(GetTransientPackage(), UTileEntryData::StaticClass()));
	UTileEntryData TileB = Cast<UTileEntryData>(NewObject(GetTransientPackage(), UTileEntryData::StaticClass()));
	if (TileView == nullptr || TileA == nullptr || TileB == nullptr)
	{
		return 2;
	}

	TileView.SetEntryWidth(144.0f);
	TileView.SetEntryHeight(96.0f);

	if (FMath::Abs(TileView.GetEntryWidth() - 144.0f) > 0.01f)
	{
		return 3;
	}
	if (FMath::Abs(TileView.GetEntryHeight() - 96.0f) > 0.01f)
	{
		return 4;
	}

	TileA.TileCode = 101;
	TileB.TileCode = 102;
	TileView.AddItem(TileA);
	TileView.AddItem(TileB);

	if (TileView.GetNumItems() != 2 || TileView.GetItemAt(0) != TileA || TileView.GetItemAt(1) != TileB)
	{
		return 5;
	}

	TileView.SetEntryWidth(180.0f);
	TileView.SetEntryHeight(120.0f);
	if (FMath::Abs(TileView.GetEntryWidth() - 180.0f) > 0.01f || FMath::Abs(TileView.GetEntryHeight() - 120.0f) > 0.01f)
	{
		return 6;
	}

	TileView.ClearListItems();
	if (TileView.GetNumItems() != 0)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin treeview-items-and-expansion
 * @summary Verifies UTreeView item population, SetItemExpansion toggle, and list cleanup.
 */
class UTreeNodeData : UObject
{
	FString NodeName;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UTreeView TreeView = Cast<UTreeView>(NewObject(GetTransientPackage(), UTreeView::StaticClass()));
	UTreeNodeData RootNode = Cast<UTreeNodeData>(NewObject(GetTransientPackage(), UTreeNodeData::StaticClass()));
	UTreeNodeData BranchNode = Cast<UTreeNodeData>(NewObject(GetTransientPackage(), UTreeNodeData::StaticClass()));
	if (TreeView == nullptr || RootNode == nullptr || BranchNode == nullptr)
	{
		return 2;
	}

	RootNode.NodeName = "Weapons";
	BranchNode.NodeName = "Armor";

	TreeView.AddItem(RootNode);
	TreeView.AddItem(BranchNode);
	if (TreeView.GetNumItems() != 2)
	{
		return 3;
	}

	TreeView.SetItemExpansion(RootNode, true);
	TreeView.SetItemExpansion(BranchNode, false);
	TreeView.SetItemExpansion(RootNode, false);

	if (TreeView.GetItemAt(0) != RootNode || TreeView.GetItemAt(1) != BranchNode)
	{
		return 4;
	}

	TreeView.RemoveItem(BranchNode);
	if (TreeView.GetNumItems() != 1)
	{
		return 5;
	}

	TreeView.ClearListItems();
	if (TreeView.GetNumItems() != 0)
	{
		return 6;
	}

	return 0;
}
/** @end */
