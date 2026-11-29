#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"

#include "Engine/CollisionProfile.h"

/**
 * Collision configuration enums expanded from the active UCollisionProfile.
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                              | Purpose / parameter notes                                                                                          |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | enum ETraceTypeQuery { <configured trace profile names>, Visibility, Camera };           | Script trace-query values derived from configured query profiles plus Unreal's fixed trace channels.               |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | enum ECollisionChannel { <configured profile names> };                                   | Collision-channel values derived from the active profile configuration.                                            |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | enum EObjectTypeQuery { <configured object profile names>, WorldStatic,                  | Script object-query values derived from configured object profiles plus the fixed common object types.             |
 * | WorldDynamic, PhysicsBody };                                                             |                                                                                                                    |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_ConfigEnums(
	TEXT("ConfigEnums"),
	EAngelscriptBindPhase::TypeDeclarations,
	[](FAngelscriptBinds& Binds)
	{
		auto ETraceTypeQuery_ = Binds.EnumForTarget("ETraceTypeQuery");
		auto ECollisionChannel_ = Binds.EnumForTarget("ECollisionChannel");
		auto EObjectTypeQuery_ = Binds.EnumForTarget("EObjectTypeQuery");

		UCollisionProfile* Collision = UCollisionProfile::Get();
		//WILL-EDIT
		//for (FCustomChannelSetup& Profile : Collision->DefaultChannelResponses)
		int32 count = Collision->GetNumOfProfiles();
		for (int i = 0; i < count; i++)
		{
			//const FString BPName = Profile.Name.ToString().Replace(TEXT(" "), TEXT("_"));
			const FCollisionResponseTemplate* temp = Collision->GetProfileByIndex(i);
			const FString BPName = temp->Name.ToString().Replace(TEXT(" "), TEXT("_"));

			//if (Profile.bTraceType)
			if (temp->CollisionEnabled == ECollisionEnabled::Type::QueryOnly)
			{
				//int32 BPValue = (int32)Collision->ConvertToTraceType(Profile.Channel);
				int32 BPValue = (int32)Collision->ConvertToTraceType(temp->ObjectType);
				ETraceTypeQuery_[BPName] = BPValue;
			}
			else
			{
				//int32 BPValue = (int32)Collision->ConvertToObjectType(Profile.Channel);
				int32 BPValue = (int32)Collision->ConvertToObjectType(temp->ObjectType);
				EObjectTypeQuery_[BPName] = BPValue;
			}

			//ECollisionChannel_[BPName] = (int32)Profile.Channel;
			ECollisionChannel_[BPName] = (int32)temp->ObjectType;
		}

		ETraceTypeQuery_["Visibility"] = (int32)Collision->ConvertToTraceType(ECC_Visibility);
		ETraceTypeQuery_["Camera"] = (int32)Collision->ConvertToTraceType(ECC_Camera);

		EObjectTypeQuery_["WorldStatic"] = (int32)Collision->ConvertToObjectType(ECC_WorldStatic);
		EObjectTypeQuery_["WorldDynamic"] = (int32)Collision->ConvertToObjectType(ECC_WorldDynamic);
		EObjectTypeQuery_["PhysicsBody"] = (int32)Collision->ConvertToObjectType(ECC_PhysicsBody);
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_ConfigEnums() { return 1; } }
