#include "RuntimeWidgetListTestUtils.h"
#include "Blueprint/UserWidget.h"
#include "Components/ListView.h"
#include "Components/ListViewBase.h"
#include "Components/TileView.h"
#include "Components/TreeView.h"
#include "Engine/Texture2D.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetListTests
{
TEST_CLASS_WITH_FLAGS(WidgetList,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(AdvancedListViewSurfaces)
	{
		UListView* ListView = NewObject<UListView>(GetTransientPackage());
		UTileView* TileView = NewObject<UTileView>(GetTransientPackage());
		UTreeView* TreeView = NewObject<UTreeView>(GetTransientPackage());
		UObject* FirstItem = NewObject<UTexture2D>(GetTransientPackage());
		UObject* SecondItem = NewObject<UTexture2D>(GetTransientPackage());
		ASSERT_THAT(IsNotNull(ListView, TEXT("UListView fixture should be created")));
		ASSERT_THAT(IsNotNull(TileView, TEXT("UTileView fixture should be created")));
		ASSERT_THAT(IsNotNull(TreeView, TEXT("UTreeView fixture should be created")));
		ASSERT_THAT(IsNotNull(FirstItem, TEXT("First list item fixture should be created")));
		ASSERT_THAT(IsNotNull(SecondItem, TEXT("Second list item fixture should be created")));
		if (ListView == nullptr
			|| TileView == nullptr
			|| TreeView == nullptr
			|| FirstItem == nullptr
			|| SecondItem == nullptr)
		{
			return;
		}
		AngelscriptWidgetListTests::FScopedRootedObject ListRoot(ListView);
		AngelscriptWidgetListTests::FScopedRootedObject TileRoot(TileView);
		AngelscriptWidgetListTests::FScopedRootedObject TreeRoot(TreeView);
		AngelscriptWidgetListTests::FScopedRootedObject FirstItemRoot(FirstItem);
		AngelscriptWidgetListTests::FScopedRootedObject SecondItemRoot(SecondItem);

		TArray<UObject*> Items;
		Items.Add(FirstItem);
		Items.Add(SecondItem);
		ListView->SetListItems(Items);
		TileView->SetListItems(Items);
		TreeView->SetListItems(Items);
		TileView->SetEntryWidth(144.0f);
		TileView->SetEntryHeight(96.0f);

		ASSERT_THAT(AreEqual(2, ListView->GetNumItems(), TEXT("UListView.SetListItems should populate the item source")));
		ASSERT_THAT(AreEqual(2, TileView->GetNumItems(), TEXT("UTileView.SetListItems should populate the inherited item source")));
		ASSERT_THAT(AreEqual(2, TreeView->GetNumItems(), TEXT("UTreeView.SetListItems should populate root items")));
		ASSERT_THAT(IsTrue(ListView->GetItemAt(0) == FirstItem, TEXT("UListView should keep first item order")));
		ASSERT_THAT(IsTrue(TileView->GetItemAt(1) == SecondItem, TEXT("UTileView should keep second item order")));
		ASSERT_THAT(IsTrue(TreeView->GetItemAt(0) == FirstItem, TEXT("UTreeView should keep root item order")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(144.0f, TileView->GetEntryWidth()), TEXT("UTileView should keep script-relevant entry width state")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(96.0f, TileView->GetEntryHeight()), TEXT("UTileView should keep script-relevant entry height state")));

		UFunction* SetListItemsFunction = UListView::StaticClass()->FindFunctionByName(TEXT("BP_SetListItems"));
		UFunction* RegenerateAllEntriesFunction = UListViewBase::StaticClass()->FindFunctionByName(TEXT("RegenerateAllEntries"));
		UFunction* TileSetEntryWidthFunction = UTileView::StaticClass()->FindFunctionByName(TEXT("SetEntryWidth"));
		UFunction* TileSetEntryHeightFunction = UTileView::StaticClass()->FindFunctionByName(TEXT("SetEntryHeight"));
		UFunction* TreeSetItemExpansionFunction = UTreeView::StaticClass()->FindFunctionByName(TEXT("SetItemExpansion"));
		FMulticastInlineDelegateProperty* ItemClickedProperty = FindFProperty<FMulticastInlineDelegateProperty>(UListView::StaticClass(), TEXT("BP_OnItemClicked"));
		FDelegateProperty* OnGetChildrenProperty = FindFProperty<FDelegateProperty>(UTreeView::StaticClass(), TEXT("BP_OnGetItemChildren"));
		FClassProperty* EntryWidgetClassProperty = FindFProperty<FClassProperty>(UListViewBase::StaticClass(), TEXT("EntryWidgetClass"));
		ASSERT_THAT(IsNotNull(SetListItemsFunction, TEXT("UListView SetListItems Blueprint surface should remain reflected")));
		ASSERT_THAT(IsNotNull(RegenerateAllEntriesFunction, TEXT("UListViewBase.RegenerateAllEntries should remain reflected")));
		ASSERT_THAT(IsNotNull(TileSetEntryWidthFunction, TEXT("UTileView.SetEntryWidth should remain reflected")));
		ASSERT_THAT(IsNotNull(TileSetEntryHeightFunction, TEXT("UTileView.SetEntryHeight should remain reflected")));
		ASSERT_THAT(IsNotNull(TreeSetItemExpansionFunction, TEXT("UTreeView.SetItemExpansion should remain reflected")));
		ASSERT_THAT(IsNotNull(ItemClickedProperty, TEXT("UListView OnItemClicked event property should remain reflected")));
		ASSERT_THAT(IsNotNull(OnGetChildrenProperty, TEXT("UTreeView OnGetChildren event property should remain reflected")));
		ASSERT_THAT(IsNotNull(EntryWidgetClassProperty, TEXT("UListViewBase.EntryWidgetClass should remain reflected")));
		if (SetListItemsFunction == nullptr
			|| RegenerateAllEntriesFunction == nullptr
			|| TileSetEntryWidthFunction == nullptr
			|| TileSetEntryHeightFunction == nullptr
			|| TreeSetItemExpansionFunction == nullptr
			|| ItemClickedProperty == nullptr
			|| OnGetChildrenProperty == nullptr
			|| EntryWidgetClassProperty == nullptr)
		{
			return;
		}

		EntryWidgetClassProperty->SetObjectPropertyValue_InContainer(ListView, UUserWidget::StaticClass());
		EntryWidgetClassProperty->SetObjectPropertyValue_InContainer(TileView, UUserWidget::StaticClass());
		EntryWidgetClassProperty->SetObjectPropertyValue_InContainer(TreeView, UUserWidget::StaticClass());
		ASSERT_THAT(IsTrue(ListView->GetEntryWidgetClass() == UUserWidget::StaticClass(), TEXT("UListView EntryWidgetClass should accept a UUserWidget subclass")));
		ASSERT_THAT(IsTrue(TileView->GetEntryWidgetClass() == UUserWidget::StaticClass(), TEXT("UTileView EntryWidgetClass should accept a UUserWidget subclass")));
		ASSERT_THAT(IsTrue(TreeView->GetEntryWidgetClass() == UUserWidget::StaticClass(), TEXT("UTreeView EntryWidgetClass should accept a UUserWidget subclass")));
		ASSERT_THAT(IsTrue(EntryWidgetClassProperty->MetaClass != nullptr
			&& EntryWidgetClassProperty->MetaClass->IsChildOf(UUserWidget::StaticClass()),
			TEXT("EntryWidgetClass should be constrained to UUserWidget subclasses")));
		TestRunner->AddInfo(TEXT("Retained Widget list scenario: AdvancedListViewSurfaces assertions=25 reflectedChecks=8 classConstraint=1"));
	}

};
}
#endif
