/**
 * @version v1
 * @summary Strips collision and overlap event overhead from all primitive components on tagged decorative props.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-disable-collision-on-decorative-props
 */
/**
 * @begin batch-disable-collision-on-decorative-props
 * @summary Iterates every UPrimitiveComponent on DecorativeProp actors, disabling collision queries and overlap generation with undo support.
 * @topic CodeMode
 */
TArray<AActor> DecorativeProps;
GetAllActorsOfClassWithTag(FName("DecorativeProp"), DecorativeProps);

int32 ModifiedActors = 0;
int32 StrippedComponents = 0;
int32 AlreadyNoCollision = 0;

for (int32 ActorIndex = 0; ActorIndex < DecorativeProps.Num(); ++ActorIndex)
{
	AActor Prop = DecorativeProps[ActorIndex];
	if (Prop == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Prop.GetComponentsByClass(Primitives);
	bool bActorChanged = false;

	for (int32 CompIndex = 0; CompIndex < Primitives.Num(); ++CompIndex)
	{
		UPrimitiveComponent Prim = Primitives[CompIndex];
		if (Prim == nullptr)
		{
			continue;
		}

		if (Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision && !Prim.GetGenerateOverlapEvents())
		{
			AlreadyNoCollision += 1;
			continue;
		}

		Prim.Modify();
		Prim.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Prim.SetGenerateOverlapEvents(false);
		StrippedComponents += 1;
		bActorChanged = true;
	}

	if (bActorChanged)
	{
		ModifiedActors += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("propCount", DecorativeProps.Num());
Report.SetNumberField("modifiedActors", ModifiedActors);
Report.SetNumberField("strippedComponents", StrippedComponents);
Report.SetNumberField("alreadyNoCollision", AlreadyNoCollision);

UE_LOGFMT(LogAngelscript, Log, "Disabled collision and overlap events on {} components across {} decorative props.", StrippedComponents, ModifiedActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
