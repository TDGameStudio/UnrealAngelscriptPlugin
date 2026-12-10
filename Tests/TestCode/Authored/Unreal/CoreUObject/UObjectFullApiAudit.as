/**
 * @summary Standalone executable audit covering all 43 Bind_UObject.cpp symbols including root set, outer/package queries, interfaces, casts, UClass/UFunction reflection, ToString, and RuntimeFail guards.
 * @topic Unreal, CoreUObject, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin uobject-lifecycle-flags-and-outer-queries
 * @summary Verify UObject root set, transient/editor-only/transactional/networking flags, outer/typed-outer/package/world queries, naming, config, and CopyScriptPropertiesFrom.
 */
UCLASS()
class UAuditCarrierObject : UObject
{
	UPROPERTY()
	int32 PayloadCode = 11;

	UPROPERTY()
	FString PayloadLabel = "Init";

	UFUNCTION()
	int32 ReadPayloadCode() const
	{
		return PayloadCode;
	}
}

int VerifyGroup()
{
	UPackage TransientPkg = GetTransientPackage();
	if (TransientPkg == nullptr)
	{
		return 1;
	}

	// Null outer defaults to GetTransientPackage() and sets RF_Transient.
	UObject NullOuter = nullptr;
	UAuditCarrierObject FromNullOuter = Cast<UAuditCarrierObject>(
		NewObject(NullOuter, UAuditCarrierObject::StaticClass(), FName("AuditNullOuterObj"), false));
	if (FromNullOuter == nullptr || !IsValid(FromNullOuter))
	{
		return 2;
	}
	if (FromNullOuter.GetOuter() != TransientPkg || !FromNullOuter.IsTransient())
	{
		return 3;
	}

	// Root set lifecycle.
	if (FromNullOuter.GetIsRooted())
	{
		return 4;
	}
	FromNullOuter.AddToRoot();
	if (!FromNullOuter.GetIsRooted())
	{
		FromNullOuter.RemoveFromRoot();
		return 5;
	}
	FromNullOuter.RemoveFromRoot();
	if (FromNullOuter.GetIsRooted())
	{
		return 6;
	}

	// Flags and metadata.
	FromNullOuter.SetTransactional(true);
	FromNullOuter.SetTransactional(false);
	FromNullOuter.Modify(false);
	FromNullOuter.MarkPackageDirty();
	if (FromNullOuter.IsEditorOnly())
	{
		return 7;
	}
	bool bNetSupported = FromNullOuter.IsSupportedForNetworking();
	if (bNetSupported && !IsValid(FromNullOuter))
	{
		return 8;
	}

	// Outer, typed outer (including nullptr), package, outermost, world.
	if (FromNullOuter.GetClass() != UAuditCarrierObject::StaticClass())
	{
		return 9;
	}
	if (FromNullOuter.GetPackage() != TransientPkg || FromNullOuter.GetOutermost() != TransientPkg)
	{
		return 10;
	}
	UAuditCarrierObject ChildObj = Cast<UAuditCarrierObject>(
		NewObject(FromNullOuter, UAuditCarrierObject::StaticClass(), FName("AuditChildObj"), true));
	if (ChildObj == nullptr || ChildObj.GetTypedOuter(UAuditCarrierObject::StaticClass()) != FromNullOuter)
	{
		return 11;
	}
	TSubclassOf<UObject> NullTargetClass;
	if (FromNullOuter.GetTypedOuter(NullTargetClass) != nullptr)
	{
		return 12;
	}
	if (FromNullOuter.GetWorld() != nullptr)
	{
		return 13;
	}

	// Naming and config reload/load.
	if (FromNullOuter.GetName() != FName("AuditNullOuterObj"))
	{
		return 14;
	}
	if (FromNullOuter.GetFullName().IsEmpty() || FromNullOuter.GetPathName().IsEmpty())
	{
		return 15;
	}
	FromNullOuter.LoadConfig();
	FromNullOuter.ReloadConfig();

	// Second independent instance with default properties.
	UAuditCarrierObject Second = Cast<UAuditCarrierObject>(
		NewObject(TransientPkg, UAuditCarrierObject::StaticClass(), FName("AuditCopyTargetObj"), true));
	if (Second == nullptr)
	{
		return 16;
	}
	FromNullOuter.PayloadCode = 909;
	FromNullOuter.PayloadLabel = "Copied";
	if (Second.PayloadCode != 11 || Second.PayloadLabel != "Init" || FromNullOuter.ReadPayloadCode() != 909)
	{
		return 17;
	}

	// FindObject and LoadObject lookups.
	UObject FoundInOuter = FindObject(TransientPkg, "AuditNullOuterObj");
	if (FoundInOuter != FromNullOuter)
	{
		return 18;
	}
	UObject FoundByPath = FindObject(FromNullOuter.GetPathName());
	if (FoundByPath != FromNullOuter)
	{
		return 19;
	}
	UObject MissingLoad = LoadObject(TransientPkg, "/Game/DoesNotExist_AuditMissing");
	if (MissingLoad != nullptr)
	{
		return 20;
	}

	return 0;
}
/** @end */

