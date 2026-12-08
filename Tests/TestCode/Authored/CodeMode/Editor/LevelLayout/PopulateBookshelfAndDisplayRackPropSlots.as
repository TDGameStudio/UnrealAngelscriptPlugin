/**
 * @version v1
 * @summary Populates multi-tier bookshelf and display rack actors with tightly packed book clusters and decorative shelf props.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * populate-bookshelf-and-display-rack-prop-slots
 */
/**
 * @begin populate-bookshelf-and-display-rack-prop-slots
 * @summary Iterates tagged BookshelfUnit actors, computes shelf tier elevations from bounds, and packs varied-height book rows and display ornaments without overflow.
 * @topic CodeMode
 */
TArray<AActor> Bookshelves;
GetAllActorsOfClassWithTag(FName("BookshelfUnit"), Bookshelves);


int32 ShelfTiersPerUnit = 4;
int32 UnitsPopulated = 0;
int32 BookClustersPlaced = 0;
int32 OrnamentsPlaced = 0;

for (int32 UIdx = 0; UIdx < Bookshelves.Num(); ++UIdx)
{
	AActor Unit = Bookshelves[UIdx];
	if (Unit == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Unit.GetActorBounds(true, Origin, Extent);
	if (Extent.X < 20.0 || Extent.Z < 40.0)
	{
		Origin = Unit.GetActorLocation();
		Extent = FVector(65.0, 20.0, 95.0);
	}

	FRotator UnitRot = Unit.GetActorRotation();
	float64 BaseZ = Origin.Z - Extent.Z + 18.0;
	float64 UsableHeight = FMath::Max(80.0, (Extent.Z * 2.0) - 36.0);
	float64 TierStepZ = UsableHeight / float64(ShelfTiersPerUnit);
	float64 UsableWidth = FMath::Max(40.0, (Extent.X * 2.0) - 16.0);

	for (int32 Tier = 0; Tier < ShelfTiersPerUnit; ++Tier)
	{
		float64 ShelfZ = BaseZ + (float64(Tier) * TierStepZ);
		float64 CursorX = -UsableWidth * 0.5;

		int32 SlotIdx = 0;
		while (CursorX + 18.0 < UsableWidth * 0.5)
		{
			int32 Hash = (UIdx * 37) + (Tier * 17) + (SlotIdx * 11);
			bool bPlaceOrnament = (Hash % 5 == 0);

			if (bPlaceOrnament)
			{
				float64 WidthCm = 16.0;
				float64 HeightCm = 18.0 + float64(Hash % 8);
				FVector LocalPos(CursorX + (WidthCm * 0.5), 0.0, (ShelfZ - Origin.Z) + (HeightCm * 0.5));
				FVector WorldPos = Origin + UnitRot.RotateVector(LocalPos);

				AStaticMeshActor Ornament = SpawnActor(AStaticMeshActor::StaticClass(), WorldPos, UnitRot);
				if (Ornament != nullptr)
				{
					Ornament.Modify();
					Ornament.Tags.Add(FName(FString::Format("Shelf_{}_T{}_Ornament_{}", UIdx, Tier, SlotIdx)));
					Ornament.Tags.Add(FName("SetDressing"));
					Ornament.Tags.Add(FName("ShelfProp"));
					Ornament.SetActorScale3D(FVector(WidthCm / 100.0, 0.14, HeightCm / 100.0));
					OrnamentsPlaced += 1;
				}
				CursorX += WidthCm + 6.0;
			}
			else
			{
				float64 ClusterWidthCm = 18.0 + float64((Hash % 3) * 8);
				float64 BookHeightCm = FMath::Min(TierStepZ - 6.0, 22.0 + float64(Hash % 10));
				float64 LeanRoll = (Hash % 7 == 0) ? 12.0 : 0.0;
				FVector LocalPos(CursorX + (ClusterWidthCm * 0.5), 0.0, (ShelfZ - Origin.Z) + (BookHeightCm * 0.5));
				FVector WorldPos = Origin + UnitRot.RotateVector(LocalPos);

				AStaticMeshActor BookRow = SpawnActor(AStaticMeshActor::StaticClass(), WorldPos, UnitRot + FRotator(0.0, 0.0, LeanRoll));
				if (BookRow != nullptr)
				{
					BookRow.Modify();
					BookRow.Tags.Add(FName(FString::Format("Shelf_{}_T{}_BookCluster_{}", UIdx, Tier, SlotIdx)));
					BookRow.Tags.Add(FName("SetDressing"));
					BookRow.Tags.Add(FName("ShelfProp"));
					BookRow.SetActorScale3D(FVector(ClusterWidthCm / 100.0, 0.22, BookHeightCm / 100.0));
					BookClustersPlaced += 1;
				}
				CursorX += ClusterWidthCm + 3.0;
			}
			SlotIdx += 1;
		}
	}

	UnitsPopulated += 1;
}

FJsonObject Report;
Report.SetNumberField("bookshelvesFound", Bookshelves.Num());
Report.SetNumberField("unitsPopulated", UnitsPopulated);
Report.SetNumberField("bookClustersPlaced", BookClustersPlaced);
Report.SetNumberField("ornamentsPlaced", OrnamentsPlaced);

UE_LOGFMT(LogAngelscript, Log, "Populated {} bookshelves with {} book clusters and {} decorative ornaments.", UnitsPopulated, BookClustersPlaced, OrnamentsPlaced);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
