#include "Binds/Bind_TObjectPtr_Native.h"
#include "Binds/Bind_NativeReferenceDeclarations.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"
#include "UObject/Object.h"
#include "UObject/ObjectPtr.h"

namespace UE::Angelscript::Private
{
namespace NativeObjectPointer
{
    using FValue = TObjectPtr<UObject>;
    FValue& Self(asIScriptGeneric* Call) { return *static_cast<FValue*>(Call->GetObject()); }
    void Construct(asIScriptGeneric* Call) { new(Call->GetObject()) FValue(nullptr); }
    void Copy(asIScriptGeneric* Call) { new(Call->GetObject()) FValue(*static_cast<const FValue*>(Call->GetArgAddress(0))); }
    void Destroy(asIScriptGeneric* Call) { Self(Call).~FValue(); }
    void FromObject(asIScriptGeneric* Call) { new(Call->GetObject()) FValue(static_cast<UObject*>(Call->GetArgObject(0))); }
    void Assign(asIScriptGeneric* Call) { Self(Call) = *static_cast<const FValue*>(Call->GetArgAddress(0)); Call->SetReturnAddress(&Self(Call)); }
    void AssignObject(asIScriptGeneric* Call) { Self(Call) = static_cast<UObject*>(Call->GetArgObject(0)); Call->SetReturnAddress(&Self(Call)); }
    void Get(asIScriptGeneric* Call) { Call->SetReturnObject(Self(Call).Get()); }
    void Equals(asIScriptGeneric* Call) { Call->SetReturnByte(Self(Call) == *static_cast<const FValue*>(Call->GetArgAddress(0))); }
    void EqualsObject(asIScriptGeneric* Call) { Call->SetReturnByte(Self(Call).Get() == static_cast<UObject*>(Call->GetArgObject(0))); }
}

bool DescribeNativeObjectPointerInstance(asCASTContext& Context, const asCDefinitions&, const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
{
    const auto* Template = dyn_cast<asCNominalType>(Generic.GetTemplateType());
    if (!Template || Generic.GetArguments().Num() != 1 || !Generic.GetArguments()[0].IsHandle()) return false;
    const auto Q = [](asCQualType Type, asETypeQualifiers Flags)
    { asCQualType Result; asCQualType::TryCreate(Type.GetType(), Type.GetQualifiers() | Flags, Result); return Result; };
    asCQualType Self, Void, Bool;
    asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic), asETypeQualifiers::None, Self);
    asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, Void);
    asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Bool), asETypeQualifiers::None, Bool);
    const auto Object = Generic.GetArguments()[0];
    const auto Ref = asETypeQualifiers::Reference, ConstRef = Ref | asETypeQualifiers::Const;
    using K = asEFunctionIdentityKind; using M = asEParameterPassingMode;
    const auto Add = [&](const char* Name, K Kind, asCQualType Return, TArray<asCQualType> Params,
        TArray<FString> Names, TArray<M> Modes, bool Const = false, bool Implicit = false)
    {
        asSExternalCallable Declaration;
        if (!DescribeNativeContainerFunction(Context, Template->GetDeclarationIdentity(), Generic.GetStableIdentity(),
            Name, Kind, Return, MoveTemp(Params), MoveTemp(Names), MoveTemp(Modes), Const, Declaration, Implicit)) return false;
        Out.Add(MoveTemp(Declaration)); return true;
    };
    return Add("TObjectPtr", K::Constructor, Void, {}, {}, {})
        && Add("TObjectPtr", K::Constructor, Void, {Q(Self, ConstRef)}, {TEXT("Other")}, {M::In})
        && Add("TObjectPtr", K::Constructor, Void, {Object}, {TEXT("Object")}, {M::Value}, false, true)
        && Add("~TObjectPtr", K::Destructor, Void, {}, {}, {})
        && Add("opAssign", K::Method, Q(Self, Ref), {Q(Self, ConstRef)}, {TEXT("Other")}, {M::In})
        && Add("opAssign", K::Method, Q(Self, Ref), {Object}, {TEXT("Object")}, {M::Value})
        && Add("opEquals", K::Method, Bool, {Q(Self, ConstRef)}, {TEXT("Other")}, {M::In}, true)
        && Add("opEquals", K::Method, Bool, {Object}, {TEXT("Other")}, {M::Value}, true)
        && Add("opImplCast", K::Method, Object, {}, {}, {}, true)
        && Add("opImplConv", K::Method, Object, {}, {}, {}, true)
        && Add("Get", K::Method, Object, {}, {}, {}, true);
}

