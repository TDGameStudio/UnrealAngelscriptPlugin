#include "Binds/Bind_ReferenceValues_Native.h"
#include "Binds/Bind_NativeContainerFunctions.h"
#include "Binds/Bind_TSoftObjectPtr.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_type_context.h"
#include "UObject/WeakObjectPtr.h"

namespace UE::Angelscript::Private
{
namespace NativeReferenceValues
{
    asCObjectType& Owner(asIScriptGeneric* Call){return *static_cast<asCObjectType*>(Call->GetAuxiliary());}
    UClass* SubtypeClass(asIScriptGeneric* Call){auto* Type=Owner(Call).GetSubType(0);return Type?static_cast<UClass*>(Type->GetUserData()):nullptr;}
    UObject* TypedObject(asIScriptGeneric* Call,UObject* Object)
    {
        UClass* Class=SubtypeClass(Call);return Object&&Class&&Object->IsA(Class)?Object:nullptr;
    }
    void MarkImplicitConstructors(asCDefinitions& Definitions,asCObjectType& Instance,asCTypeInfo* Source)
    {
        for(auto* Function:Definitions.GetFunctions())
            if(Function->objectType==&Instance&&Function->GetDeclarationKind()==asEFunctionIdentityKind::Constructor&&Function->GetParamCount()==1&&Function->parameterTypes[0].GetTypeInfo()==Source)
            {Function->traits.SetTrait(asTRAIT_IMPLICITCONSTRUCTOR,true);Instance.hasImplicitConstructors=true;}
    }
    asSDefinitionParameter Parameter(const char* Name,asCDataType Type,bool bIn=false)
    {asSDefinitionParameter P;P.Name=Name;P.Type=Type;if(bIn){P.Type.MakeReadOnly(true);P.Type.MakeReference(true);P.Flags=asTM_INREF;}return P;}
    asCDataType Handle(asCTypeInfo* Type){auto Result=asCDataType::CreateType(Type,false);Result.MakeHandle(true);return Result;}
    bool HasReferenceSubtype(asCObjectType& Instance)
    {return Instance.templateSubTypes.GetLength()==1&&Instance.GetTemplateDefinition()&&Instance.templateSubTypes[0].GetTypeInfo()&&(Instance.templateSubTypes[0].GetTypeInfo()->GetFlags()&asOBJ_REF)!=0;}

	asCObjectType* SubclassType(asCDefinitions& Definitions, asCObjectType& Array)
	{
		auto* Root = Array.GetTemplateDefinition()->GetDefinitions();
		auto* Template = CastToObjectType(Root->FindType("TSubclassOf"));
		if (!Template) return nullptr;
		const auto Arguments = MakeArrayView(Array.templateSubTypes.AddressOf(), int32(Array.templateSubTypes.GetLength()));
		TArray<asCDefinitions*> Pending{&Definitions}; TSet<asCDefinitions*> Visited;
		while (!Pending.IsEmpty())
		{
			auto* Set = Pending.Pop(EAllowShrinking::No); if (Visited.Contains(Set)) continue; Visited.Add(Set);
			if (auto* Existing = Set->FindTemplateInstance(Template, Arguments)) return Existing;
			Pending.Append(Set->GetDependencies());
		}
		auto Context = ConstCastSharedPtr<asCTypeContext>(Definitions.GetIdentityContext()); if (!Context) return nullptr;
		auto& Registry = Context->GetIdentityRegistry(); asSStableTypeUseDescriptor Use; Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Template->GetStableKey();
		asCASTContext Types{asCSourceManager(), Context.ToSharedRef()};
		for (const auto& Argument : Arguments) { asSStableKey Key; if (asCallAssessment::QualTypeFromHost(Types, Argument).GetStableIdentity(Registry, Key) != asETypeIdentityStatus::Succeeded) return nullptr; Use.Arguments.Add(Key); }
		asSStableKey Key; if (Registry.InternTypeUse(Use, Key) != asETypeIdentityStatus::Succeeded) return nullptr;
		asCObjectType* Result = nullptr;
		if (Root == &Definitions)
			return Definitions.CreateHostTemplateInstance(*Template, Key, Arguments, Result) == asEDefinitionResult::Succeeded ? Result : nullptr;
		bool bMutableArgument = false; for (const auto& Argument : Arguments) if (auto* Type = Argument.GetTypeInfo(); Type && !Type->GetDefinitions()->IsFrozen()) bMutableArgument = true;
		if (bMutableArgument)
			return Definitions.CreateTemplateInstance(*Template, Key, Arguments, Result) == asEDefinitionResult::Succeeded ? Result : nullptr;
		asCDefinitionGraphLease Graph;
		if (Root->MaterializeNativeTemplate(*Template, Key, Arguments, Graph, Definitions.GetIdentityContext()) != asEDefinitionResult::Succeeded || !Graph
			|| Definitions.AddDependency(Graph.Get()) != asEDefinitionResult::Succeeded
			|| Definitions.RetainNativeResource(MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(Graph)) != asEDefinitionResult::Succeeded) return nullptr;
		return CastToObjectType(Graph->FindType(Key));
	}


