/**
 * @summary TSoftObjectPtr UPROPERTY, synchronous load, and async load delegate tests.
 * @topic Containers, TSoftObjectPtr, GameHost, Positive, UObject, Properties
 */

/**
 * @begin PropertiesAndLoading
 * @summary TSoftObjectPtr UPROPERTY isolation, EditorOnlyLoadSynchronous, and LoadAsync.
 */
UCLASS()
class UTSSoftObjectPtrObjectPropertyHolder : UObject
{
	UPROPERTY()
	TSoftObjectPtr<UObject> ObjectRef;
}

bool ObjectProperty()
{
	UTSSoftObjectPtrObjectPropertyHolder Holder = Cast<UTSSoftObjectPtrObjectPropertyHolder>(
		NewObject(GetTransientPackage(), UTSSoftObjectPtrObjectPropertyHolder::StaticClass(), FName("TSSoftObjectPtrProperty_Unset"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	return Holder.ObjectRef.IsNull() && !Holder.ObjectRef.IsPending();
}

UCLASS()
class UTSSoftObjectPtrPropertyPerInstanceHolder : UObject
{
	UPROPERTY()
	TSoftObjectPtr<UObject> ObjectRef;
}

bool PropertyPerInstance()
{
	UTSSoftObjectPtrPropertyPerInstanceHolder First = Cast<UTSSoftObjectPtrPropertyPerInstanceHolder>(
		NewObject(GetTransientPackage(), UTSSoftObjectPtrPropertyPerInstanceHolder::StaticClass(), FName("TSSoftObjectPtrProperty_First"), true));
	UTSSoftObjectPtrPropertyPerInstanceHolder Second = Cast<UTSSoftObjectPtrPropertyPerInstanceHolder>(
		NewObject(GetTransientPackage(), UTSSoftObjectPtrPropertyPerInstanceHolder::StaticClass(), FName("TSSoftObjectPtrProperty_Second"), true));
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	First.ObjectRef = FSoftObjectPath("/Game/AngelscriptTest/SomePackage.SomeAsset");
	return !First.ObjectRef.IsNull() && Second.ObjectRef.IsNull();
}

UCLASS()
class UTSSoftObjectPtrLoadAsyncReceiver : UObject
{
	UPROPERTY()
	int32 ObjectLoadCount = 0;

	UPROPERTY()
	UObject LastLoadedObject = nullptr;

	UFUNCTION()
	void HandleObjectLoaded(UObject Loaded)
	{
		ObjectLoadCount += 1;
		LastLoadedObject = Loaded;
	}
}

bool LoadAsyncInvokesHandler()
{
	UObject LiveCdo = TSubclassOf<UObject>(UObject::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	UTSSoftObjectPtrLoadAsyncReceiver Receiver = Cast<UTSSoftObjectPtrLoadAsyncReceiver>(
		NewObject(GetTransientPackage(), UTSSoftObjectPtrLoadAsyncReceiver::StaticClass(), FName("TSSoftObjectPtrLoadAsyncReceiver"), true));
	if (Receiver == nullptr)
	{
		return false;
	}

	FOnSoftObjectLoaded ObjectDelegate;
	ObjectDelegate.BindUFunction(Receiver, FName("HandleObjectLoaded"));
	TSoftObjectPtr<UObject> ObjectRef = LiveCdo;
	ObjectRef.LoadAsync(ObjectDelegate);
	return Receiver.ObjectLoadCount == 1 && Receiver.LastLoadedObject == LiveCdo;
}

UCLASS()
class UTSSoftObjectPtrLoadAsyncMissingReceiver : UObject
{
	UPROPERTY()
	int32 ObjectLoadCount = 0;

	UPROPERTY()
	UObject LastLoadedObject = nullptr;

	UFUNCTION()
	void HandleObjectLoaded(UObject Loaded)
	{
		ObjectLoadCount += 1;
		LastLoadedObject = Loaded;
	}
}

bool LoadAsyncMissingPackage()
{
	UTSSoftObjectPtrLoadAsyncMissingReceiver Receiver = Cast<UTSSoftObjectPtrLoadAsyncMissingReceiver>(
		NewObject(GetTransientPackage(), UTSSoftObjectPtrLoadAsyncMissingReceiver::StaticClass(), FName("TSSoftObjectPtrLoadAsyncMissingReceiver"), true));
	if (Receiver == nullptr)
	{
		return false;
	}

	FOnSoftObjectLoaded ObjectDelegate;
	ObjectDelegate.BindUFunction(Receiver, FName("HandleObjectLoaded"));
	TSoftObjectPtr<UObject> Missing(FSoftObjectPath("/Game/DoesNotExist.DoesNotExist"));
	Missing.LoadAsync(ObjectDelegate);
	return Receiver.ObjectLoadCount == 1 && Receiver.LastLoadedObject == nullptr;
}

UCLASS()
class UTSSoftObjectPtrLoadAsyncPathReceiver : UObject
{
	UFUNCTION()
	void HandleObjectLoaded(UObject Loaded)
	{
	}
}

bool LoadAsyncPathUnchanged()
{
	UTSSoftObjectPtrLoadAsyncPathReceiver Receiver = Cast<UTSSoftObjectPtrLoadAsyncPathReceiver>(
		NewObject(GetTransientPackage(), UTSSoftObjectPtrLoadAsyncPathReceiver::StaticClass(), FName("TSSoftObjectPtrLoadAsyncPathReceiver"), true));
	if (Receiver == nullptr)
	{
		return false;
	}

	FSoftObjectPath Original("/Game/AngelscriptTest/SomePackage.SomeAsset");
	TSoftObjectPtr<UObject> Soft;
	Soft = Original;

	FOnSoftObjectLoaded ObjectDelegate;
	ObjectDelegate.BindUFunction(Receiver, FName("HandleObjectLoaded"));
	Soft.LoadAsync(ObjectDelegate);
	return Soft.ToSoftObjectPath() == Original;
}

bool Verify_PropertiesAndLoading()
{
	if (!ObjectProperty()) return false;
	if (!PropertyPerInstance()) return false;
	if (!LoadAsyncInvokesHandler()) return false;
	if (!LoadAsyncMissingPackage()) return false;
	if (!LoadAsyncPathUnchanged()) return false;
	return true;
}
/** @end */
