#include "ClassGenerator/AngelscriptReloadObjectState.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASStruct.h"
#include "ClassGenerator/AngelscriptClassGeneratorShared.h"
#include "Core/AngelscriptType.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/UserDefinedEnum.h"
#include "UObject/Package.h"
#include "UObject/ObjectRedirector.h"
#include "UObject/MetaData.h"
#include "UObject/UObjectHash.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "EndAngelscriptHeaders.h"

struct FAngelscriptReloadObjectState::FImpl
{
    struct FEnumState
    {
        TStrongObjectPtr<UUserDefinedEnum> Enum;
        TArray<TPair<FName, int64>> Names;
        TMap<FName, FText> DisplayNames;
        UEnum::ECppForm CppForm = UEnum::ECppForm::Namespaced;
        UEnum::EUnderlyingType UnderlyingType = UEnum::EUnderlyingType::int32;
        EEnumFlags Flags = EEnumFlags::None;
    };
    TArray<TUniquePtr<FEnumState>> Enums;

    struct FIdentity
    {
        TStrongObjectPtr<UObject> Object;
        TStrongObjectPtr<UObject> Outer;
        FName Name;
    };
    TStrongObjectPtr<UPackage> Package;
	TStrongObjectPtr<UPackage> AssetsPackage;
	struct FRedirectorState
	{
		TStrongObjectPtr<UObjectRedirector> Object;
		TStrongObjectPtr<UObject> Destination;
	};
	TArray<TUniquePtr<FRedirectorState>> Redirectors;
    asIScriptEngine* Engine = nullptr;
    TArray<TUniquePtr<FIdentity>> Identities;
#if WITH_METADATA
    FMetaData Metadata;
	FMetaData AssetsMetadata;
#endif

    struct FCell
    {
        enum class EStorage { Bytes, Reference, Value, UnrealProperty };
        asIScriptEngine* Engine = nullptr;
        asCDataType Type;
        FAngelscriptTypeUsage Usage;
        FProperty* Property = nullptr;
        UScriptStruct* ReferenceLayout = nullptr;
        void* Storage = nullptr;
        int32 Offset = 0;
        int32 Size = 0;
        EStorage Kind = EStorage::Bytes;
        bool bUObjectReference = false;
        TObjectPtr<UObject> ObjectReference = nullptr;

        ~FCell()
        {
            if (!Storage) return;
            if (Kind == EStorage::Value) Engine->ReleaseScriptObject(Storage, Type.GetTypeInfo());
            else
            {
                if (Kind == EStorage::Reference && !bUObjectReference)
                {
                    if (void* Object = *static_cast<void**>(Storage)) Engine->ReleaseScriptObject(Object, Type.GetTypeInfo());
                }
                else if (Kind == EStorage::UnrealProperty) Property->DestroyValue(Storage);
                FMemory::Free(Storage);
            }
        }

        bool Restore(UObject* Object)
        {
            void* Destination = reinterpret_cast<uint8*>(Object) + Offset;
            if (bUObjectReference)
            {
                *static_cast<UObject**>(Destination) = ObjectReference.Get();
                return true;
            }
            if (Kind == EStorage::Value) return Engine->AssignScriptObject(Destination, Storage, Type.GetTypeInfo()) >= 0;
            if (Kind == EStorage::UnrealProperty) Property->CopyCompleteValue(Destination, Storage);
            else if (Kind == EStorage::Reference && !bUObjectReference)
            {
                void* Saved = *static_cast<void**>(Storage);
                void*& Current = *static_cast<void**>(Destination);
                if (Saved) Engine->AddRefScriptObject(Saved, Type.GetTypeInfo());
                if (Current) Engine->ReleaseScriptObject(Current, Type.GetTypeInfo());
                Current = Saved;
            }
            else FMemory::Memcpy(Destination, Storage, Size);
            return true;
        }
    };