bool BindNativeObjectPointerInstance(asCDefinitions& Definitions, asCObjectType& Instance)
{
    using namespace NativeObjectPointer;
    if (!Instance.GetTemplateDefinition() || Instance.templateSubTypes.GetLength() != 1) return false;
    auto* Subtype = CastToObjectType(Instance.templateSubTypes[0].GetTypeInfo());
    if (!IsUObjectReferenceType(Subtype)) return false;
    auto Object = asCDataType::CreateType(Subtype, false); Object.MakeHandle(true);
    Object.MakeHandleToConst(Instance.templateSubTypes[0].IsHandleToConst());
    const auto Value = asCDataType::CreateType(&Instance, false);
    auto Reference = Value; Reference.MakeReference(true);
    asSDefinitionParameter Other; Other.Name = "Other"; Other.Type = Reference; Other.Type.MakeReadOnly(true); Other.Flags = asTM_INREF;
    asSDefinitionParameter Input; Input.Name = "Object"; Input.Type = Object;
    asSDefinitionParameter OtherObject = Input; OtherObject.Name = "Other";
    using K = asEFunctionIdentityKind;
    const auto Void = Definitions.Primitive(ttVoid), Bool = Definitions.Primitive(ttBool);
    const auto Add = [&](const char* Name, K Kind, const asCDataType& Return, TConstArrayView<asSDefinitionParameter> Params,
        bool Const, asGENFUNC_t Callback, asEBehaviours Behaviour = asBEHAVE_MAX, bool Implicit = false)
    { return BindNativeContainerFunction(Definitions, Instance, &Instance, Name, Kind, Return, Params, Const, Callback, Behaviour, Implicit); };
    const bool Bound = Add(Instance.GetName(), K::Constructor, Void, {}, false, &Construct, asBEHAVE_CONSTRUCT)
        && Add(Instance.GetName(), K::Constructor, Void, MakeArrayView(&Other, 1), false, &Copy, asBEHAVE_CONSTRUCT)
        && Add(Instance.GetName(), K::Constructor, Void, MakeArrayView(&Input, 1), false, &FromObject, asBEHAVE_CONSTRUCT, true)
        && Add("~TObjectPtr", K::Destructor, Void, {}, false, &Destroy, asBEHAVE_DESTRUCT)
        && Add("opAssign", K::Method, Reference, MakeArrayView(&Other, 1), false, &Assign)
        && Add("opAssign", K::Method, Reference, MakeArrayView(&Input, 1), false, &AssignObject)
        && Add("opEquals", K::Method, Bool, MakeArrayView(&Other, 1), true, &Equals)
        && Add("opEquals", K::Method, Bool, MakeArrayView(&OtherObject, 1), true, &EqualsObject)
        && Add("opImplCast", K::Method, Object, {}, true, &Get)
        && Add("opImplConv", K::Method, Object, {}, true, &Get)
        && Add("Get", K::Method, Object, {}, true, &Get);
    if (!Bound) return false;
    for (auto* Function : Definitions.GetFunctions())
        if (Function->objectType == &Instance && Function->GetDeclarationKind() == K::Constructor && Function->GetParamCount() == 1
            && Function->parameterTypes[0] == Object)
        { Function->traits.SetTrait(asTRAIT_IMPLICITCONSTRUCTOR, true); Instance.hasImplicitConstructors = true; }
    return true;
}
}
