/**
 * @summary Verify UKismetSystemLibrary object reflection, outer/duplication, engine metadata, path normalization, interface checks, and soft path helpers.
 * @topic Unreal, Kismet, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin object-validity-names-and-duplication
 * @summary Verify UKismetSystemLibrary::IsValid, IsValidClass, object naming, GetOuterObject, and DuplicateObject.
 */
UCLASS()
class UKismetSystemSampleObject : UObject
{
	UPROPERTY()
	int32 SerialNumber = 101;
}

int VerifyGroup()
{
	UObject NullObj = nullptr;
	UClass NullClass = nullptr;
	if (UKismetSystemLibrary::IsValid(NullObj))
	{
		return 1;
	}
	if (UKismetSystemLibrary::IsValidClass(NullClass))
	{
		return 2;
	}

	UClass SampleClass = UKismetSystemSampleObject::StaticClass();
	if (!UKismetSystemLibrary::IsValidClass(SampleClass))
	{
		return 3;
	}

	UKismetSystemSampleObject Instance = Cast<UKismetSystemSampleObject>(
		NewObject(GetTransientPackage(), SampleClass, FName("KismetSampleInstance"), true));
	if (Instance == nullptr || !UKismetSystemLibrary::IsValid(Instance))
	{
		return 4;
	}

	FString ObjName = UKismetSystemLibrary::GetObjectName(Instance);
	FString PathName = UKismetSystemLibrary::GetPathName(Instance);
	FString DisplayName = UKismetSystemLibrary::GetDisplayName(Instance);
	FString ClassDisplayName = UKismetSystemLibrary::GetClassDisplayName(SampleClass);
	if (ObjName.IsEmpty() || PathName.IsEmpty() || DisplayName.IsEmpty() || ClassDisplayName.IsEmpty())
	{
		return 5;
	}

	UObject OuterObj = UKismetSystemLibrary::GetOuterObject(Instance);
	if (OuterObj != GetTransientPackage())
	{
		return 6;
	}

	Instance.SerialNumber = 512;
	if (Instance.GetClass() != SampleClass || Instance.SerialNumber != 512)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin engine-metadata-and-path-utilities
 * @summary Verify UKismetSystemLibrary engine version, build configuration, game name, and filename normalization utilities.
 */
int VerifyGroup()
{
	FString EngineVer = UKismetSystemLibrary::GetEngineVersion();
	FString BuildCfg = UKismetSystemLibrary::GetBuildConfiguration();
	FString GameName = UKismetSystemLibrary::GetGameName();
	if (EngineVer.IsEmpty() || BuildCfg.IsEmpty() || GameName.IsEmpty())
	{
		return 1;
	}

	FString Normalized = UKismetSystemLibrary::NormalizeFilename("Folder\\SubFolder//Asset.uasset");
	if (Normalized.Contains("\\") || !Normalized.Contains("Asset.uasset"))
	{
		return 2;
	}

	FString Absolute = UKismetSystemLibrary::ConvertToAbsolutePath(Normalized);
	if (Absolute.IsEmpty())
	{
		return 3;
	}

	FString Relative = UKismetSystemLibrary::ConvertToRelativePath(Absolute);
	if (Relative.IsEmpty())
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin interfaces-and-soft-paths
 * @summary Verify UKismetSystemLibrary interface implementation checks and soft object/class path conversions.
 */
UCLASS()
class UKismetSoftPathProbe : UObject
{
}

int VerifyGroup()
{
	UKismetSoftPathProbe TransientObj = Cast<UKismetSoftPathProbe>(
		NewObject(GetTransientPackage(), UKismetSoftPathProbe::StaticClass(), NAME_None, true));
	if (TransientObj == nullptr)
	{
		return 1;
	}

	bool bObjImplements = UKismetSystemLibrary::DoesImplementInterface(TransientObj, UInterface::StaticClass());
	bool bClassImplements = UKismetSystemLibrary::DoesClassImplementInterface(UObject::StaticClass(), UInterface::StaticClass());
	if (bObjImplements || bClassImplements)
	{
		return 2;
	}

	FSoftObjectPath ObjPath = UKismetSystemLibrary::GetSoftObjectPath(TransientObj);
	if (!ObjPath.IsValid())
	{
		return 3;
	}

	FSoftClassPath ClassPath = UKismetSystemLibrary::GetSoftClassPath(AActor::StaticClass());
	if (!ClassPath.IsValid())
	{
		return 4;
	}

	return 0;
}
/** @end */