    struct FObject
    {
        TStrongObjectPtr<UObject> Object;
        UASClass* Class = nullptr;
        asITypeInfo* ScriptType = nullptr;
        TUniquePtr<FStructOnScope> NativeProperties;
        TArray<TUniquePtr<FCell>> Cells;
    };

    struct FClassState
    {
        TStrongObjectPtr<UClass> Class;
        UE::GC::FSchemaOwner Schema;
        EClassFlags Flags = CLASS_None;
        int32 PropertiesSize = 0;
        void* ScriptType = nullptr;
        void* Owner = nullptr;
        asIScriptFunction* Constructor = nullptr;
        asIScriptFunction* Defaults = nullptr;
        FString InitializationError;
        int32 ContainerSize = 0;
        UASClass* NewerVersion = nullptr;
        TArray<UASClass::FDefaultComponent> DefaultComponents;
        TArray<UASClass::FOverrideComponent> OverrideComponents;
        TArray<TPair<FProperty*, int32>> PropertyOffsets;
    };
    struct FFunctionState
    {
        TStrongObjectPtr<UASFunction> Function;
        asIScriptFunction* ScriptFunction = nullptr;
        UFunction* ValidateFunction = nullptr;
        TArray<UASFunction::FArgument> Arguments;
        TArray<UASFunction::FArgument> DestroyArguments;
        UASFunction::FArgument ReturnArgument;
        FNativeFuncPtr NativeFunction = nullptr;
#if WITH_EDITOR
        bool bHadNoOpMetadata = false;
        FString NoOpMetadata;
#endif
    };
    struct FStructState
    {
        TStrongObjectPtr<UASStruct> Struct;
        asITypeInfo* ScriptType = nullptr;
        UASStruct* NewerVersion = nullptr;
        TSharedPtr<void, ESPMode::ThreadSafe> DefinitionLease;
    };
    TArray<TUniquePtr<FClassState>> Classes;
    TArray<TUniquePtr<FFunctionState>> Functions;
    TArray<TUniquePtr<FStructState>> Structs;

    TArray<TUniquePtr<FObject>> Objects;
    TMap<const asCTypeInfo*, TStrongObjectPtr<UScriptStruct>> ReferenceLayouts;

    UScriptStruct* GetReferenceLayout(const asCTypeInfo* Type, const FAngelscriptTypeUsage& Usage, FString& Diagnostic)
    {
        if (const auto* Found = ReferenceLayouts.Find(Type)) return Found->Get();
        if (!Usage.CanCreateProperty())
        {
            Diagnostic = TEXT("Cannot retain reload references for ") + Usage.GetFriendlyTypeName();
            return nullptr;
        }
        TStrongObjectPtr<UScriptStruct> Layout(NewObject<UScriptStruct>(GetTransientPackage(), NAME_None, RF_Transient));
        FAngelscriptType::FPropertyParams Params;
        Params.Struct = Layout.Get(); Params.Outer = Layout.Get(); Params.PropertyName = TEXT("Value");
        FProperty* Property = Usage.CreateProperty(Params);
        if (!Property) { Diagnostic = TEXT("Could not describe reload reference storage."); return nullptr; }
        Layout->AddCppProperty(Property);
        Layout->StaticLink(true);
        check(Property->GetOffset_ForInternal() == 0);
        UScriptStruct* Result = Layout.Get();
        ReferenceLayouts.Add(Type, MoveTemp(Layout));
        return Result;
    }

    static void CopyNativeProperties(UStruct* Struct, void* Destination, const void* Source)
    {
        for (TFieldIterator<FProperty> It(Struct); It; ++It)
            It->CopyCompleteValue(It->ContainerPtrToValuePtr<void>(Destination), It->ContainerPtrToValuePtr<void>(Source));
    }
};

FAngelscriptReloadObjectState::FAngelscriptReloadObjectState() : Impl(MakeUnique<FImpl>()) {}
FAngelscriptReloadObjectState::~FAngelscriptReloadObjectState()
{
    // Native snapshot destruction can reenter GC. Never expose half-destroyed cells.
    UnregisterGCObject();
    Impl.Reset();
}

