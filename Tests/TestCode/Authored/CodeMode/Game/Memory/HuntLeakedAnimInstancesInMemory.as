/**
 * @version v1
 * @summary Hunt leaked UAnimInstance objects in GUObjectArray whose owning skeletal mesh component is unregistered or absent.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * hunt-leaked-anim-instances-in-memory
 */
/**
 * @begin hunt-leaked-anim-instances-in-memory
 * @summary Scans GUObjectArray for live UAnimInstance objects, validates their owning USkeletalMeshComponent registration, and reports orphaned instances.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
TMap<FString, int32> OrphanedByAnimClass;
FJsonArray OrphanSamples;
int32 TotalAnimInstances = 0;
int32 OrphanedAnimInstances = 0;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	UAnimInstance AnimInst = Cast<UAnimInstance>(Obj);
	if (AnimInst == nullptr || AnimInst.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	TotalAnimInstances += 1;
	USkeletalMeshComponent SkelComp = AnimInst.GetSkelMeshComponent();
	bool bOrphaned = (SkelComp == nullptr) || (!SkelComp.IsRegistered());

	if (bOrphaned)
	{
		OrphanedAnimInstances += 1;
		FString AnimClassName = AnimInst.GetClass().GetName();
		if (OrphanedByAnimClass.Contains(AnimClassName))
		{
			OrphanedByAnimClass[AnimClassName] = OrphanedByAnimClass[AnimClassName] + 1;
		}
		else
		{
			OrphanedByAnimClass.Add(AnimClassName, 1);
		}

		if (OrphanSamples.Num() < 25)
		{
			FJsonObject Sample;
			Sample.SetStringField("animInstance", AnimInst.GetName());
			Sample.SetStringField("class", AnimClassName);
			Sample.SetBoolField("hasSkelMeshComp", SkelComp != nullptr);
			Sample.SetBoolField("isRooted", AnimInst.GetIsRooted());
			Sample.SetStringField("outer", AnimInst.GetOuter() != nullptr ? AnimInst.GetOuter().GetPathName() : "None");
			OrphanSamples.AddObject(Sample);
		}
	}
}

FJsonArray ClassSummary;
for (auto& __Pair : OrphanedByAnimClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	FJsonObject Row;
	Row.SetStringField("animClass", Key);
	Row.SetNumberField("orphanedCount", Value);
	ClassSummary.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("totalLiveAnimInstances", TotalAnimInstances);
Report.SetNumberField("orphanedAnimInstances", OrphanedAnimInstances);
Report.SetArrayField("orphanedByClass", ClassSummary);
Report.SetArrayField("samples", OrphanSamples);

if (OrphanedAnimInstances > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AnimInstance leak hunt found {} orphaned UAnimInstance objects out of {} live.", OrphanedAnimInstances, TotalAnimInstances);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AnimInstance leak hunt clean: all {} live UAnimInstances have registered skeletal mesh owners.", TotalAnimInstances);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
