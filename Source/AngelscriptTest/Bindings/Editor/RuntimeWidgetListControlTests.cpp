#include "CoreMinimal.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "RuntimeWidgetListTestUtils.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Components/ListView.h"
#include "Components/TileView.h"
#include "Components/TreeView.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Modules/ModuleManager.h"
#include "WidgetBlueprint.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STileView.h"
#include "Widgets/Views/STreeView.h"
#include "Layout/ArrangedChildren.h"
#include "UObject/UnrealType.h"
#include "UObject/Package.h"

namespace AngelscriptWidgetListTests
{
    static const TCHAR* ListSource=TEXT(R"AS(
int PopulateLists(UListView List, UTileView Tile, UTreeView Tree, UObject First, UObject Second, UClass ExpectedEntry)
{
    TArray<UObject> Items;
    Items.Add(First); Items.Add(Second);
    List.SetListItems(Items); Tile.SetListItems(Items); Tree.SetListItems(Items);
    Items.Empty();
    Tile.SetEntryWidth(144.0f); Tile.SetEntryHeight(96.0f);
    if (List.GetNumItems()!=2 || Tile.GetNumItems()!=2 || Tree.GetNumItems()!=2) return 11;
    if (List.GetItemAt(0)!=First || Tile.GetItemAt(1)!=Second || Tree.GetItemAt(0)!=First) return 12;
    if (Tile.GetEntryWidth()!=144.0f || Tile.GetEntryHeight()!=96.0f) return 13;
    if (List.GetEntryWidgetClass().Get()!=ExpectedEntry || Tile.GetEntryWidgetClass().Get()!=ExpectedEntry || Tree.GetEntryWidgetClass().Get()!=ExpectedEntry) return 14;
    return 1;
}
int RotateList(UListView View, UObject First, UObject Second)
{
    View.RemoveItem(First); View.AddItem(First);
    return View.GetNumItems()==2 && View.GetItemAt(0)==Second && View.GetItemAt(1)==First ? 1 : 0;
}
int MutateLists(UListView List, UTileView Tile, UTreeView Tree, UObject First, UObject Second)
{
    if(RotateList(List,First,Second)!=1 || RotateList(Tile,First,Second)!=1 || RotateList(Tree,First,Second)!=1) return 21;
    Tile.SetEntryWidth(208.0f); Tile.SetEntryHeight(112.0f);
    return Tile.GetEntryWidth()==208.0f && Tile.GetEntryHeight()==112.0f ? 1 : 22;
}
int RegenerateLists(UListView List, UTileView Tile, UTreeView Tree)
{
    List.RegenerateAllEntries(); Tile.RegenerateAllEntries(); Tree.RegenerateAllEntries();
    return List.GetNumItems()==2 && Tile.GetNumItems()==2 && Tree.GetNumItems()==2 ? 1 : 31;
}
int ExpandTree(UTreeView Tree, UObject Parent, bool Expand)
{
    Tree.SetItemExpansion(Parent,Expand); return 1;
}
int RemoveEverywhere(UListView List, UTileView Tile, UTreeView Tree, UObject Item)
{
    List.RemoveItem(Item); Tile.RemoveItem(Item); Tree.RemoveItem(Item);
    return List.GetNumItems()==1 && Tile.GetNumItems()==1 && Tree.GetNumItems()==1 ? 1 : 41;
}
int ClearEverywhere(UListView List, UTileView Tile, UTreeView Tree)
{
    List.ClearListItems(); Tile.ClearListItems(); Tree.ClearListItems();
    return List.GetNumItems()==0 && Tile.GetNumItems()==0 && Tree.GetNumItems()==0 ? 1 : 51;
}

)AS");