    FSoftObjectPtr& Soft(asIScriptGeneric* Call){return *static_cast<FSoftObjectPtr*>(Call->GetObject());}
    void SoftDefault(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::ConstructDefault(&Soft(Call));}
    void SoftCopy(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::CopyConstruct(&Soft(Call),*static_cast<FSoftObjectPtr*>(Call->GetArgAddress(0)));}
    void SoftDestroy(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::Destruct(&Soft(Call));}
    void SoftFromPath(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::ConstructFromPath(&Soft(Call),*static_cast<FSoftObjectPath*>(Call->GetArgAddress(0)));}
    void SoftFromObject(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::ConstructFromObject(&Soft(Call),static_cast<UObject*>(Call->GetArgObject(0)));}
    void SoftAssign(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::AssignOther(&Soft(Call),*static_cast<FSoftObjectPtr*>(Call->GetArgAddress(0)));Call->SetReturnAddress(&Soft(Call));}
    void SoftAssignPath(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::AssignPath(&Soft(Call),*static_cast<FSoftObjectPath*>(Call->GetArgAddress(0)));Call->SetReturnAddress(&Soft(Call));}
    void SoftAssignObject(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::AssignObject(&Soft(Call),static_cast<UObject*>(Call->GetArgObject(0)));Call->SetReturnAddress(&Soft(Call));}
    void SoftAssignClass(asIScriptGeneric* Call){FAngelscriptTSoftObjectPtrBinds::AssignClass(&Soft(Call),static_cast<UClass*>(Call->GetArgObject(0)));Call->SetReturnAddress(&Soft(Call));}
    void SoftEquals(asIScriptGeneric* Call){Call->SetReturnByte(FAngelscriptTSoftObjectPtrBinds::EqualsOther(&Soft(Call),*static_cast<FSoftObjectPtr*>(Call->GetArgAddress(0)))?1:0);}
    void SoftEqualsObject(asIScriptGeneric* Call){Call->SetReturnByte(FAngelscriptTSoftObjectPtrBinds::EqualsObject(&Soft(Call),static_cast<UObject*>(Call->GetArgObject(0)))?1:0);}
    void SoftString(asIScriptGeneric* Call){new(Call->GetAddressOfReturnLocation()) FString(FAngelscriptTSoftObjectPtrBinds::ToString(&Soft(Call)));}
    void SoftPath(asIScriptGeneric* Call){new(Call->GetAddressOfReturnLocation()) FSoftObjectPath(Soft(Call).ToSoftObjectPath());}
    void SoftPackage(asIScriptGeneric* Call){new(Call->GetAddressOfReturnLocation()) FString(Soft(Call).GetLongPackageName());}
    void SoftAsset(asIScriptGeneric* Call){new(Call->GetAddressOfReturnLocation()) FString(Soft(Call).GetAssetName());}
    void SoftValid(asIScriptGeneric* Call){Call->SetReturnByte(Soft(Call).IsValid()?1:0);}
    void SoftPending(asIScriptGeneric* Call){Call->SetReturnByte(Soft(Call).IsPending()?1:0);}
    void SoftNull(asIScriptGeneric* Call){Call->SetReturnByte(Soft(Call).IsNull()?1:0);}
    void SoftReset(asIScriptGeneric* Call){Soft(Call).Reset();}
    void SoftGet(asIScriptGeneric* Call){Call->SetReturnObject(TypedObject(Call,Soft(Call).Get()));}
#if WITH_EDITOR
    void SoftEditorOnlyLoadSynchronous(asIScriptGeneric* Call){Call->SetReturnObject(TypedObject(Call,FAngelscriptTSoftObjectPtrBinds::EditorOnlyLoadSynchronous(&Soft(Call))));}
#endif
    void SoftClassGet(asIScriptGeneric* Call)
    {
        auto* Class=Cast<UClass>(Soft(Call).Get());auto* Base=SubtypeClass(Call);
        new(Call->GetAddressOfReturnLocation()) TSubclassOf<UObject>(Class&&Base&&Class->IsChildOf(Base)?Class:nullptr);
    }

