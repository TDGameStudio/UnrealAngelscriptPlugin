/**
 * @summary FSoftObjectPath and FSoftClassPath object/class resolution and TryLoad tests.
 * @topic Containers, SoftObjectPath, GameHost, Positive, UObject, ResolveAndLoad
 */

/**
 * @begin ResolveAndLoad
 * @summary ResolveObject, ResolveClass, TryLoad, and TryLoadClass against live and missing paths.
 */
bool ResolveObjectReturnsObject()
{
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath FromObject = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	UObject Resolved = FromObject.ResolveObject();
	FSoftObjectPath Empty;
	UObject EmptyResolved = Empty.ResolveObject();
	FSoftObjectPath Missing("/Game/DoesNotExist.DoesNotExist");
	UObject MissingResolved = Missing.ResolveObject();
	return Resolved == LiveCdo && EmptyResolved == nullptr && MissingResolved == nullptr;
}

bool ResolveClassReturnsClass()
{
	UClass ActorClass = AActor::StaticClass();
	if (ActorClass == nullptr)
	{
		return false;
	}
	FSoftClassPath FromClass("/Script/Engine.Actor");
	UClass Resolved = FromClass.ResolveClass();
	FSoftClassPath Empty;
	UClass EmptyResolved = Empty.ResolveClass();
	return Resolved == ActorClass && EmptyResolved == nullptr;
}

bool ResolveClassMissingPath()
{
	FSoftClassPath Missing("/Game/DoesNotExist.DoesNotExist");
	UClass Resolved = Missing.ResolveClass();
	return Resolved == nullptr;
}

bool TryLoadReturnsObject()
{
	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}
	FSoftObjectPath FromObject = TSoftObjectPtr<UObject>(LiveCdo).ToSoftObjectPath();
	UObject Loaded = FromObject.TryLoad();
	FSoftObjectPath Empty;
	UObject EmptyLoaded = Empty.TryLoad();
	FSoftObjectPath Missing("/Game/DoesNotExist.DoesNotExist");
	UObject MissingLoaded = Missing.TryLoad();
	return Loaded == LiveCdo && EmptyLoaded == nullptr && MissingLoaded == nullptr;
}

bool TryLoadClassReturnsClass()
{
	UClass ActorClass = AActor::StaticClass();
	if (ActorClass == nullptr)
	{
		return false;
	}
	FSoftClassPath FromClass("/Script/Engine.Actor");
	UClass Loaded = FromClass.TryLoadClass();
	FSoftClassPath Empty;
	UClass EmptyLoaded = Empty.TryLoadClass();
	FSoftClassPath Missing("/Game/DoesNotExist.DoesNotExist");
	UClass MissingLoaded = Missing.TryLoadClass();
	return Loaded == ActorClass && EmptyLoaded == nullptr && MissingLoaded == nullptr;
}

bool Verify_ResolveAndLoad()
{
	if (!ResolveObjectReturnsObject()) return false;
	if (!ResolveClassReturnsClass()) return false;
	if (!ResolveClassMissingPath()) return false;
	if (!TryLoadReturnsObject()) return false;
	if (!TryLoadClassReturnsClass()) return false;
	return true;
}
/** @end */
