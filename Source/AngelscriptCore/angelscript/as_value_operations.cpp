#include "as_value_operations.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_context.h"
#include "as_vm_object.h"
#include "frontend/AST/as_type_context.h"
#include "HAL/UnrealMemory.h"

BEGIN_AS_NAMESPACE
bool asInitializeValueTypeTag(void* Value,asCObjectType& Type)
{
    if(!Value||!Type.GetDefinitions()) return false;
    if(!Type.GetDefinitions()->HasValueTypeTag(Type)) return true;
    auto& Tag=*static_cast<asSValueTypeTag*>(Value);
    if(Tag.Magic==asSValueTypeTag::MagicValue&&Tag.Type&&Tag.Engine
        &&(Tag.Type==&Type||Tag.Type->DerivesFrom(&Type))) return true;
    auto* Engine=static_cast<asCScriptEngine*>(Type.GetEngine());
    if(Type.GetDefinitions()->GetState()==asEDefinitionState::Retired||!Engine||!Engine->AcquireVmObjectLease())
    {
        if(auto* Context=asGetActiveContext()) Context->SetException("Cannot construct a value from retired definitions.");
        return false;
    }
    Type.AddRef();
    Tag.Magic=asSValueTypeTag::MagicValue; Tag.Type=&Type; Tag.Engine=Engine; return true;
}
void asReleaseValueTypeTag(void* Value)
{
    if(!Value) return;
    auto& Tag=*static_cast<asSValueTypeTag*>(Value);
    if(Tag.Magic!=asSValueTypeTag::MagicValue||!Tag.Type) return;
    auto* Type=Tag.Type; auto* Engine=Tag.Engine;
    Tag.Magic=0; Tag.Type=nullptr; Tag.Engine=nullptr;
    Type->Release();
    if(Engine) Engine->ReleaseVmObjectLease();
}
asCObjectType* asValueTypeFromTag(const void* Value)
{
    if(!Value) return nullptr;
    const auto& Tag=*static_cast<const asSValueTypeTag*>(Value);
    if(Tag.Magic!=asSValueTypeTag::MagicValue||!Tag.Type||!Tag.Type->GetDefinitions()) return nullptr;
    return Tag.Type->GetDefinitions()->HasValueTypeTag(*Tag.Type)?Tag.Type:nullptr;
}
namespace
{
    bool Failed(asCScriptEngine& Engine)
    {
        auto* Context=asGetActiveContext();
        return Context&&Context->GetEngine()==&Engine&&Context->GetState()==asEXECUTION_EXCEPTION;
    }
    bool Fail(asCScriptEngine& Engine,const char* Message)
    {
        if(auto* Context=asGetActiveContext();Context&&Context->GetEngine()==&Engine) Context->SetException(Message);
        return false;
    }
    asCScriptFunction* CopyConstructor(asCObjectType& Type)
    {
        for(asUINT Index=0;Index<Type.metadataBehaviours.GetLength();++Index)
        {
            const auto& Entry=Type.metadataBehaviours[Index];
            if(Entry.kind==asBEHAVE_CONSTRUCT&&Entry.function&&Entry.function->GetParamCount()==1
                &&Entry.function->parameterTypes[0].GetTypeInfo()==&Type) return Entry.function;
        }
        return nullptr;
    }
    asCScriptFunction* Assignment(asCObjectType& Type)
    {
        for(asUINT Index=0;Index<Type.metadataMethods.GetLength();++Index)
        {
            auto* Function=Type.metadataMethods[Index];
            if(Function&&Function->name=="opAssign"&&Function->GetParamCount()==1
                &&Function->parameterTypes[0].GetTypeInfo()==&Type) return Function;
        }
        return nullptr;
    }
    bool Invoke(asCScriptEngine& Engine,asCScriptFunction& Function,void* Destination,const void* Source)
    {
        if(Function.funcType==asFUNC_SYSTEM)
        {
            auto Interface=Engine.AcquireSystemInterface(&Function);
            if(!Interface) return Fail(Engine,"Value operation has no registered native interface.");
#ifndef AS_NO_EXCEPTIONS
            try {
#endif
                Engine.CallObjectMethod(Destination,const_cast<void*>(Source),Interface.get(),&Function);
#ifndef AS_NO_EXCEPTIONS
            } catch(...) {
                if(auto* Context=static_cast<asCContext*>(asGetActiveContext());Context&&Context->GetEngine()==&Engine) Context->HandleAppException();
                return false;
            }
#endif
            return !Failed(Engine);
        }
        if(Function.funcType!=asFUNC_SCRIPT) return Fail(Engine,"Value operation is not executable.");
        auto* Outer=asGetActiveContext();
        auto* Context=Engine.CreateContext();
        if(!Context) return Fail(Engine,"Could not create a source value operation context.");
        int Status=Context->Prepare(&Function);
        if(Status>=0) Status=Context->SetObject(Destination);
        if(Status>=0) Status=Context->SetArgAddress(0,const_cast<void*>(Source));
        if(Status>=0) Status=Context->Execute();
        const FString Message=Status==asEXECUTION_FINISHED?FString():FString::Printf(TEXT("Source value operation failed: %s"),
            Context->GetExceptionString()?UTF8_TO_TCHAR(Context->GetExceptionString()):TEXT("could not prepare or execute"));
        Context->Release();
        if(!Message.IsEmpty()&&Outer&&Outer->GetEngine()==&Engine) Outer->SetException(TCHAR_TO_UTF8(*Message));
        return Status==asEXECUTION_FINISHED;
    }
    void DestroyField(asCScriptEngine& Engine,void* Address,const asCDataType& Type)
    {
        if(auto* Callable=CastToCallableType(Type.GetTypeInfo()))
        {
            if(Callable->GetStorageKind()==asECallableStorage::Compact)
            {
                auto*& Function=*static_cast<asCScriptFunction**>(Address);
                if(Function) { Function->Release(); Function=nullptr; }
            }
            return;
        }
        auto* Object=CastToObjectType(Type.GetTypeInfo());
        if(!Object) return;
        if(Object->GetNativeReferenceStorage().Size) return;
        if(Type.IsObjectHandle()||(Object->flags&asOBJ_REF))
        {
            void*& Held=*static_cast<void**>(Address); void* Previous=Held; Held=nullptr;
            if(Previous) Engine.ReleaseScriptObject(Previous,Object);
        }
        else asVmInvokeDestruct(Address,Object,&Engine);
    }
    bool CopyField(asCScriptEngine& Engine,void* Destination,const void* Source,const asCDataType& Type,bool Construct)
    {
        if(Type.IsReference()) return Fail(Engine,"A source value cannot own a reference field.");
        if(auto* Callable=CastToCallableType(Type.GetTypeInfo()))
        {
            if(Callable->GetStorageKind()!=asECallableStorage::Compact)
                return Fail(Engine,"Source value copy of native delegate storage is not available.");
            auto* Value=*static_cast<asCScriptFunction* const*>(Source);
            if(Value) Value->AddRef();
            if(!Construct) DestroyField(Engine,Destination,Type);
            *static_cast<asCScriptFunction**>(Destination)=Value; return true;
        }
        auto* Object=CastToObjectType(Type.GetTypeInfo());
        if(!Object) { FMemory::Memcpy(Destination,Source,Type.GetSizeInMemoryBytes()); return true; }
        const auto& Storage=Object->GetNativeReferenceStorage();
        if(Storage.Size) { Storage.Write(Destination,Storage.Read(Source,Object),Object); return !Failed(Engine); }
        if(Type.IsObjectHandle())
        {
            void* Value=*static_cast<void* const*>(Source);
            if(Value) Engine.AddRefScriptObject(Value,Object);
            if(!Construct) DestroyField(Engine,Destination,Type);
            *static_cast<void**>(Destination)=Value; return true;
        }
        if(Object->flags&asOBJ_REF) return Fail(Engine,"Source value copy of an owned reference field is not available.");
        return Construct?asCopyConstructValue(Engine,Destination,Source,*Object):asAssignValue(Engine,Destination,Source,*Object);
    }
    bool CopyFields(asCScriptEngine& Engine,void* Destination,const void* Source,asCObjectType& Type)
    {
        FMemory::Memzero(Destination,Type.size);
        if(!asInitializeValueTypeTag(Destination,Type)) return false;
        asUINT Completed=0;
        for(;Completed<Type.properties.GetLength();++Completed)
        {
            auto* Property=Type.properties[Completed];
            if(!Property||!CopyField(Engine,static_cast<char*>(Destination)+Property->byteOffset,
                static_cast<const char*>(Source)+Property->byteOffset,Property->type,true)) break;
        }
        if(Completed==Type.properties.GetLength()) return true;
        while(Completed>0)
        {
            auto* Property=Type.properties[--Completed];
            DestroyField(Engine,static_cast<char*>(Destination)+Property->byteOffset,Property->type);
        }
        if(Type.GetDefinitions()->HasValueTypeTag(Type)) asReleaseValueTypeTag(Destination);
        FMemory::Memzero(Destination,Type.size);
        return false;
    }
    void InitializeTypeTag(asIScriptGeneric* Call)
    {
        auto* Type=static_cast<asCScriptFunction*>(Call->GetFunction())->objectType;
        asInitializeValueTypeTag(Call->GetObject(),*Type);
    }
    void CopyImplicit(asIScriptGeneric* Call)
    {
        auto* Function=static_cast<asCScriptFunction*>(Call->GetFunction());
        CopyFields(*static_cast<asCScriptEngine*>(Call->GetEngine()),Call->GetObject(),Call->GetArgAddress(0),*Function->objectType);
    }
    void AssignImplicit(asIScriptGeneric* Call)
    {
        auto& Engine=*static_cast<asCScriptEngine*>(Call->GetEngine());
        auto& Type=*static_cast<asCScriptFunction*>(Call->GetFunction())->objectType;
        void* Destination=Call->GetObject(); const void* Source=Call->GetArgAddress(0);
        if(Destination!=Source)
            for(asUINT Index=0;Index<Type.properties.GetLength();++Index)
            {
                auto* Property=Type.properties[Index];
                if(!Property||!CopyField(Engine,static_cast<char*>(Destination)+Property->byteOffset,
                    static_cast<const char*>(Source)+Property->byteOffset,Property->type,false)) return;
            }
        Call->SetReturnAddress(Destination);
    }
}

