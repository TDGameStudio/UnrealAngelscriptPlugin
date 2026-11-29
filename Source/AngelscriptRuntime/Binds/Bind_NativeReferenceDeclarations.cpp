#include "Binds/Bind_NativeReferenceDeclarations.h"
#include "as_objecttype.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"
#include "UObject/Object.h"

namespace UE::Angelscript::Private
{
bool IsUObjectReferenceType(const asCObjectType* Type)
{
    if (!Type || !(Type->flags & asOBJ_REF)) return false;
    TSet<const asCObjectType*> Seen;
    for (; Type && !Seen.Contains(Type); Type = Type->derivedFrom)
    {
        Seen.Add(Type);
        if (Type->GetUserData() == UObject::StaticClass()) return true;
    }
    return false;
}

namespace
{
    using K = asEFunctionIdentityKind;
    using M = asEParameterPassingMode;
    const auto Ref = asETypeQualifiers::Reference;
    const auto ConstRef = asETypeQualifiers::Reference | asETypeQualifiers::Const;

    asCQualType Qualify(asCQualType Type, asETypeQualifiers Flags)
    {
        asCQualType Result;
        asCQualType::TryCreate(Type.GetType(), Type.GetQualifiers() | Flags, Result);
        return Result;
    }

    struct FReferenceDeclarations
    {
        asCASTContext& Context;
        const asCDefinitions& Host;
        const asCGenericType& Generic;
        TArray<asSExternalCallable>& Out;
        const asCNominalType* Template;
        asSNominalTypeDescriptor Descriptor;
        asCQualType Self, Void, Bool, Object;

        FReferenceDeclarations(asCASTContext& InContext, const asCDefinitions& InHost,
            const asCGenericType& InGeneric, TArray<asSExternalCallable>& InOut)
            : Context(InContext), Host(InHost), Generic(InGeneric), Out(InOut),
              Template(dyn_cast<asCNominalType>(Generic.GetTemplateType()))
        {
            if (!Template || Generic.GetArguments().Num() != 1 || !Generic.GetArguments()[0].IsHandle()
                || Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(
                    Template->GetDeclarationIdentity(), Descriptor) != asETypeIdentityStatus::Succeeded)
            { Template = nullptr; return; }
            asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic), asETypeQualifiers::None, Self);
            asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, Void);
            asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Bool), asETypeQualifiers::None, Bool);
            Object = Generic.GetArguments()[0];
        }

        asCQualType HostType(const char* Name, bool Handle = false)
        {
            auto* Info = Host.FindType(Name);
            if (!Info) return {};
            auto Type = asCDataType::CreateType(Info, false);
            if (Handle && Type.MakeHandle(true) < 0) return {};
            return asCallAssessment::QualTypeFromHost(Context, Type);
        }

        asCQualType SubclassType()
        {
            auto* Info = Host.FindType("TSubclassOf");
            if (!Info) return {};
            auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
            asSStableTypeUseDescriptor Use;
            Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Info->GetStableKey();
            asSStableKey BareKey, InstanceKey, ArgumentKey;
            if (Registry.InternTypeUse(Use, BareKey) != asETypeIdentityStatus::Succeeded
                || Object.GetStableIdentity(Registry, ArgumentKey) != asETypeIdentityStatus::Succeeded) return {};
            Use.Arguments.Add(ArgumentKey);
            if (Registry.InternTypeUse(Use, InstanceKey) != asETypeIdentityStatus::Succeeded) return {};
            auto* Type = Context.GetGenericType(Context.GetNominalType(Info->GetStableKey(), BareKey), {Object}, InstanceKey);
            asCQualType Result; asCQualType::TryCreate(Type, asETypeQualifiers::None, Result); return Result;
        }

        bool Add(const FString& Name, K Kind, asCQualType Return, TArray<asCQualType> Parameters = {},
            TArray<FString> Names = {}, TArray<M> Modes = {}, bool Const = false, bool Implicit = false)
        {
            asSExternalCallable Declaration;
            if (!Template || !DescribeNativeContainerFunction(Context, Template->GetDeclarationIdentity(),
                Generic.GetStableIdentity(), TCHAR_TO_UTF8(*Name), Kind, Return, MoveTemp(Parameters),
                MoveTemp(Names), MoveTemp(Modes), Const, Declaration, Implicit)) return false;
            Out.Add(MoveTemp(Declaration)); return true;
        }
    };
}