    struct FListWorld
    {
        UWorld* World=nullptr;
        FListWorld()
        {
            const FName Name(*(TEXT("WidgetListWorld_")+FGuid::NewGuid().ToString(EGuidFormats::Digits)));
            World=UWorld::CreateWorld(EWorldType::Game,false,Name,GetTransientPackage());
            if(World&&GEngine)GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
        }
        ~FListWorld()
        {
            if(World){World->DestroyWorld(false);if(GEngine)GEngine->DestroyWorldContext(World);}
        }
    };
    struct FChildren : TSharedFromThis<FChildren>
    {
        TWeakObjectPtr<UObject> Parent,Child;
        void Get(UObject* Item,TArray<UObject*>& Out)
        {
            if(Item==Parent.Get()&&Child.IsValid())Out.Add(Child.Get());
        }
    };
    struct FListFixture
    {
        FListWorld World;
        FListRuntime Program;
        TStrongObjectPtr<UListView> List;
        TStrongObjectPtr<UTileView> Tile;
        TStrongObjectPtr<UTreeView> Tree;
        TStrongObjectPtr<UObject> FirstRoot,SecondRoot,ChildRoot;
        TWeakObjectPtr<UObject> First,Second;
        TStrongObjectPtr<UWidgetBlueprint> EntryBlueprint;
        TStrongObjectPtr<UUserWidget> HostWidget;
        TStrongObjectPtr<UClass> EntryClass;
        TSharedPtr<FChildren> Children;
        TSharedPtr<SListView<UObject*>> ListSlate;
        TSharedPtr<STileView<UObject*>> TileSlate;
        TSharedPtr<STreeView<UObject*>> TreeSlate;
        ~FListFixture(){ReleaseSlate();}

