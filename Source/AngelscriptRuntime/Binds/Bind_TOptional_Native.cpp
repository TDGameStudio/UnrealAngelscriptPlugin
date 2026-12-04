#include "Binds/Bind_TOptional_Native.h"
#include "Binds/Bind_NativeContainerFunctions.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "as_vm_object.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"

namespace UE::Angelscript::Private
{
namespace NativeOptionalBinding
{
    bool Failed(asCScriptEngine& Engine)
    {
        if(auto* Tld=asCThreadManager::GetLocalData();Tld&&Tld->activeExecution&&Tld->activeExecution->jitEngine==&Engine&&Tld->activeExecution->bExceptionThrown)return true;
        const asIScriptContext* Context=asGetActiveContext();
        return Context&&Context->GetEngine()==&Engine&&Context->GetState()==asEXECUTION_EXCEPTION;
    }
    bool Fail(asCScriptEngine& Engine,const char* Message)
    {
        if(auto* Tld=asCThreadManager::GetLocalData();Tld&&Tld->activeExecution&&Tld->activeExecution->jitEngine==&Engine)
        {
            FAngelscriptEngine::Throw(Message);
            return false;
        }
        if(asIScriptContext* Context=asGetActiveContext();Context&&Context->GetEngine()==&Engine)Context->SetException(Message);
        return false;
    }
    struct FOperations
    {
        asCDataType Element;
        asCObjectType* Object=nullptr;
        const asSNativeReferenceStorage* NativeReference=nullptr;
        int32 Size=0;
        uint32 Alignment=1;
        bool Handle=false;

        bool IsSet(const void* Address) const {return *static_cast<const bool*>(static_cast<const void*>(static_cast<const uint8*>(Address)+Size));}
        void Mark(void* Address,bool Value) const {*reinterpret_cast<bool*>(static_cast<uint8*>(Address)+Size)=Value;}
        void* ReadHandle(void* Address) const {return NativeReference?NativeReference->Read(Address,Object):*static_cast<void**>(Address);}
        bool Copy(asCScriptEngine& Engine,void* Destination,void* Source,bool NativeSource) const
        {
            if(Handle)
            {
                // A native handle reference may return no address for a null object.
                void* Value = nullptr;
                if (Source) Value = NativeSource ? ReadHandle(Source) : *static_cast<void**>(Source);
                FMemory::Memzero(Destination,Size);
                if(NativeReference)NativeReference->Write(Destination,Value,Object);else *static_cast<void**>(Destination)=Value;
                Engine.AddRefScriptObject(Value,Object);return !Failed(Engine);
            }
            if(!Object||(Object->flags&asOBJ_POD)){FMemory::Memcpy(Destination,Source,Size);return true;}
            Engine.ConstructScriptObjectCopy(Destination,Source,Object);
            return !Failed(Engine);
        }
        void Destroy(asCScriptEngine& Engine,void* Address) const
        {
            if(Handle){void* Value=ReadHandle(Address);FMemory::Memzero(Address,Size);Engine.ReleaseScriptObject(Value,Object);}
            else if(Object)asVmInvokeDestruct(Address,Object,&Engine);
        }
        void Reset(asCScriptEngine& Engine,void* Address) const
        {
            if(!IsSet(Address))return;
            Mark(Address,false);
            Destroy(Engine,Address);
        }
        bool Set(asCScriptEngine& Engine,void* Address,void* Value,bool NativeSource) const
        {
            if(Address==Value&&IsSet(Address))return true;
            // Build the replacement before releasing a possibly aliased current value.
            void* CopyValue=FMemory::Malloc(Size,Alignment);
            if(!CopyValue)return Fail(Engine,"Could not allocate optional replacement storage.");
            if(!Copy(Engine,CopyValue,Value,NativeSource)){FMemory::Free(CopyValue);return false;}
            Reset(Engine,Address);
            if(Failed(Engine)){Destroy(Engine,CopyValue);FMemory::Free(CopyValue);return false;}
            // Transfer the complete relocatable native value, preserving one owner.
            FMemory::Memcpy(Address,CopyValue,Size);FMemory::Free(CopyValue);Mark(Address,true);return true;
        }
        bool Assign(asCScriptEngine& Engine,void* Address,void* Other) const
        {
            if(Address==Other)return true;
            if(IsSet(Other))return Set(Engine,Address,Other,true);
            Reset(Engine,Address);return !Failed(Engine);
        }