TUniquePtr<FAngelscriptReloadObjectState> FAngelscriptReloadObjectState::Capture(asIScriptEngine* Engine, FString& OutDiagnostic)
{
    check(IsInGameThread());
    auto State = TUniquePtr<FAngelscriptReloadObjectState>(new FAngelscriptReloadObjectState());
    State->Impl->Engine = Engine;
    if (auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Engine))
    {
        UPackage* Package = Context->GetPackageInstance();
        State->Impl->Package.Reset(Package);
		UPackage* AssetsPackage = Context->AssetsPackage;
		State->Impl->AssetsPackage.Reset(AssetsPackage);
#if WITH_METADATA
		if (Package) State->Impl->Metadata = Package->GetMetaData();
		if (AssetsPackage) State->Impl->AssetsMetadata = AssetsPackage->GetMetaData();
#endif
		auto CapturePackage = [&](UPackage* SourcePackage)
		{
			if (!SourcePackage) return;
            ForEachObjectWithPackage(SourcePackage, [&](UObject* Object)
            {
                if (!IsValid(Object)) return true;
                auto Identity = MakeUnique<FImpl::FIdentity>();
                Identity->Object.Reset(Object); Identity->Outer.Reset(Object->GetOuter());
                Identity->Name = Object->GetFName();
                State->Impl->Identities.Add(MoveTemp(Identity));
				if (auto* Redirector = Cast<UObjectRedirector>(Object))
				{
					auto Saved = MakeUnique<FImpl::FRedirectorState>();
					Saved->Object.Reset(Redirector); Saved->Destination.Reset(Redirector->DestinationObject);
					State->Impl->Redirectors.Add(MoveTemp(Saved));
				}
                if (auto* Enum = Cast<UUserDefinedEnum>(Object))
                {
                    auto Saved = MakeUnique<FImpl::FEnumState>();
                    Saved->Enum.Reset(Enum);
                    Saved->CppForm = Enum->GetCppForm(); Saved->UnderlyingType = Enum->GetUnderlyingType();
                    if (Enum->HasAnyEnumFlags(EEnumFlags::Flags)) Saved->Flags |= EEnumFlags::Flags;
                    if (Enum->HasAnyEnumFlags(EEnumFlags::NewerVersionExists)) Saved->Flags |= EEnumFlags::NewerVersionExists;
                    Saved->Names.Reserve(Enum->NumEnums());
                    for (int32 Index = 0; Index < Enum->NumEnums(); ++Index)
                        Saved->Names.Emplace(Enum->GetNameByIndex(Index), Enum->GetValueByIndex(Index));
                    Saved->DisplayNames = Enum->DisplayNameMap;
                    State->Impl->Enums.Add(MoveTemp(Saved));
                }
                return true;
            }, EGetObjectsFlags::IncludeNestedObjects);
		};
		CapturePackage(Package);
		if (AssetsPackage != Package) CapturePackage(AssetsPackage);
    }
    for (TObjectIterator<UClass> It; It; ++It)
    {
        UClass* Class = *It;
        UASClass* ScriptClass = UASClass::GetFirstASClass(Class);
        if (!ScriptClass || ScriptClass->OwnerScriptEngine != Engine || Class->IsUnreachable()) continue;
        auto Saved = MakeUnique<FImpl::FClassState>();
        Saved->Class = TStrongObjectPtr<UClass>(Class);
        Saved->Schema.Set(Class->ReferenceSchema.Get());
        Saved->Flags = Class->ClassFlags; Saved->PropertiesSize = Class->GetPropertiesSize();
        for (TFieldIterator<FProperty> P(Class, EFieldIteratorFlags::ExcludeSuper); P; ++P)
            Saved->PropertyOffsets.Emplace(*P, P->GetOffset_ForInternal());
        if (auto* ASClass = Cast<UASClass>(Class))
        {
            Saved->ScriptType = ASClass->ScriptTypePtr; Saved->Owner = ASClass->OwnerScriptEngine;
            Saved->Constructor = ASClass->ConstructFunction; Saved->Defaults = ASClass->DefaultsFunction;
            Saved->InitializationError = ASClass->DefaultObjectInitializationError;
            Saved->ContainerSize = ASClass->ContainerSize; Saved->NewerVersion = ASClass->NewerVersion;
            Saved->DefaultComponents = ASClass->DefaultComponents; Saved->OverrideComponents = ASClass->OverrideComponents;
        }
        for (TFieldIterator<UFunction> F(Class, EFieldIteratorFlags::ExcludeSuper); F; ++F)
        {
            auto* Function = Cast<UASFunction>(*F); if (!Function) continue;
            auto SavedFunction = MakeUnique<FImpl::FFunctionState>();
            SavedFunction->Function = TStrongObjectPtr<UASFunction>(Function);
            SavedFunction->ScriptFunction = Function->ScriptFunction; SavedFunction->ValidateFunction = Function->ValidateFunction;
            SavedFunction->Arguments = Function->Arguments; SavedFunction->DestroyArguments = Function->DestroyArguments;
            SavedFunction->ReturnArgument = Function->ReturnArgument; SavedFunction->NativeFunction = Function->GetNativeFunc();
#if WITH_EDITOR
            SavedFunction->bHadNoOpMetadata = Function->HasMetaData(AngelscriptClassGeneratorNames::FUNCMETA_ScriptNoOp);
            SavedFunction->NoOpMetadata = Function->GetMetaData(AngelscriptClassGeneratorNames::FUNCMETA_ScriptNoOp);
#endif
            State->Impl->Functions.Add(MoveTemp(SavedFunction));
        }
        State->Impl->Classes.Add(MoveTemp(Saved));
    }
    for (TObjectIterator<UASStruct> It; It; ++It)
    {
        if (!It->ScriptType || It->ScriptType->GetEngine() != Engine || It->IsUnreachable()) continue;
        auto Saved = MakeUnique<FImpl::FStructState>();
        Saved->Struct = TStrongObjectPtr<UASStruct>(*It); Saved->ScriptType = It->ScriptType;
        Saved->NewerVersion = It->NewerVersion; Saved->DefinitionLease = It->RuntimeDefinitionLease;
        State->Impl->Structs.Add(MoveTemp(Saved));
    }
    for (TObjectIterator<UObject> It; It; ++It)
    {
        UObject* Object = *It;
        UASClass* Class = UASClass::GetFirstASClass(Object);
        if (!Class || Class->OwnerScriptEngine != Engine || !Class->ScriptTypePtr
            || Object->IsUnreachable() || Object->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed)) continue;
        if (!Class->CodeSuperClass) { OutDiagnostic = TEXT("Reload class has no native property layout."); return nullptr; }
        auto Saved = MakeUnique<FImpl::FObject>();
        Saved->Object = TStrongObjectPtr<UObject>(Object);
        Saved->Class = Class;
        Saved->ScriptType = static_cast<asITypeInfo*>(Class->ScriptTypePtr);
        Saved->NativeProperties = MakeUnique<FStructOnScope>(Class->CodeSuperClass);
        FImpl::CopyNativeProperties(Class->CodeSuperClass, Saved->NativeProperties->GetStructMemory(), Object);
        auto* ScriptType = static_cast<asCObjectType*>(Class->ScriptTypePtr);
        for (asUINT Index = 0; Index < ScriptType->properties.GetLength(); ++Index)
        {
            const auto* Field = ScriptType->properties[Index];
            if (Field->byteOffset < Class->ScriptPropertyOffset) continue;
            auto Cell = MakeUnique<FImpl::FCell>();
            Cell->Engine = Engine; Cell->Type = Field->type; Cell->Offset = Field->byteOffset;
            Cell->Usage = FAngelscriptTypeUsage::FromProperty(ScriptType, Index);
            if (!Cell->Usage.IsValid())
            {
                OutDiagnostic = TEXT("Cannot retain reload property ") + FString(UTF8_TO_TCHAR(Field->name.AddressOf()));
                return nullptr;
            }
            void* Source = reinterpret_cast<uint8*>(Object) + Cell->Offset;
            asCTypeInfo* Info = Cell->Type.GetTypeInfo();
            const auto* Callable = CastToCallableType(Info);
            const bool bCompact = Callable && Callable->GetStorageKind() == asECallableStorage::Compact;
            if (Callable && !bCompact)
            {
                Cell->Property = Class->FindPropertyByName(FName(UTF8_TO_TCHAR(Field->name.AddressOf())));
                if (!Cell->Property || !(Cell->Property->IsA<FDelegateProperty>() || Cell->Property->IsA<FMulticastDelegateProperty>()))
                { OutDiagnostic = TEXT("Cannot retain native reload callable storage."); return nullptr; }
                Cell->Kind = FImpl::FCell::EStorage::UnrealProperty;
                Cell->Size = Cell->Property->GetSize();
                Cell->Storage = FMemory::Malloc(Cell->Size, FMath::Max(16, Cell->Property->GetMinAlignment()));
                Cell->Property->InitializeValue(Cell->Storage);
                Cell->Property->CopyCompleteValue(Cell->Storage, Source);
            }
            else if (Cell->Type.IsPrimitive() || !Info || (Info->flags & asOBJ_ENUM) || bCompact)
            {
                Cell->Size = bCompact ? sizeof(asPWORD) : Cell->Type.GetSizeOfVariableBytes();
                Cell->Storage = FMemory::Malloc(FMath::Max(1, Cell->Size), 16);
                FMemory::Memcpy(Cell->Storage, Source, Cell->Size);
            }
            else if (Cell->Type.IsObjectHandle() || (Info->flags & asOBJ_REF))
            {
                Cell->Kind = FImpl::FCell::EStorage::Reference;
                Cell->Size = sizeof(void*);
                Cell->bUObjectReference = Cell->Usage.IsObjectPointer();
                // Assignment uses UE's write barrier if incremental reachability is active.
                if (Cell->bUObjectReference) Cell->ObjectReference = *static_cast<UObject**>(Source);
                Cell->Storage = FMemory::Malloc(Cell->Size, 16);
                FMemory::Memcpy(Cell->Storage, Source, Cell->Size);
                if (!Cell->bUObjectReference)
                    if (void* Value = *static_cast<void**>(Cell->Storage)) Engine->AddRefScriptObject(Value, Info);
            }
            else
            {
                Cell->Kind = FImpl::FCell::EStorage::Value;
                // The SDK's frozen copy-construction path avoids default constructors.
                Cell->Storage = Engine->CreateScriptObjectCopy(Source, Info);
                if (!Cell->Storage) { OutDiagnostic = TEXT("Could not copy reload value ") + Cell->Usage.GetFriendlyTypeName(); return nullptr; }
            }
            if (!bCompact && !Cell->bUObjectReference && Cell->Usage.HasReferences())
            {
                Cell->ReferenceLayout = State->Impl->GetReferenceLayout(Info, Cell->Usage, OutDiagnostic);
                if (!Cell->ReferenceLayout) return nullptr;
            }
            Saved->Cells.Add(MoveTemp(Cell));
        }
        State->Impl->Objects.Add(MoveTemp(Saved));
    }
    return State;
}