        bool Initialize(FAutomationTestBase& Test,bool Live=false)
        {
            if(!Test.TestNotNull(TEXT("Actual list world"),World.World))return false;
            List.Reset(NewObject<UListView>(World.World,NAME_None,RF_Transient));
            Tile.Reset(NewObject<UTileView>(World.World,NAME_None,RF_Transient));
            Tree.Reset(NewObject<UTreeView>(World.World,NAME_None,RF_Transient));
            FirstRoot.Reset(NewObject<UTexture2D>(GetTransientPackage(),NAME_None,RF_Transient));
            SecondRoot.Reset(NewObject<UTexture2D>(GetTransientPackage(),NAME_None,RF_Transient));
            First=FirstRoot.Get();Second=SecondRoot.Get();
            if(!Test.TestTrue(TEXT("Native three-view fixtures and two independent items"),List&&Tile&&Tree&&First.IsValid()&&Second.IsValid()))return false;
            UClass* Class=UUserWidget::StaticClass();
            if(Live)
            {
                FModuleManager::LoadModuleChecked<IModuleInterface>(TEXT("UMGEditor"));
                UPackage* Package=CreatePackage(*(TEXT("/Temp/ASWidgetListEntry_")+Program.Id));
                Package->SetFlags(RF_Transient);
                EntryBlueprint.Reset(Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
                    UUserWidget::StaticClass(),Package,FName(TEXT("WBP_ListEntry")),BPTYPE_Normal,
                    UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass())));
                if(!Test.TestNotNull(TEXT("Actual entry Widget Blueprint"),EntryBlueprint.Get())
                    ||!Test.TestNotNull(TEXT("Actual entry WidgetTree"),EntryBlueprint->WidgetTree.Get()))return false;
                UTextBlock* EntryText=EntryBlueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),TEXT("EntryText"));
                EntryText->SetText(FText::FromString(TEXT("List entry")));
                EntryBlueprint->WidgetTree->RootWidget=EntryText;
                if(!Test.TestTrue(TEXT("Entry implements native list-item interface"),FBlueprintEditorUtils::ImplementNewInterface(
                    EntryBlueprint.Get(),UUserObjectListEntry::StaticClass()->GetClassPathName())))return false;
                EntryBlueprint->bIsNewlyCreated=false;
                FKismetEditorUtilities::CompileBlueprint(EntryBlueprint.Get());
                if(!Test.TestTrue(TEXT("Entry Blueprint compiles"),EntryBlueprint->Status==BS_UpToDate))return false;
                Class=EntryBlueprint->GeneratedClass;
                if(!Test.TestNotNull(TEXT("Entry Blueprint generated class"),Class)
                    ||!Test.TestTrue(TEXT("Generated entry implements UserObjectListEntry"),Class->ImplementsInterface(UUserObjectListEntry::StaticClass())))return false;
                HostWidget.Reset(CreateWidget<UUserWidget>(World.World,Class,FName(*(TEXT("ListHost_")+Program.Id))));
                if(!Test.TestNotNull(TEXT("Live list host UserWidget"),HostWidget.Get())
                    ||!Test.TestNotNull(TEXT("Live list host WidgetTree"),HostWidget->WidgetTree.Get()))return false;
                for(UListView* View:{List.Get(),static_cast<UListView*>(Tile.Get()),static_cast<UListView*>(Tree.Get())})
                {
                    if(!Test.TestTrue(TEXT("Live list belongs to actual host WidgetTree"),View->Rename(nullptr,HostWidget->WidgetTree.Get(),REN_DontCreateRedirectors|REN_DoNotDirty))
                        ||!Test.TestTrue(TEXT("Live list has exact parent UserWidget"),View->GetOuter()->GetOuter()==HostWidget.Get()))return false;
                }
                ChildRoot.Reset(NewObject<UTexture2D>(GetTransientPackage(),NAME_None,RF_Transient));
                Children=MakeShared<FChildren>();Children->Parent=First.Get();Children->Child=ChildRoot.Get();
                Tree->SetOnGetItemChildren(Children.ToSharedRef(),&FChildren::Get);
            }
            EntryClass.Reset(Class);
            FClassProperty* Property=FindFProperty<FClassProperty>(UListViewBase::StaticClass(),TEXT("EntryWidgetClass"));
            if(!Test.TestNotNull(TEXT("Native reflected entry class"),Property))return false;
            Property->SetObjectPropertyValue_InContainer(List.Get(),Class);
            Property->SetObjectPropertyValue_InContainer(Tile.Get(),Class);
            Property->SetObjectPropertyValue_InContainer(Tree.Get(),Class);
            FEnumProperty* Alignment=FindFProperty<FEnumProperty>(UTileView::StaticClass(),TEXT("TileAlignment"));
            if(!Test.TestNotNull(TEXT("Native Tile alignment fixture property"),Alignment))return false;
            Alignment->GetUnderlyingProperty()->SetIntPropertyValue(Alignment->ContainerPtrToValuePtr<void>(Tile.Get()),uint64(EListItemAlignment::LeftAligned));
            Tile->SetHorizontalEntrySpacing(0);Tile->SetVerticalEntrySpacing(0);
            return Program.Start(Test,ListSource)&&Populate(Test);
        }
        bool Populate(FAutomationTestBase& Test)
        {
            const TCHAR* Types[]={TEXT("UListView"),TEXT("UTileView"),TEXT("UTreeView"),TEXT("UObject"),TEXT("UObject"),TEXT("UClass")};
            UObject* Args[]={List.Get(),Tile.Get(),Tree.Get(),First.Get(),Second.Get(),EntryClass.Get()};
            return Call(Test,Program,TEXT("PopulateLists"),MakeArrayView(Types),MakeArrayView(Args),World.World);
        }
        bool Three(FAutomationTestBase& Test,const TCHAR* Method)
        {
            const TCHAR* Types[]={TEXT("UListView"),TEXT("UTileView"),TEXT("UTreeView")};
            UObject* Args[]={List.Get(),Tile.Get(),Tree.Get()};
            return Call(Test,Program,Method,MakeArrayView(Types),MakeArrayView(Args),World.World);
        }
        bool Mutate(FAutomationTestBase& Test)
        {
            const TCHAR* Types[]={TEXT("UListView"),TEXT("UTileView"),TEXT("UTreeView"),TEXT("UObject"),TEXT("UObject")};
            UObject* Args[]={List.Get(),Tile.Get(),Tree.Get(),First.Get(),Second.Get()};
            return Call(Test,Program,TEXT("MutateLists"),MakeArrayView(Types),MakeArrayView(Args),World.World);
        }
        bool Remove(FAutomationTestBase& Test,UObject* Item)
        {
            const TCHAR* Types[]={TEXT("UListView"),TEXT("UTileView"),TEXT("UTreeView"),TEXT("UObject")};
            UObject* Args[]={List.Get(),Tile.Get(),Tree.Get(),Item};
            return Call(Test,Program,TEXT("RemoveEverywhere"),MakeArrayView(Types),MakeArrayView(Args),World.World);
        }
        bool Expand(FAutomationTestBase& Test,bool Value)
        {
            const TCHAR* Types[]={TEXT("UTreeView"),TEXT("UObject"),TEXT("bool")};
            UObject* Args[]={Tree.Get(),First.Get()};
            return Call(Test,Program,TEXT("ExpandTree"),MakeArrayView(Types),MakeArrayView(Args),World.World,Value);
        }
        bool NativeData(FAutomationTestBase& Test,bool Rotated=false)
        {
            for(UListView* View:{List.Get(),static_cast<UListView*>(Tile.Get()),static_cast<UListView*>(Tree.Get())})
            {
                if(!Test.TestEqual(TEXT("Native list item count"),View->GetNumItems(),2)
                    ||!Test.TestTrue(TEXT("Native first item identity"),View->GetItemAt(0)==(Rotated?Second.Get():First.Get()))
                    ||!Test.TestTrue(TEXT("Native second item identity"),View->GetItemAt(1)==(Rotated?First.Get():Second.Get()))
                    ||!Test.TestTrue(TEXT("Native entry class identity"),View->GetEntryWidgetClass().Get()==EntryClass.Get()))return false;
            }
            return Test.TestTrue(TEXT("Native Tile width"),FMath::IsNearlyEqual(Tile->GetEntryWidth(),Rotated?208.f:144.f))
                &&Test.TestTrue(TEXT("Native Tile height"),FMath::IsNearlyEqual(Tile->GetEntryHeight(),Rotated?112.f:96.f));
        }
        bool TakeSlate(FAutomationTestBase& Test)
        {
            const TSharedRef<SWidget> L=List->TakeWidget(),T=Tile->TakeWidget(),R=Tree->TakeWidget();
            if(!Test.TestEqual(TEXT("Native List Slate type"),L->GetTypeAsString(),FString(TEXT("ListViewT<ItemType>")))
                ||!Test.TestEqual(TEXT("Native Tile Slate type"),T->GetTypeAsString(),FString(TEXT("TileViewT<ItemType>")))
                ||!Test.TestEqual(TEXT("Native Tree Slate type"),R->GetTypeAsString(),FString(TEXT("TreeViewT<ItemType>"))))return false;
            ListSlate=StaticCastSharedRef<SListView<UObject*>>(L);TileSlate=StaticCastSharedRef<STileView<UObject*>>(T);TreeSlate=StaticCastSharedRef<STreeView<UObject*>>(R);
            TickSlate();return true;
        }
        void TickSlate()
        {
            const FGeometry Geometry=FGeometry::MakeRoot(FVector2D(640,480),FSlateLayoutTransform());
            for(int32 Pass=0;Pass<2;++Pass)
            {
                for(const TSharedPtr<STableViewBase>& View:{StaticCastSharedPtr<STableViewBase>(ListSlate),StaticCastSharedPtr<STableViewBase>(TileSlate),StaticCastSharedPtr<STableViewBase>(TreeSlate)})
                {
                    View->SlatePrepass();View->Tick(Geometry,FPlatformTime::Seconds(),1.f/60.f);
                }
            }
        }
        static TOptional<FGeometry> FindArrangedGeometry(const TSharedRef<SWidget>& Widget,const FGeometry& Geometry,const SWidget* Target,int32 Depth=0)
        {
            if(Widget.operator->()==Target)return Geometry;
            if(Depth>=64)return {};
            FArrangedChildren Arranged(EVisibility::Visible);
            Widget->ArrangeChildren(Geometry,Arranged);
            for(int32 I=0;I<Arranged.Num();++I)
            {
                const auto Found=FindArrangedGeometry(Arranged[I].Widget,Arranged[I].Geometry,Target,Depth+1);
                if(Found.IsSet())return Found;
            }
            return {};
        }
        bool TileGeometry(FAutomationTestBase& Test,bool Rotated)
        {
            const TSharedPtr<ITableRow> Row=TileSlate->WidgetFromItem(First.Get());
            if(!Test.TestTrue(TEXT("Actual Tile row exists for item"),Row.IsValid()))return false;
            TileSlate->SlatePrepass();
            const auto Found=FindArrangedGeometry(TileSlate.ToSharedRef(),FGeometry::MakeRoot(FVector2D(640,480),FSlateLayoutTransform()),Row->AsWidget().operator->());
            if(!Test.TestTrue(TEXT("Actual Tile row is publicly arranged"),Found.IsSet()))return false;
            const FVector2D Size=Found.GetValue().GetLocalSize();
            return Test.TestTrue(TEXT("Actual Slate Tile row layout width"),FMath::IsNearlyEqual(Size.X,Rotated?208.0:144.0))
                &&Test.TestTrue(TEXT("Actual Slate Tile row layout height"),FMath::IsNearlyEqual(Size.Y,Rotated?112.0:96.0));
        }
        bool SlateRows(FAutomationTestBase& Test,bool Rotated=false,bool Expanded=false)
        {
            for(UListView* View:{List.Get(),static_cast<UListView*>(Tile.Get()),static_cast<UListView*>(Tree.Get())})
            {
                const int32 Expected=View==Tree.Get()&&Expanded?3:2;
                const TArray<UUserWidget*>& Entries=View->GetDisplayedEntryWidgets();
                if(!Test.TestEqual(TEXT("Actual displayed entry count"),Entries.Num(),Expected))return false;
                TSet<UObject*> Observed;
                for(UUserWidget* Entry:Entries)
                {
                    if(!Test.TestNotNull(TEXT("Actual entry widget"),Entry)
                        ||!Test.TestTrue(TEXT("Actual entry uses configured Blueprint"),Entry->GetClass()==EntryClass.Get())
                        ||!Test.TestTrue(TEXT("Actual entry has live Slate"),Entry->GetCachedWidget().IsValid()))return false;
                    Observed.Add(View->GetListObjectFromEntry(*Entry));
                }
                if(!Test.TestTrue(TEXT("Actual rows represent both native source items"),Observed.Contains(First.Get())&&Observed.Contains(Second.Get())))return false;
                if(Expanded&&View==Tree.Get()&&!Test.TestTrue(TEXT("Expanded Tree generates actual child row"),Observed.Contains(ChildRoot.Get())))return false;
            }
            const auto Items=ListSlate->GetItems(),Tiles=TileSlate->GetItems();
            return Test.TestEqual(TEXT("Slate List source count"),Items.Num(),2)
                &&Test.TestEqual(TEXT("Slate Tile source count"),Tiles.Num(),2)
                &&Test.TestTrue(TEXT("Slate List source identity/order"),Items[0]==(Rotated?Second.Get():First.Get())&&Items[1]==(Rotated?First.Get():Second.Get()))
                &&Test.TestTrue(TEXT("Slate Tile source identity/order"),Tiles[0]==Items[0]&&Tiles[1]==Items[1])
                &&TileGeometry(Test,Rotated);
        }
        void ReleaseSlate()
        {
            if(List)List->ReleaseSlateResources(true);if(Tile)Tile->ReleaseSlateResources(true);if(Tree)Tree->ReleaseSlateResources(true);
            ListSlate.Reset();TileSlate.Reset();TreeSlate.Reset();
        }
    };