bool asCopyConstructValue(asCScriptEngine& Engine,void* Destination,const void* Source,asCObjectType& Type)
{
    if(!Destination||!Source||Type.size<=0) return Fail(Engine,"Invalid source value copy storage.");
    if(auto* Function=CopyConstructor(Type)) return Invoke(Engine,*Function,Destination,Source);
    if(Type.flags&asOBJ_POD) { FMemory::Memcpy(Destination,Source,Type.size); return true; }
    return Fail(Engine,"Value type has no copy constructor.");
}
bool asAssignValue(asCScriptEngine& Engine,void* Destination,const void* Source,asCObjectType& Type)
{
    if(Destination==Source) return true;
    if(!Destination||!Source||Type.size<=0) return Fail(Engine,"Invalid source value assignment storage.");
    if(auto* Function=Assignment(Type)) return Invoke(Engine,*Function,Destination,Source);
    if(Type.flags&asOBJ_POD) { FMemory::Memcpy(Destination,Source,Type.size); return true; }
    return Fail(Engine,"Value type has no assignment operation.");
}

asEDefinitionResult asInstallImplicitValueOperations(asCDefinitions& Definitions,asCObjectType& Type)
{
    if(!(Type.flags&asOBJ_SCRIPT_OBJECT)||!(Type.flags&asOBJ_VALUE)) return asEDefinitionResult::InvalidArgument;
    auto Context=ConstCastSharedPtr<asCTypeContext>(Definitions.GetIdentityContext()); if(!Context) return asEDefinitionResult::InvalidArgument;
    auto& Registry=Context->GetIdentityRegistry();
    asSNominalTypeDescriptor Owner;
    if(Registry.ResolveNominalType(Type.GetStableKey(),Owner)!=asETypeIdentityStatus::Succeeded) return asEDefinitionResult::InvalidArgument;
    auto Bind=[&](int32 Operation)
    {
        const bool Construct=Operation==0, Init=Operation==2;
        asSFunctionIdentityDescriptor Identity;
        Identity.StableScope=Owner.StableScope; Identity.NamespacePath=Owner.NamespacePath; Identity.Owner=Type.GetStableKey();
        Identity.Kind=Construct?asEFunctionIdentityKind::Constructor:asEFunctionIdentityKind::Method;
        Identity.Name=Init?TEXT("$InitValueTypeTag"):Construct?Owner.Name:TEXT("opAssign");
        Identity.DefinitionModifiers=asEFunctionDefinitionModifiers::Generated;
        asSStableTypeUseDescriptor Parameter; Parameter.Kind=asETypeUseKind::Nominal; Parameter.Declaration=Type.GetStableKey();
        Parameter.Qualifiers=asETypeUseQualifiers::Const|asETypeUseQualifiers::Reference;
        asSStableParameter Source; Source.PassingMode=asEParameterPassingMode::In;
        if(Registry.InternTypeUse(Parameter,Source.Type)!=asETypeIdentityStatus::Succeeded) return asEDefinitionResult::InvalidArgument;
        if(!Init) Identity.Parameters.Add(Source);
        if(Construct||Init)
        {
            if(Context->InternPrimitiveTypeUse(asEPrimitiveType::Void,Identity.ReturnType)!=asETypeIdentityStatus::Succeeded) return asEDefinitionResult::InvalidArgument;
        }
        else
        {
            Parameter.Qualifiers=asETypeUseQualifiers::Reference;
            if(Registry.InternTypeUse(Parameter,Identity.ReturnType)!=asETypeIdentityStatus::Succeeded) return asEDefinitionResult::InvalidArgument;
        }
        asSStableKey Key;
        if(Registry.InternFunction(Identity,Key)!=asETypeIdentityStatus::Succeeded) return asEDefinitionResult::InvalidArgument;
        asCScriptFunction* Function=nullptr;
        asCDataType Return=(Construct||Init)?Definitions.Primitive(ttVoid):asCDataType::CreateType(&Type,false);
        if(!Construct&&!Init) Return.MakeReference(true);
        asSDefinitionParameter Argument; Argument.Name="Source"; Argument.Type=asCDataType::CreateType(&Type,true);
        Argument.Type.MakeReference(true); Argument.Flags=asTM_INREF;
        auto Status=Definitions.CreateFunction(Key,TCHAR_TO_UTF8(*Identity.Name),TCHAR_TO_UTF8(*FString::Join(Owner.NamespacePath,TEXT("::"))),asFUNC_SYSTEM,Function);
        if(Status==asEDefinitionResult::Succeeded) Status=Definitions.DefineFunction(*Function,Return,Init?TConstArrayView<asSDefinitionParameter>{}:MakeArrayView(&Argument,1),&Type);
        if(Status==asEDefinitionResult::Succeeded) Status=Definitions.SetFunctionDeclarationFacts(*Function,Identity.Kind,&Type);
        if(Status==asEDefinitionResult::Succeeded) Status=Definitions.BindNativeFunction(*Function,asFUNCTION(Init?InitializeTypeTag:Construct?CopyImplicit:AssignImplicit),asCALL_GENERIC);
        if(Status==asEDefinitionResult::Succeeded&&Construct) Status=Definitions.AddBehaviour(Type,asBEHAVE_CONSTRUCT,*Function);
        if(Status==asEDefinitionResult::Succeeded) Function->traits.SetTrait(asTRAIT_GENERATED_FUNCTION,true);
        return Status;
    };
    if(Definitions.HasValueTypeTag(Type)) { const auto Status=Bind(2); if(Status!=asEDefinitionResult::Succeeded) return Status; }
    if(!CopyConstructor(Type)) { const auto Status=Bind(0); if(Status!=asEDefinitionResult::Succeeded) return Status; }
    if(!Assignment(Type)) return Bind(1);
    return asEDefinitionResult::Succeeded;
}

asEDefinitionResult asBindImplicitValueOperationForCodec(asCDefinitions& Definitions,asCObjectType& Type,asCScriptFunction& Function)
{
    if(!(Type.flags&asOBJ_SCRIPT_OBJECT)||!(Type.flags&asOBJ_VALUE)) return asEDefinitionResult::InvalidArgument;
    if(Function.name=="$InitValueTypeTag")
        return Definitions.BindNativeFunction(Function,asFUNCTION(InitializeTypeTag),asCALL_GENERIC);
    if(Function.name=="opAssign")
        return Definitions.BindNativeFunction(Function,asFUNCTION(AssignImplicit),asCALL_GENERIC);
    return Definitions.BindNativeFunction(Function,asFUNCTION(CopyImplicit),asCALL_GENERIC);
}
END_AS_NAMESPACE