        bool Equals(asCScriptEngine& Engine, void* Left, void* Right) const
        {
            if (!Right || IsSet(Left) != IsSet(Right)) return false;
            if (!IsSet(Left)) return true;
            if (Handle) return ReadHandle(Left) == ReadHandle(Right);

            // Use the same reflected value comparison as the retained optional binding.
            auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(&Engine);
            if (!Owner) return false;
            FAngelscriptEngineScope Scope(*Owner);
            const auto Usage = FAngelscriptTypeUsage::FromTypeId(Engine.GetTypeIdFromDataType(Element));
            return Usage.CanCompare() && Usage.IsValueEqual(Left, Right);
        }
    };
    FOperations& Ops(asIScriptGeneric* Call){return *static_cast<FOperations*>(Call->GetAuxiliary());}
    asCScriptEngine& Engine(asIScriptGeneric* Call){return *static_cast<asCScriptEngine*>(Call->GetEngine());}
    void Construct(asIScriptGeneric* Call){Ops(Call).Mark(Call->GetObject(),false);}
    void CopyConstruct(asIScriptGeneric* Call){Construct(Call);Ops(Call).Assign(Engine(Call),Call->GetObject(),Call->GetArgAddress(0));}
    void ValueConstruct(asIScriptGeneric* Call){Construct(Call);Ops(Call).Set(Engine(Call),Call->GetObject(),Call->GetArgAddress(0),false);}
    void Destruct(asIScriptGeneric* Call){Ops(Call).Reset(Engine(Call),Call->GetObject());}
    void Assign(asIScriptGeneric* Call){if(Ops(Call).Assign(Engine(Call),Call->GetObject(),Call->GetArgAddress(0)))Call->SetReturnAddress(Call->GetObject());}
    void AssignValue(asIScriptGeneric* Call){if(Ops(Call).Set(Engine(Call),Call->GetObject(),Call->GetArgAddress(0),false))Call->SetReturnAddress(Call->GetObject());}
    void Equals(asIScriptGeneric* Call)
    {
        Call->SetReturnByte(Ops(Call).Equals(Engine(Call), Call->GetObject(), Call->GetArgAddress(0)) ? 1 : 0);
    }
    void Set(asIScriptGeneric* Call){Ops(Call).Set(Engine(Call),Call->GetObject(),Call->GetArgAddress(0),false);}
    void IsSet(asIScriptGeneric* Call){Call->SetReturnByte(Ops(Call).IsSet(Call->GetObject())?1:0);}
    void Reset(asIScriptGeneric* Call){Ops(Call).Reset(Engine(Call),Call->GetObject());}
    void GetValue(asIScriptGeneric* Call)
    {
        if(!Ops(Call).IsSet(Call->GetObject())){Fail(Engine(Call),"GetValue() called on Optional when not set! Check the optional with IsSet() first.");return;}
        Call->SetReturnAddress(Call->GetObject());
    }
    void Get(asIScriptGeneric* Call){Call->SetReturnAddress(Ops(Call).IsSet(Call->GetObject())?Call->GetObject():Call->GetArgAddress(0));}
    void EnumReferences(asIScriptGeneric* Call)
    {
        if(!Ops(Call).IsSet(Call->GetObject())||!Ops(Call).Object)return;
        if(Ops(Call).Handle)Engine(Call).GCEnumCallback(Ops(Call).ReadHandle(Call->GetObject()));
        else asVmEnumValueReferences(Call->GetObject(),Ops(Call).Object,&Engine(Call));
    }
    void ReleaseReferences(asIScriptGeneric* Call){Ops(Call).Reset(Engine(Call),Call->GetObject());}
}

bool DescribeNativeOptionalInstance(asCASTContext& Context, const asCDefinitions&,const asCGenericType& Generic,TArray<asSExternalCallable>& Out)
{
    const auto* Template=dyn_cast<asCNominalType>(Generic.GetTemplateType());if(!Template||Generic.GetArguments().Num()!=1)return false;
    const auto Qualify=[](asCQualType Type,asETypeQualifiers Flags){asCQualType Result;asCQualType::TryCreate(Type.GetType(),Type.GetQualifiers()|Flags,Result);return Result;};
    asCQualType Optional,Void,Bool;
    asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic),asETypeQualifiers::None,Optional);
    asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void),asETypeQualifiers::None,Void);
    asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Bool),asETypeQualifiers::None,Bool);
    const auto Ref=asETypeQualifiers::Reference,ConstRef=Ref|asETypeQualifiers::Const;const auto Element=Generic.GetArguments()[0];
    const auto Add=[&](const char* Name,asEFunctionIdentityKind Kind,asCQualType Return,TArray<asCQualType> Parameters,TArray<FString> Names,TArray<asEParameterPassingMode> Modes,bool Const=false)
    {
        asSExternalCallable Declaration;
        if(!DescribeNativeContainerFunction(Context,Template->GetDeclarationIdentity(),Generic.GetStableIdentity(),Name,Kind,Return,MoveTemp(Parameters),MoveTemp(Names),MoveTemp(Modes),Const,Declaration))return false;
        Out.Add(MoveTemp(Declaration));return true;
    };
    using K=asEFunctionIdentityKind;using M=asEParameterPassingMode;
    return Add("TOptional",K::Constructor,Void,{},{},{})
        &&Add("TOptional",K::Constructor,Void,{Qualify(Optional,ConstRef)},{TEXT("Other")},{M::In})
        &&Add("TOptional",K::Constructor,Void,{Qualify(Element,ConstRef)},{TEXT("Value")},{M::In})
        &&Add("~TOptional",K::Destructor,Void,{},{},{})
        &&Add("opAssign",K::Method,Qualify(Optional,Ref),{Qualify(Optional,ConstRef)},{TEXT("Other")},{M::In})
        &&Add("opAssign",K::Method,Qualify(Optional,Ref),{Qualify(Element,ConstRef)},{TEXT("Value")},{M::In})
        &&Add("opEquals",K::Method,Bool,{Qualify(Optional,ConstRef)},{TEXT("Other")},{M::In},true)
        &&Add("IsSet",K::Method,Bool,{},{},{},true)
        &&Add("Set",K::Method,Void,{Qualify(Element,ConstRef)},{TEXT("Value")},{M::In},true)
        &&Add("GetValue",K::Method,Qualify(Element,Ref),{},{},{})
        &&Add("GetValue",K::Method,Qualify(Element,ConstRef),{},{},{},true)
        &&Add("Get",K::Method,Qualify(Element,ConstRef),{Qualify(Element,ConstRef)},{TEXT("DefaultValue")},{M::In},true)
        &&Add("Reset",K::Method,Void,{},{},{});
}