    void SoftObjectLoadAsync(asIScriptGeneric* Call)
    {
        const auto& OnLoaded = *static_cast<const FOnSoftObjectLoaded*>(Call->GetArgAddress(0));
        FAngelscriptTSoftObjectPtrBinds::LoadObjectAsyncForClass(&Soft(Call), OnLoaded, SubtypeClass(Call));
    }

    void SoftClassLoadAsync(asIScriptGeneric* Call)
    {
        const auto& OnLoaded = *static_cast<const FOnSoftClassLoaded*>(Call->GetArgAddress(0));
        FAngelscriptTSoftObjectPtrBinds::LoadClassAsyncForClass(&Soft(Call), OnLoaded, SubtypeClass(Call));
    }

    FWeakObjectPtr& Weak(asIScriptGeneric* Call){return *static_cast<FWeakObjectPtr*>(Call->GetObject());}
    void WeakDefault(asIScriptGeneric* Call){new(Call->GetObject()) FWeakObjectPtr();}
    void WeakCopy(asIScriptGeneric* Call){new(Call->GetObject()) FWeakObjectPtr(*static_cast<FWeakObjectPtr*>(Call->GetArgAddress(0)));}
    void WeakDestroy(asIScriptGeneric* Call){Weak(Call).~FWeakObjectPtr();}
    void WeakFromObject(asIScriptGeneric* Call){new(Call->GetObject()) FWeakObjectPtr(static_cast<UObject*>(Call->GetArgObject(0)));}
    void WeakAssign(asIScriptGeneric* Call){Weak(Call)=*static_cast<FWeakObjectPtr*>(Call->GetArgAddress(0));Call->SetReturnAddress(&Weak(Call));}
    void WeakAssignObject(asIScriptGeneric* Call){Weak(Call)=static_cast<UObject*>(Call->GetArgObject(0));Call->SetReturnAddress(&Weak(Call));}
    void WeakGet(asIScriptGeneric* Call){Call->SetReturnObject(TypedObject(Call,Weak(Call).Get()));}
    void WeakValid(asIScriptGeneric* Call){Call->SetReturnByte(Weak(Call).IsValid()?1:0);}
    void WeakStale(asIScriptGeneric* Call){Call->SetReturnByte(Weak(Call).IsStale()?1:0);}
    void WeakNull(asIScriptGeneric* Call){Call->SetReturnByte(Weak(Call).IsExplicitlyNull()?1:0);}
    void WeakEquals(asIScriptGeneric* Call){Call->SetReturnByte(Weak(Call)==*static_cast<FWeakObjectPtr*>(Call->GetArgAddress(0))?1:0);}
    void WeakEqualsObject(asIScriptGeneric* Call){Call->SetReturnByte(Weak(Call).Get()==static_cast<UObject*>(Call->GetArgObject(0))?1:0);}
}

bool BindNativeSoftReferenceInstance(asCDefinitions& Definitions,asCObjectType& Instance)
{
    using namespace NativeReferenceValues;if(!HasReferenceSubtype(Instance))return false;
    const asCDefinitions* Host=Instance.GetTemplateDefinition()->GetDefinitions();
    const bool bClass=Instance.GetTemplateDefinition()==Host->FindType("TSoftClassPtr");
    auto* PathType=Host->FindType("FSoftObjectPath");auto* StringType=Host->FindType("FString");auto* ClassType=Host->FindType("UClass");
    if(!PathType||!StringType||!ClassType)return false;
    const auto Value=asCDataType::CreateType(&Instance,false);auto Reference=Value;Reference.MakeReference(true);
    const auto Other=Parameter("Other",Value,true),Path=Parameter("Path",asCDataType::CreateType(PathType,false),true),Object=Parameter("Object",Handle(bClass?ClassType:Instance.templateSubTypes[0].GetTypeInfo()));
    using K=asEFunctionIdentityKind;const auto Void=Definitions.Primitive(ttVoid),Bool=Definitions.Primitive(ttBool);
    auto Bind=[&](const char* Name,K Kind,const asCDataType& Return,TConstArrayView<asSDefinitionParameter> Params,bool Const,asGENFUNC_t Callback,asEBehaviours Behaviour=asBEHAVE_MAX,bool Implicit=false)
    {return BindNativeContainerFunction(Definitions,Instance,&Instance,Name,Kind,Return,Params,Const,Callback,Behaviour,Implicit);};
    const bool Result=Bind(Instance.GetName(),K::Constructor,Void,{},false,&SoftDefault,asBEHAVE_CONSTRUCT)
        &&Bind(Instance.GetName(),K::Constructor,Void,MakeArrayView(&Other,1),false,&SoftCopy,asBEHAVE_CONSTRUCT)
        &&Bind(Instance.GetName(),K::Constructor,Void,MakeArrayView(&Path,1),false,&SoftFromPath,asBEHAVE_CONSTRUCT)
        &&Bind(Instance.GetName(),K::Constructor,Void,MakeArrayView(&Object,1),false,&SoftFromObject,asBEHAVE_CONSTRUCT,true)
        &&Bind("~SoftReference",K::Destructor,Void,{},false,&SoftDestroy,asBEHAVE_DESTRUCT)
        &&Bind("opAssign",K::Method,Reference,MakeArrayView(&Other,1),false,&SoftAssign)
        &&Bind("opAssign",K::Method,Reference,MakeArrayView(&Path,1),false,&SoftAssignPath)
        &&Bind("opAssign",K::Method,Reference,MakeArrayView(&Object,1),false,bClass?&SoftAssignClass:&SoftAssignObject)
        &&Bind("opEquals",K::Method,Bool,MakeArrayView(&Other,1),true,&SoftEquals)
        &&Bind("opEquals",K::Method,Bool,MakeArrayView(&Object,1),true,&SoftEqualsObject)
        &&Bind("ToString",K::Method,asCDataType::CreateType(StringType,false),{},true,&SoftString)
        &&Bind("ToSoftObjectPath",K::Method,asCDataType::CreateType(PathType,false),{},true,&SoftPath)
        &&Bind("GetLongPackageName",K::Method,asCDataType::CreateType(StringType,false),{},true,&SoftPackage)
        &&Bind("GetAssetName",K::Method,asCDataType::CreateType(StringType,false),{},true,&SoftAsset)
        &&Bind("IsValid",K::Method,Bool,{},true,&SoftValid)&&Bind("IsPending",K::Method,Bool,{},true,&SoftPending)
        &&Bind("IsNull",K::Method,Bool,{},true,&SoftNull)&&Bind("Reset",K::Method,Void,{},false,&SoftReset);
    if(!Result)return false;
    auto* Delegate = Host->FindType(bClass ? "FOnSoftClassLoaded" : "FOnSoftObjectLoaded");
    if (!Delegate) return false;
    const auto OnLoaded = Parameter("OnLoaded", asCDataType::CreateType(Delegate, false), true);
    if (!Bind("LoadAsync", K::Method, Void, MakeArrayView(&OnLoaded, 1), true,
        bClass ? &SoftClassLoadAsync : &SoftObjectLoadAsync))
    {
        return false;
    }
    if(!bClass)
    {
        MarkImplicitConstructors(Definitions,Instance,Object.Type.GetTypeInfo());
#if WITH_EDITOR
        if(!Bind("EditorOnlyLoadSynchronous",K::Method,Object.Type,{},true,&SoftEditorOnlyLoadSynchronous)) return false;
#endif
        return Bind("Get",K::Method,Object.Type,{},true,&SoftGet);
    }
    asCObjectType* Subclass=SubclassType(Definitions,Instance);if(!Subclass)return false;
    return Bind("Get",K::Method,asCDataType::CreateType(Subclass,false),{},true,&SoftClassGet);
}

bool BindNativeWeakReferenceInstance(asCDefinitions& Definitions,asCObjectType& Instance)
{
    using namespace NativeReferenceValues;if(!HasReferenceSubtype(Instance))return false;
    const auto Value=asCDataType::CreateType(&Instance,false);auto Reference=Value;Reference.MakeReference(true);
    const auto Other=Parameter("Other",Value,true),Object=Parameter("Object",Handle(Instance.templateSubTypes[0].GetTypeInfo()));
    using K=asEFunctionIdentityKind;const auto Void=Definitions.Primitive(ttVoid),Bool=Definitions.Primitive(ttBool);
    auto Bind=[&](const char* Name,K Kind,const asCDataType& Return,TConstArrayView<asSDefinitionParameter> Params,bool Const,asGENFUNC_t Callback,asEBehaviours Behaviour=asBEHAVE_MAX,bool Implicit=false)
    {return BindNativeContainerFunction(Definitions,Instance,&Instance,Name,Kind,Return,Params,Const,Callback,Behaviour,Implicit);};
    const bool Result=Bind(Instance.GetName(),K::Constructor,Void,{},false,&WeakDefault,asBEHAVE_CONSTRUCT)
        &&Bind(Instance.GetName(),K::Constructor,Void,MakeArrayView(&Other,1),false,&WeakCopy,asBEHAVE_CONSTRUCT)
        &&Bind(Instance.GetName(),K::Constructor,Void,MakeArrayView(&Object,1),false,&WeakFromObject,asBEHAVE_CONSTRUCT,true)
        &&Bind("~WeakReference",K::Destructor,Void,{},false,&WeakDestroy,asBEHAVE_DESTRUCT)
        &&Bind("opAssign",K::Method,Reference,MakeArrayView(&Other,1),false,&WeakAssign)
        &&Bind("opAssign",K::Method,Reference,MakeArrayView(&Object,1),false,&WeakAssignObject)
        &&Bind("opEquals",K::Method,Bool,MakeArrayView(&Other,1),true,&WeakEquals)
        &&Bind("opEquals",K::Method,Bool,MakeArrayView(&Object,1),true,&WeakEqualsObject)
        &&Bind("Get",K::Method,Object.Type,{},true,&WeakGet)&&Bind("IsValid",K::Method,Bool,{},true,&WeakValid)
        &&Bind("IsStale",K::Method,Bool,{},true,&WeakStale)&&Bind("IsExplicitlyNull",K::Method,Bool,{},true,&WeakNull)
;
    if(Result)MarkImplicitConstructors(Definitions,Instance,Object.Type.GetTypeInfo());return Result;
}
}