bool FAngelscriptReloadObjectState::RestorePublicationState(FString& OutDiagnostic)
{
    check(IsInGameThread());
    UPackage* Package = Impl->Package.Get();
	UPackage* AssetsPackage = Impl->AssetsPackage.Get();
    if (!Package && !AssetsPackage) return true;
    TSet<UObject*> Original;
    for (const auto& Identity : Impl->Identities) Original.Add(Identity->Object.Get());
    TArray<UObject*> Rejected;
	auto CollectRejected = [&](UPackage* SourcePackage)
	{
		if (!SourcePackage) return;
		ForEachObjectWithPackage(SourcePackage, [&](UObject* Object)
		{
			if (IsValid(Object) && !Original.Contains(Object)) Rejected.Add(Object);
			return true;
		}, EGetObjectsFlags::IncludeNestedObjects);
	};
	CollectRejected(Package);
	if (AssetsPackage != Package) CollectRejected(AssetsPackage);

    // Release constructed candidate values while their SDK definitions are live.
    // Rejected class routes are cleared before a later UE GC can revisit them.
    for (UObject* Object : Rejected)
    {
        UASClass* Class = UASClass::GetFirstASClass(Object);
        if (Class && Class->OwnerScriptEngine == Impl->Engine && !Original.Contains(Class))
            Class->RuntimeDestroyObject(Object);
    }
    for (UObject* Object : Rejected)
    {
        if (auto* Class = Cast<UASClass>(Object))
        {
            Class->ScriptTypePtr = nullptr; Class->OwnerScriptEngine = nullptr;
            Class->ConstructFunction = nullptr; Class->DefaultsFunction = nullptr;
        }
        if (auto* Function = Cast<UASFunction>(Object))
        {
            Function->ScriptFunction = nullptr; Function->ValidateFunction = nullptr;
        }
        if (auto* Struct = Cast<UASStruct>(Object))
        {
            Struct->ScriptType = nullptr; Struct->UpdateScriptType();
        }
    }
    // Move rejected top-level objects aside before restoring an old class/CDO
    // name. Nested properties/functions remain owned by their retired class.
    for (UObject* Object : Rejected)
    {
        if (Object->GetOuter() == Package || Object->GetOuter() == AssetsPackage)
        {
            const FName Name = MakeUniqueObjectName(GetTransientPackage(), Object->GetClass(),
                FName(*(Object->GetName() + TEXT("_Rejected"))));
            if (!Object->Rename(*Name.ToString(), GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty))
            { OutDiagnostic = TEXT("Could not retire a rejected Runtime materialization."); return false; }
        }
        if (Object->IsRooted()) Object->RemoveFromRoot();
        Object->ClearFlags(RF_Public | RF_Standalone);
        Object->SetFlags(RF_Transient);
        Object->MarkAsGarbage();
    }
    for (const auto& Identity : Impl->Identities)
    {
        UObject* Object = Identity->Object.Get();
        if (Object->GetFName() != Identity->Name || Object->GetOuter() != Identity->Outer.Get())
            if (!Object->Rename(*Identity->Name.ToString(), Identity->Outer.Get(), REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty))
            { OutDiagnostic = TEXT("Could not restore the original Runtime object path."); return false; }
    }
    for (const auto& Saved : Impl->Enums)
    {
        // The snapshot includes its original generated MAX entry. The derived
        // UUserDefinedEnum setter always appends one; restore the exact complete
        // list through the base setter so names, values and registry entries agree.
        if (!Saved->Enum->UEnum::SetEnums(Saved->Names, Saved->CppForm, Saved->UnderlyingType,
            Saved->Flags, UEnum::EAddMaxKeyIfMissing::No))
        { OutDiagnostic = TEXT("Could not restore the original Runtime enum values."); return false; }
        Saved->Enum->DisplayNameMap = Saved->DisplayNames;
    }
	for (const auto& Saved : Impl->Redirectors) Saved->Object->DestinationObject = Saved->Destination.Get();
#if WITH_METADATA
    if (Package) Package->GetMetaData() = Impl->Metadata;
	if (AssetsPackage) AssetsPackage->GetMetaData() = Impl->AssetsMetadata;
#endif
    return true;
}