TEST_CLASS_WITH_FLAGS(WidgetListControls,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(ScriptPopulationCopiesItemsAcrossListTileAndTree)
    {
        FListFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.NativeData(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.Mutate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.NativeData(*TestRunner,true)));
        ASSERT_THAT(IsTrue(Fixture.Three(*TestRunner,TEXT("RegenerateLists"))));
        ASSERT_THAT(IsTrue(Fixture.NativeData(*TestRunner,true)));
        TestRunner->AddInfo(TEXT("Widget list data: types=3 nativeCountsOrder=1 inputArrayIndependent=1 tileSizes=2 classGetterContract=1"));
    }
    TEST_METHOD(LiveSlateRowsTileSizeAndTreeExpansionFollowScriptAcrossRebuild)
    {
        FListFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize(*TestRunner,true)));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.SlateRows(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.Mutate(*TestRunner)));
        Fixture.TickSlate();
        ASSERT_THAT(IsTrue(Fixture.SlateRows(*TestRunner,true)));
        ASSERT_THAT(IsTrue(Fixture.Expand(*TestRunner,true)));
        Fixture.TickSlate();
        ASSERT_THAT(IsTrue(Fixture.TreeSlate->IsItemExpanded(Fixture.First.Get())));
        ASSERT_THAT(IsTrue(Fixture.SlateRows(*TestRunner,true,true)));
        ASSERT_THAT(IsTrue(Fixture.Expand(*TestRunner,false)));
        Fixture.TickSlate();
        ASSERT_THAT(IsFalse(Fixture.TreeSlate->IsItemExpanded(Fixture.First.Get())));
        ASSERT_THAT(IsTrue(Fixture.SlateRows(*TestRunner,true)));
        TSet<UUserWidget*> Before;
        for(UUserWidget* Entry:Fixture.List->GetDisplayedEntryWidgets())Before.Add(Entry);
        ASSERT_THAT(IsTrue(Fixture.Three(*TestRunner,TEXT("RegenerateLists"))));
        Fixture.TickSlate();
        ASSERT_THAT(IsTrue(Fixture.SlateRows(*TestRunner,true)));
        for(UUserWidget* Entry:Fixture.List->GetDisplayedEntryWidgets()){ASSERT_THAT(IsTrue(Before.Contains(Entry)));}
        TWeakPtr<SWidget> OldList=Fixture.ListSlate,OldTile=Fixture.TileSlate,OldTree=Fixture.TreeSlate;
        Fixture.ReleaseSlate();
        ASSERT_THAT(IsFalse(OldList.IsValid()||OldTile.IsValid()||OldTree.IsValid()));
        ASSERT_THAT(IsTrue(Fixture.TakeSlate(*TestRunner)));
        ASSERT_THAT(IsTrue(Fixture.NativeData(*TestRunner,true)));
        ASSERT_THAT(IsTrue(Fixture.SlateRows(*TestRunner,true)));
        TestRunner->AddInfo(TEXT("Widget list Slate: blueprintEntryInterface=1 realRowsAndItems=1 tileDimensionsLive=1 treeExpandChildCollapse=1 regenerateRetainsEntryObjects=1 threeViewsReleasedRebuilt=1"));
    }
    TEST_METHOD(NativeListSourcesOwnItemsAcrossGcAndRuntimeRetirement)
    {
        FListFixture Retired,Survivor;
        ASSERT_THAT(IsTrue(Retired.Initialize(*TestRunner)));
        ASSERT_THAT(IsTrue(Survivor.Initialize(*TestRunner)));
        Retired.FirstRoot.Reset();Retired.SecondRoot.Reset();Survivor.FirstRoot.Reset();Survivor.SecondRoot.Reset();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(Retired.First.IsValid()&&Retired.Second.IsValid()&&Survivor.First.IsValid()&&Survivor.Second.IsValid()));
        ASSERT_THAT(IsTrue(Retired.NativeData(*TestRunner)));
        ASSERT_THAT(IsTrue(Survivor.NativeData(*TestRunner)));
        Retired.Program.Runtime.Stop();
        ASSERT_THAT(IsNull(Retired.Program.Runtime.GetScriptEngine()));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(Retired.First.IsValid()&&Retired.Second.IsValid()&&Survivor.First.IsValid()&&Survivor.Second.IsValid()));
        ASSERT_THAT(IsTrue(Survivor.Remove(*TestRunner,Survivor.First.Get())));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(Survivor.First.IsValid()));
        ASSERT_THAT(IsTrue(Survivor.Second.IsValid()));
        ASSERT_THAT(IsTrue(Survivor.Three(*TestRunner,TEXT("ClearEverywhere"))));
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(Survivor.Second.IsValid()));
        Retired.List->ClearListItems();Retired.Tile->ClearListItems();Retired.Tree->ClearListItems();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(Retired.First.IsValid()||Retired.Second.IsValid()));
        TestRunner->AddInfo(TEXT("Widget list ownership: runtimes=2 views=6 viewRootsOnly=1 fourItemRootsRemoved=1 noWidgetTreeRetention=1 gcBeforeAfterRetirement=1 scriptRemoveClearCollects2=1 retiredNativeClearCollects2=1"));
    }
};
}
#endif