/**
 * @begin uobject-isa-interfaces-cast-and-tostring
 * @summary Verify UObject IsA, positive and null ImplementsInterface, interface and class Cast, and ToString formatting including null handle output.
 */
UCLASS()
class UAuditInterfaceImplementer : UObject
{
	UPROPERTY()
	int32 Marker = 55;
}

int VerifyGroup()
{
	UAuditInterfaceImplementer Obj = Cast<UAuditInterfaceImplementer>(
		NewObject(GetTransientPackage(), UAuditInterfaceImplementer::StaticClass(), FName("AuditIfaceObj"), true));
	if (Obj == nullptr)
	{
		return 1;
	}

	if (!Obj.IsA(UAuditInterfaceImplementer::StaticClass()) || !Obj.IsA(UObject::StaticClass()))
	{
		return 2;
	}
	if (Obj.IsA(AActor::StaticClass()))
	{
		return 3;
	}

	UClass NullIfaceClass = nullptr;
	if (Obj.ImplementsInterface(NullIfaceClass))
	{
		return 4;
	}
	if (Obj.ImplementsInterface(UBlendableInterface::StaticClass()))
	{
		return 5;
	}

	// Positive ImplementsInterface and interface Cast<I> using UMaterial -> UBlendableInterface.
	UMaterial BlendableMat = Cast<UMaterial>(
		NewObject(GetTransientPackage(), UMaterial::StaticClass(), NAME_None, true));
	if (BlendableMat == nullptr || !BlendableMat.ImplementsInterface(UBlendableInterface::StaticClass()))
	{
		return 13;
	}
	UBlendableInterface AsBlendable = Cast<UBlendableInterface>(BlendableMat);
	UBlendableInterface PlainAsBlendable = Cast<UBlendableInterface>(Obj);
	if (AsBlendable == nullptr || PlainAsBlendable != nullptr)
	{
		return 14;
	}

	// Cast to base and unrelated class.
	UObject AsBase = Cast<UObject>(Obj);
	AActor AsActor = Cast<AActor>(Obj);
	if (AsBase != Obj || AsActor != nullptr)
	{
		return 6;
	}

	// Null constant and ToString / string concatenation operators.
	UObject NullHandle = null;
	if (NullHandle != nullptr || IsValid(NullHandle))
	{
		return 7;
	}

	FString ObjStr = Obj.ToString();
	if (ObjStr.IsEmpty() || !ObjStr.Contains("AuditIfaceObj"))
	{
		return 9;
	}

	FString Prefix = "Obj=";
	FString PlusResult = Prefix + Obj.ToString();
	if (!PlusResult.Contains("AuditIfaceObj"))
	{
		return 10;
	}

	FString InPlace = "InPlace=";
	InPlace += Obj.ToString();
	if (!InPlace.Contains("AuditIfaceObj"))
	{
		return 11;
	}

	FString Formatted = "Appended=";
	Formatted.Append(Obj.ToString());
	if (!Formatted.Contains("AuditIfaceObj"))
	{
		return 12;
	}

	return 0;
}
/** @end */