bool FAngelscriptReloadObjectState::RestoreReflectionState(FString& OutDiagnostic)
{
    check(IsInGameThread());
    for (const auto& Saved : Impl->Structs)
    {
        Saved->Struct->ScriptType = Saved->ScriptType;
        Saved->Struct->NewerVersion = Saved->NewerVersion;
        Saved->Struct->RuntimeDefinitionLease = Saved->DefinitionLease;
        Saved->Struct->UpdateScriptType();
    }
    for (const auto& Saved : Impl->Classes)
    {
        UClass* Class = Saved->Class.Get();
        Class->ClassFlags = Saved->Flags;
        for (const auto& Offset : Saved->PropertyOffsets)
        {
            // Match ClassGen's native binding relink path using the original offset.
            if (Offset.Key->GetOffset_ForInternal() != Offset.Value)
            {
                Class->SetPropertiesSize(Offset.Value);
                FArchive Archive;
                Offset.Key->Link(Archive);
            }
        }
        Class->SetPropertiesSize(Saved->PropertiesSize);
        if (auto* ASClass = Cast<UASClass>(Class))
        {
            ASClass->ScriptTypePtr = Saved->ScriptType; ASClass->OwnerScriptEngine = Saved->Owner;
            ASClass->ConstructFunction = Saved->Constructor; ASClass->DefaultsFunction = Saved->Defaults;
            ASClass->DefaultObjectInitializationError = Saved->InitializationError;
            ASClass->ContainerSize = Saved->ContainerSize; ASClass->NewerVersion = Saved->NewerVersion;
            ASClass->DefaultComponents = Saved->DefaultComponents; ASClass->OverrideComponents = Saved->OverrideComponents;
        }
        Class->ReferenceSchema.Set(Saved->Schema.Get());
    }
    for (const auto& Saved : Impl->Functions)
    {
        auto* Function = Saved->Function.Get();
        Function->ScriptFunction = Saved->ScriptFunction; Function->ValidateFunction = Saved->ValidateFunction;
        Function->Arguments = Saved->Arguments; Function->DestroyArguments = Saved->DestroyArguments;
        Function->ReturnArgument = Saved->ReturnArgument; Function->SetNativeFunc(Saved->NativeFunction);
#if WITH_EDITOR
        if (Saved->bHadNoOpMetadata) Function->SetMetaData(AngelscriptClassGeneratorNames::FUNCMETA_ScriptNoOp, *Saved->NoOpMetadata);
        else Function->RemoveMetaData(AngelscriptClassGeneratorNames::FUNCMETA_ScriptNoOp);
#endif
    }
    return true;
}

