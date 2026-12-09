/**
 * @summary TSoftObjectPtr construction, assignment, state predicates, and path inspection tests.
 * @topic Containers, TSoftObjectPtr, GameHost, Positive, UObject, BasicAndAccess
 */

/**
 * @begin ConstructionAndAssign
 * @summary TSoftObjectPtr default, path/object/copy construction, copy assignment, and Reset.
 */
bool DefaultPendingOrNull()
{
	TSoftObjectPtr<UObject> Soft;
	return Soft.IsNull() && !Soft.IsPending() && !Soft.IsValid() && Soft.Get() == nullptr;
}

bool PathObjectCopyConstructors()
{
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	FSoftObjectPath Path = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	TSoftObjectPtr<UObject> FromPath(Path);
	TSoftObjectPtr<UObject> FromObject(LiveCdo);
	TSoftObjectPtr<UObject> Copied(FromObject);
	TSoftClassPtr<AActor> FromClass(AActor::StaticClass());
	return FromPath.Get() == LiveCdo
		&& FromPath.ToSoftObjectPath() == Path
		&& FromObject.Get() == LiveCdo
		&& Copied.Get() == LiveCdo
		&& Copied == FromObject
		&& FromClass.Get().Get() == AActor::StaticClass();
}

bool CopyAssign()
{
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	TSoftObjectPtr<UObject> Source = LiveCdo;
	TSoftObjectPtr<UObject> Dest;
	Dest = Source;
	return Dest.Get() == LiveCdo && Dest == Source && Dest.IsValid();
}

bool AssignCopyIndependent()
{
	FSoftObjectPath Path("/Game/AngelscriptTest/PackageA.AssetA");
	TSoftObjectPtr<UObject> Source;
	Source = Path;

	TSoftObjectPtr<UObject> Dest;
	Dest = Source;
	if (Dest != Source)
	{
		return false;
	}

	Source.Reset();
	return Dest.ToSoftObjectPath() == Path && Source.IsNull();
}

bool ResetClearsPath()
{
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	ObjectRef.Reset();
	bool bObjectReset = ObjectRef.IsNull() && ObjectRef.ToString().IsEmpty();
	ObjectRef.Reset();

	TSoftClassPtr<AActor> ClassRef = AActor::StaticClass();
	ClassRef.Reset();
	return bObjectReset && ObjectRef.IsNull() && ClassRef.IsNull() && ClassRef.ToString().IsEmpty();
}

bool TSoftClassPtrAActorNull()
{
	TSoftClassPtr<AActor> ClassRef;
	return ClassRef.IsNull() && !ClassRef.Get().IsValid();
}

bool Verify_ConstructionAndAssign()
{
	if (!DefaultPendingOrNull()) return false;
	if (!PathObjectCopyConstructors()) return false;
	if (!CopyAssign()) return false;
	if (!AssignCopyIndependent()) return false;
	if (!ResetClearsPath()) return false;
	if (!TSoftClassPtrAActorNull()) return false;
	return true;
}
/** @end */

/**
 * @begin PathAndState
 * @summary TSoftObjectPtr IsNull/IsPending/IsValid/Get, equality, and path component access.
 */
bool IsNullWhenUnset()
{
	TSoftObjectPtr<UObject> Empty;
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	TSoftObjectPtr<UObject> Missing(FSoftObjectPath("/Game/DoesNotExist.DoesNotExist"));
	return Empty.IsNull() && !ObjectRef.IsNull() && !Missing.IsNull();
}

bool IsPendingWhenUnloaded()
{
	TSoftObjectPtr<UObject> Empty;
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	TSoftObjectPtr<UObject> Missing(FSoftObjectPath("/Game/DoesNotExist.DoesNotExist"));
	return !Empty.IsPending() && !ObjectRef.IsPending() && Missing.IsPending();
}

bool IsValidWhenResolved()
{
	TSoftObjectPtr<UObject> Empty;
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	TSoftObjectPtr<UObject> Missing(FSoftObjectPath("/Game/DoesNotExist.DoesNotExist"));
	return !Empty.IsValid() && ObjectRef.IsValid() && !Missing.IsValid();
}

bool GetReturnsResolvedObject()
{
	TSoftObjectPtr<UObject> Empty;
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	TSoftObjectPtr<UObject> Missing(FSoftObjectPath("/Game/DoesNotExist.DoesNotExist"));
	return Empty.Get() == nullptr && ObjectRef.Get() == LiveCdo && Missing.Get() == nullptr;
}

bool EqualityComparesPath()
{
	FSoftObjectPath Path("/Game/AngelscriptTest/PackageA.AssetA");
	TSoftObjectPtr<UObject> First;
	TSoftObjectPtr<UObject> Second;
	First = Path;
	Second = Path;
	TSoftObjectPtr<UObject> Other;
	Other = FSoftObjectPath("/Game/AngelscriptTest/PackageB.AssetB");
	TSoftObjectPtr<UObject> Empty;
	return First == Second && !(First == Other) && !(First == Empty);
}

bool GetAssetNameFromPath()
{
	TSoftObjectPtr<UObject> Empty;
	TSoftObjectPtr<UObject> Soft;
	Soft = FSoftObjectPath("/Game/AngelscriptTest/SomePackage.SomeAsset");
	return Empty.GetAssetName().IsEmpty() && Soft.GetAssetName() == "SomeAsset";
}

bool GetLongPackageNameFromPath()
{
	TSoftObjectPtr<UObject> Empty;
	TSoftObjectPtr<UObject> Soft;
	Soft = FSoftObjectPath("/Game/AngelscriptTest/SomePackage.SomeAsset");
	return Empty.GetLongPackageName().IsEmpty()
		&& Soft.GetLongPackageName() == "/Game/AngelscriptTest/SomePackage";
}

bool ToSoftObjectPathCopiesPath()
{
	TSoftObjectPtr<UObject> Empty;
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	FSoftObjectPath Expected = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	FSoftObjectPath ObjectPath = ObjectRef.ToSoftObjectPath();
	return Empty.ToSoftObjectPath().IsNull()
		&& ObjectPath == Expected
		&& ObjectPath.IsValid();
}

bool ToStringWritesPath()
{
	TSoftObjectPtr<UObject> Empty;
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	FSoftObjectPath Expected = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	return Empty.ToString().IsEmpty() && ObjectRef.ToString() == Expected.ToString();
}

bool Verify_PathAndState()
{
	if (!IsNullWhenUnset()) return false;
	if (!IsPendingWhenUnloaded()) return false;
	if (!IsValidWhenResolved()) return false;
	if (!GetReturnsResolvedObject()) return false;
	if (!EqualityComparesPath()) return false;
	if (!GetAssetNameFromPath()) return false;
	if (!GetLongPackageNameFromPath()) return false;
	if (!ToSoftObjectPathCopiesPath()) return false;
	if (!ToStringWritesPath()) return false;
	return true;
}
/** @end */
