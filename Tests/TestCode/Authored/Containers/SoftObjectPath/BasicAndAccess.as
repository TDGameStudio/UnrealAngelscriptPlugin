/**
 * @summary FSoftObjectPath and FSoftClassPath predicates, equality, and path component access tests.
 * @topic Containers, SoftObjectPath, GameHost, Positive, UObject, BasicAndAccess
 */

/**
 * @begin PathPredicates
 * @summary FSoftObjectPath and FSoftClassPath IsNull, IsValid, IsAsset, and IsSubobject checks.
 */
bool PathIsNull()
{
	FSoftObjectPath Empty;
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath ObjectPath = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	return Empty.IsNull() && !ObjectPath.IsNull();
}

bool PathIsValid()
{
	FSoftObjectPath Empty;
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath ObjectPath = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	return !Empty.IsValid() && ObjectPath.IsValid();
}

bool PathIsAsset()
{
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath ObjectPath = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	FSoftObjectPath SubobjectPath("/Engine/Transient.Default__Actor:Root");
	FSoftObjectPath Empty;
	return ObjectPath.IsAsset() && !SubobjectPath.IsAsset() && !Empty.IsAsset();
}

bool PathIsSubobject()
{
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath ObjectPath = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	FSoftObjectPath SubobjectPath("/Engine/Transient.Default__Actor:Root");
	FSoftObjectPath Empty;
	return !ObjectPath.IsSubobject() && SubobjectPath.IsSubobject() && !Empty.IsSubobject();
}

bool ClassPathIsNull()
{
	FSoftClassPath Empty;
	FSoftClassPath ClassPath("/Script/Engine.Actor");
	return Empty.IsNull() && !ClassPath.IsNull();
}

bool ClassPathIsValid()
{
	FSoftClassPath Empty;
	FSoftClassPath ClassPath("/Script/Engine.Actor");
	return !Empty.IsValid() && ClassPath.IsValid();
}

bool ClassPathIsAsset()
{
	FSoftClassPath Empty;
	FSoftClassPath ClassPath("/Script/Engine.Actor");
	FSoftClassPath SubobjectPath("/Script/Engine.Actor:Default__Actor");
	return !Empty.IsAsset() && ClassPath.IsAsset() && !SubobjectPath.IsAsset();
}

bool ClassPathIsSubobject()
{
	FSoftClassPath Empty;
	FSoftClassPath ClassPath("/Script/Engine.Actor");
	FSoftClassPath SubobjectPath("/Script/Engine.Actor:Default__Actor");
	return !Empty.IsSubobject() && !ClassPath.IsSubobject() && SubobjectPath.IsSubobject();
}

bool Verify_PathPredicates()
{
	if (!PathIsNull()) return false;
	if (!PathIsValid()) return false;
	if (!PathIsAsset()) return false;
	if (!PathIsSubobject()) return false;
	if (!ClassPathIsNull()) return false;
	if (!ClassPathIsValid()) return false;
	if (!ClassPathIsAsset()) return false;
	if (!ClassPathIsSubobject()) return false;
	return true;
}
/** @end */

/**
 * @begin PathComponentsAndEquality
 * @summary FSoftObjectPath equality, asset name/path, package name, and ToString.
 */
bool EqualityComparesPath()
{
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath Left = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	FSoftObjectPath RightSame = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	FSoftObjectPath Empty;
	FSoftObjectPath EmptyOther;
	UObject ObjectCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (ObjectCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath RightDifferent = TSoftObjectPtr<UObject>(ObjectCdo).ToSoftObjectPath();
	return Left == RightSame && Empty == EmptyOther && !(Left == Empty) && !(Left == RightDifferent);
}

bool GetAssetNameFromPath()
{
	FSoftObjectPath Empty;
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath ObjectPath = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	FSoftClassPath EmptyClass;
	FSoftClassPath ClassPath("/Script/Engine.Actor");
	return Empty.GetAssetName().IsEmpty() && ObjectPath.GetAssetName().Len() > 0 && EmptyClass.GetAssetName().IsEmpty() && ClassPath.GetAssetName().Len() > 0;
}

bool GetAssetPathFromPath()
{
	FSoftObjectPath Empty;
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath ObjectPath = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	FSoftClassPath EmptyClass;
	FSoftClassPath ClassPath("/Script/Engine.Actor");
	return Empty.IsNull() && ObjectPath.IsValid() && !ObjectPath.GetAssetName().IsEmpty()
		&& EmptyClass.IsNull() && ClassPath.IsValid() && ClassPath.GetAssetName() == "Actor";
}

bool GetLongPackageNameFromPath()
{
	FSoftObjectPath Empty;
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath ObjectPath = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	FSoftClassPath EmptyClass;
	FSoftClassPath ClassPath("/Script/Engine.Actor");
	return Empty.GetLongPackageName().IsEmpty() && ObjectPath.GetLongPackageName().Len() > 0 && EmptyClass.GetLongPackageName().IsEmpty() && ClassPath.GetLongPackageName().Len() > 0;
}

bool ToStringLiveCdo()
{
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath ObjectPath = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	FString Text = ObjectPath.ToString();
	FString Rebuilt = ObjectPath.GetLongPackageName() + "." + ObjectPath.GetAssetName();
	return ObjectPath.IsValid() && Text.Len() > 0 && Text == Rebuilt;
}

bool Verify_PathComponentsAndEquality()
{
	if (!EqualityComparesPath()) return false;
	if (!GetAssetNameFromPath()) return false;
	if (!GetAssetPathFromPath()) return false;
	if (!GetLongPackageNameFromPath()) return false;
	if (!ToStringLiveCdo()) return false;
	return true;
}
/** @end */