bool DescribeNativeSubclassInstance(asCASTContext& Context, const asCDefinitions& Host,
    const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
{
    FReferenceDeclarations D(Context, Host, Generic, Out);
    const auto Class = D.HostType("UClass", true);
    asCQualType HashType;
    asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::UInt32), asETypeQualifiers::None, HashType);
    if (!D.Template || !Class.IsValid()) return false;
    const bool bBound = D.Add(D.Descriptor.Name, K::Constructor, D.Void)
        && D.Add(D.Descriptor.Name, K::Constructor, D.Void, {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In})
        && D.Add(D.Descriptor.Name, K::Constructor, D.Void, {Class}, {TEXT("Class")}, {M::Value}, false, true)
        && D.Add(TEXT("~TSubclassOf"), K::Destructor, D.Void)
        && D.Add(TEXT("opAssign"), K::Method, Qualify(D.Self, Ref), {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In})
        && D.Add(TEXT("opAssign"), K::Method, D.Void, {Class}, {TEXT("Class")}, {M::Value})
        && D.Add(TEXT("Get"), K::Method, Class, {}, {}, {}, true)
        && D.Add(TEXT("GetDefaultObject"), K::Method, D.Object, {}, {}, {}, true)
        && D.Add(TEXT("opImplCast"), K::Method, Class, {}, {}, {}, true)
        && D.Add(TEXT("opImplConv"), K::Method, Class, {}, {}, {}, true)
        && D.Add(TEXT("GetHash"), K::Method, HashType, {}, {}, {}, true)
        && D.Add(TEXT("IsValid"), K::Method, D.Bool, {}, {}, {}, true)
        && D.Add(TEXT("IsChildOf"), K::Method, D.Bool, {Class}, {TEXT("Other")}, {M::Value}, true)
        && D.Add(TEXT("opEquals"), K::Method, D.Bool, {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In}, true)
        && D.Add(TEXT("opEquals"), K::Method, D.Bool, {Class}, {TEXT("Other")}, {M::Value}, true);
    if (!bBound) return false;
    const auto String = D.HostType("FString", false);
    return !String.IsValid() || D.Add(TEXT("opAdd_r"), K::Method, String, {Qualify(String, ConstRef)}, {TEXT("Prefix")}, {M::In}, true);

}