bool BindNativeOptionalInstance(asCDefinitions& Definitions,asCObjectType& Instance)
{
    using namespace NativeOptionalBinding;
    if(Instance.templateSubTypes.GetLength()!=1||!Instance.GetTemplateDefinition())return false;
    auto Operations=MakeShared<FOperations,ESPMode::ThreadSafe>();Operations->Element=Instance.templateSubTypes[0];Operations->Object=CastToObjectType(Operations->Element.GetTypeInfo());
    Operations->Handle=Operations->Element.IsObjectHandle()||(Operations->Object&&(Operations->Object->flags&asOBJ_REF));
    if(Operations->Object&&Operations->Handle&&Operations->Object->GetNativeReferenceStorage().Size)Operations->NativeReference=&Operations->Object->GetNativeReferenceStorage();
    asUINT Size=0,Alignment=0;
    if(Operations->NativeReference){Size=Operations->NativeReference->Size;Alignment=Operations->NativeReference->Alignment;}
    else if(Operations->Object&&!Operations->Handle&&Operations->Object->GetDefinitions()->TryGetNativeLayout(*Operations->Object,Size,Alignment)){}
    else {Size=Operations->Handle?sizeof(void*):Operations->Element.GetSizeInMemoryBytes();Alignment=Operations->Handle?alignof(void*):Operations->Object?Operations->Object->alignment:FMath::Min<asUINT>(Size,8);}
    if(!Size||!Alignment||Size>=MAX_int32||Operations->Element.IsReference()||Operations->Element.IsReadOnly()||(Operations->Element.GetTypeInfo()&&!Operations->Object&&!Operations->Element.IsEnumType()))return false;
    Operations->Size=Size;Operations->Alignment=Alignment;
    const uint64 Total=Align(static_cast<uint64>(Size)+1,static_cast<uint64>(Alignment));if(Total>MAX_int32)return false;
    if(Definitions.SetNativeLayout(Instance,static_cast<asUINT>(Total),Alignment)!=asEDefinitionResult::Succeeded||Definitions.RetainNativeResource(Operations)!=asEDefinitionResult::Succeeded)return false;
    asCDataType Optional=asCDataType::CreateType(&Instance,false),OptionalRef=Optional;OptionalRef.MakeReference(true);
    asSDefinitionParameter Other;Other.Name="Other";Other.Type=OptionalRef;Other.Type.MakeReadOnly(true);Other.Flags=asTM_INREF;
    asSDefinitionParameter Value;Value.Name="Value";Value.Type=Operations->Element;Value.Type.MakeReference(true);Value.Type.MakeReadOnly(true);Value.Flags=asTM_INREF;
    asSDefinitionParameter Default=Value;Default.Name="DefaultValue";
    asCDataType ElementRef=Operations->Element;ElementRef.MakeReference(true);asCDataType ConstElementRef=ElementRef;ConstElementRef.MakeReadOnly(true);
    using K=asEFunctionIdentityKind;const auto Void=Definitions.Primitive(ttVoid);
    if(Operations->Object&&((Operations->Handle&&!(Operations->Object->flags&asOBJ_NOCOUNT))||(Operations->Object->flags&asOBJ_GC)))
    {
        Instance.flags|=asOBJ_GC;
        if(!BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"__gcEnumReferences",K::Behaviour,Void,{},false,&EnumReferences,asBEHAVE_ENUMREFS)
            ||!BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"__gcReleaseReferences",K::Behaviour,Void,{},false,&ReleaseReferences,asBEHAVE_RELEASEREFS))return false;
    }
    return BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),Instance.GetName(),K::Constructor,Void,{},false,&Construct,asBEHAVE_CONSTRUCT)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),Instance.GetName(),K::Constructor,Void,MakeArrayView(&Other,1),false,&CopyConstruct,asBEHAVE_CONSTRUCT)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),Instance.GetName(),K::Constructor,Void,MakeArrayView(&Value,1),false,&ValueConstruct,asBEHAVE_CONSTRUCT)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"~TOptional",K::Destructor,Void,{},false,&Destruct,asBEHAVE_DESTRUCT)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"opAssign",K::Method,OptionalRef,MakeArrayView(&Other,1),false,&Assign)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"opAssign",K::Method,OptionalRef,MakeArrayView(&Value,1),false,&AssignValue)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"opEquals",K::Method,Definitions.Primitive(ttBool),MakeArrayView(&Other,1),true,&Equals)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"IsSet",K::Method,Definitions.Primitive(ttBool),{},true,&IsSet)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"Set",K::Method,Void,MakeArrayView(&Value,1),true,&Set)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"GetValue",K::Method,ElementRef,{},false,&GetValue)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"GetValue",K::Method,ConstElementRef,{},true,&GetValue)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"Get",K::Method,ConstElementRef,MakeArrayView(&Default,1),true,&Get)
        &&BindNativeContainerFunction(Definitions,Instance,&Operations.Get(),"Reset",K::Method,Void,{},false,&Reset);
}
}