bool FAngelscriptReloadObjectState::RestoreUnreconstructedObjects(FString& OutDiagnostic)
{
    check(IsInGameThread());
    // A later phase must restore class/function metadata before this can be used
    // after in-place reconstruction. Never apply old cells to a changed layout.
    for (const auto& Saved : Impl->Objects)
        if (UASClass::GetFirstASClass(Saved->Object.Get()) != Saved->Class || Saved->Class->ScriptTypePtr != Saved->ScriptType)
        { OutDiagnostic = TEXT("Reload object restoration requires the original class layout."); return false; }
    for (const auto& Saved : Impl->Objects)
    {
        FImpl::CopyNativeProperties(Saved->Class->CodeSuperClass, Saved->Object.Get(), Saved->NativeProperties->GetStructMemory());
        for (const auto& Cell : Saved->Cells)
            if (!Cell->Restore(Saved->Object.Get()))
            { OutDiagnostic = TEXT("Could not restore reload property values."); return false; }
    }
    return true;
}

void FAngelscriptReloadObjectState::AddReferencedObjects(FReferenceCollector& Collector)
{
    for (const auto& Saved : Impl->Objects)
    {
        Collector.AddPropertyReferencesWithStructARO(Saved->Class->CodeSuperClass, Saved->NativeProperties->GetStructMemory());
        for (const auto& Cell : Saved->Cells)
        {
            if (Cell->bUObjectReference) Collector.AddReferencedObject(Cell->ObjectReference);
            else if (Cell->ReferenceLayout) Collector.AddPropertyReferencesWithStructARO(Cell->ReferenceLayout, Cell->Storage);
        }
    }
}

FString FAngelscriptReloadObjectState::GetReferencerName() const { return TEXT("FAngelscriptReloadObjectState"); }