bool DescribeNativeWeakReferenceInstance(asCASTContext& Context, const asCDefinitions& Host,
    const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
{
    FReferenceDeclarations D(Context, Host, Generic, Out);
    if (!D.Template) return false;
    return D.Add(D.Descriptor.Name, K::Constructor, D.Void)
        && D.Add(D.Descriptor.Name, K::Constructor, D.Void, {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In})
        && D.Add(D.Descriptor.Name, K::Constructor, D.Void, {D.Object}, {TEXT("Object")}, {M::Value}, false, true)
        && D.Add(TEXT("~WeakReference"), K::Destructor, D.Void)
        && D.Add(TEXT("opAssign"), K::Method, Qualify(D.Self, Ref), {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In})
        && D.Add(TEXT("opAssign"), K::Method, Qualify(D.Self, Ref), {D.Object}, {TEXT("Object")}, {M::Value})
        && D.Add(TEXT("opEquals"), K::Method, D.Bool, {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In}, true)
        && D.Add(TEXT("opEquals"), K::Method, D.Bool, {D.Object}, {TEXT("Object")}, {M::Value}, true)
        && D.Add(TEXT("Get"), K::Method, D.Object, {}, {}, {}, true)
        && D.Add(TEXT("IsValid"), K::Method, D.Bool, {}, {}, {}, true)
        && D.Add(TEXT("IsStale"), K::Method, D.Bool, {}, {}, {}, true)
        && D.Add(TEXT("IsExplicitlyNull"), K::Method, D.Bool, {}, {}, {}, true);
}

bool DescribeNativeSoftReferenceInstance(asCASTContext& Context, const asCDefinitions& Host,
    const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
{
    FReferenceDeclarations D(Context, Host, Generic, Out);
    if (!D.Template) return false;
    const bool ClassReference = D.Descriptor.Name == TEXT("TSoftClassPtr");
    const auto Path = D.HostType("FSoftObjectPath"), String = D.HostType("FString");
    const auto Object = ClassReference ? D.HostType("UClass", true) : D.Object;
    const auto OnLoaded = D.HostType(ClassReference ? "FOnSoftClassLoaded" : "FOnSoftObjectLoaded");
    const auto GetReturn = ClassReference ? D.SubclassType() : D.Object;
    if (!Path.IsValid() || !String.IsValid() || !Object.IsValid() || !OnLoaded.IsValid() || !GetReturn.IsValid()) return false;
    return D.Add(D.Descriptor.Name, K::Constructor, D.Void)
        && D.Add(D.Descriptor.Name, K::Constructor, D.Void, {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In})
        && D.Add(D.Descriptor.Name, K::Constructor, D.Void, {Qualify(Path, ConstRef)}, {TEXT("Path")}, {M::In})
        && D.Add(D.Descriptor.Name, K::Constructor, D.Void, {Object}, {TEXT("Object")}, {M::Value}, false, true)
        && D.Add(TEXT("~SoftReference"), K::Destructor, D.Void)
        && D.Add(TEXT("opAssign"), K::Method, Qualify(D.Self, Ref), {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In})
        && D.Add(TEXT("opAssign"), K::Method, Qualify(D.Self, Ref), {Qualify(Path, ConstRef)}, {TEXT("Path")}, {M::In})
        && D.Add(TEXT("opAssign"), K::Method, Qualify(D.Self, Ref), {Object}, {TEXT("Object")}, {M::Value})
        && D.Add(TEXT("opEquals"), K::Method, D.Bool, {Qualify(D.Self, ConstRef)}, {TEXT("Other")}, {M::In}, true)
        && D.Add(TEXT("opEquals"), K::Method, D.Bool, {Object}, {TEXT("Object")}, {M::Value}, true)
        && D.Add(TEXT("ToString"), K::Method, String, {}, {}, {}, true)
        && D.Add(TEXT("ToSoftObjectPath"), K::Method, Path, {}, {}, {}, true)
        && D.Add(TEXT("GetLongPackageName"), K::Method, String, {}, {}, {}, true)
        && D.Add(TEXT("GetAssetName"), K::Method, String, {}, {}, {}, true)
        && D.Add(TEXT("IsValid"), K::Method, D.Bool, {}, {}, {}, true)
        && D.Add(TEXT("IsPending"), K::Method, D.Bool, {}, {}, {}, true)
        && D.Add(TEXT("IsNull"), K::Method, D.Bool, {}, {}, {}, true)
        && D.Add(TEXT("Reset"), K::Method, D.Void)
        && D.Add(TEXT("LoadAsync"), K::Method, D.Void, {Qualify(OnLoaded, ConstRef)}, {TEXT("OnLoaded")}, {M::In}, true)
#if WITH_EDITOR
        && (ClassReference || D.Add(TEXT("EditorOnlyLoadSynchronous"), K::Method, GetReturn, {}, {}, {}, true))
#endif
        && D.Add(TEXT("Get"), K::Method, GetReturn, {}, {}, {}, true);
}
}