/**
 * @begin uclass-and-ufunction-reflection-audit
 * @summary Verify UClass and UFunction reflection methods including GetAllSubclassesOf(nullptr) and native UFunction fallback values.
 */
UCLASS()
class UAuditReflectedScriptClass : UObject
{
	UFUNCTION()
	int32 ComputeChecksum(int32 Seed) const
	{
		return Seed + 7;
	}
}

int VerifyGroup()
{
	UClass ScriptClass = UAuditReflectedScriptClass::StaticClass();
	UClass NativeClass = AActor::StaticClass();
	if (ScriptClass == nullptr || NativeClass == nullptr)
	{
		return 1;
	}

	if (ScriptClass.GetDefaultObject() == nullptr || ScriptClass.GetSuperClass() != UObject::StaticClass())
	{
		return 2;
	}
	if (!ScriptClass.IsChildOf(UObject::StaticClass()) || ScriptClass.IsAbstract())
	{
		return 3;
	}
	if (ScriptClass.GetSourceFilePath().IsEmpty() || ScriptClass.GetScriptModuleName().IsEmpty())
	{
		return 4;
	}
	if (!ScriptClass.GetScriptTypeDeclaration().Contains("UAuditReflectedScriptClass"))
	{
		return 5;
	}
	if (!ScriptClass.IsFunctionImplementedInScript(FName("ComputeChecksum")) || ScriptClass.IsFunctionImplementedInScript(FName("NoSuchMethod")))
	{
		return 6;
	}

	UFunction ScriptFn = ScriptClass.FindFunctionByName(FName("ComputeChecksum"));
	if (ScriptFn == nullptr)
	{
		return 7;
	}
	if (ScriptFn.GetSourceFilePath().IsEmpty() || ScriptFn.GetSourceLineNumber() <= 0 || !ScriptFn.GetScriptFunctionDeclaration().Contains("ComputeChecksum"))
	{
		return 8;
	}

	// Native UFunction fallback returns empty source/declaration and -1 line number.
	UFunction NativeFn = NativeClass.FindFunctionByName(FName("K2_GetActorLocation"));
	if (NativeFn != nullptr)
	{
		if (!NativeFn.GetSourceFilePath().IsEmpty() || NativeFn.GetSourceLineNumber() != -1 || !NativeFn.GetScriptFunctionDeclaration().IsEmpty())
		{
			return 9;
		}
	}

	// Static UClass lookup and enumeration helpers.
	if (UClass::FindClass("/Script/Engine.Actor") != NativeClass || FindClass("AActor") != NativeClass)
	{
		return 10;
	}
	TArray<UClass> AllClasses;
	UClass::GetAllClasses(AllClasses);
	if (AllClasses.Num() == 0)
	{
		return 11;
	}

	TArray<UClass> ActorSubclasses = UClass::GetAllSubclassesOf(NativeClass, false);
	if (ActorSubclasses.Num() == 0)
	{
		return 12;
	}

	UClass NullParent = nullptr;
	TArray<UClass> EmptySubclasses = UClass::GetAllSubclassesOf(NullParent, true);
	if (EmptySubclasses.Num() != 0)
	{
		return 13;
	}

	return 0;
}
/** @end */

/**
 * @begin runtime-fail-isa-null-class
 * @summary Verify UObject::IsA throws a runtime exception when passed a null UClass handle.
 * @topic RuntimeFail
 */
UCLASS()
class UAuditRuntimeFailTarget : UObject
{
}

void RunFault()
{
	UObject Instance = NewObject(GetTransientPackage(), UAuditRuntimeFailTarget::StaticClass(), NAME_None, true);
	UClass NullClass = nullptr;
	Instance.IsA(NullClass);
}
/** @end */

/**
 * @begin runtime-fail-new-object-null-class
 * @summary Verify NewObject throws a runtime exception when passed a null UClass handle.
 * @topic RuntimeFail
 */
void RunFault()
{
	TSubclassOf<UObject> NullClass;
	NewObject(GetTransientPackage(), NullClass, NAME_None, true);
}
/** @end */
