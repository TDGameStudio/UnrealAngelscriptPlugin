#pragma once

#if WITH_AS_DEBUGSERVER

#include "BindTestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

#include <atomic>
#include <thread>

namespace AngelscriptDebuggerTest
{
	inline int32 AllocTestDebugPort()
	{
		static std::atomic<int32> NextPort{
			static_cast<int32>(38000 + ((FPlatformProcess::GetCurrentProcessId() * 37u) % 20000u))
		};
		return NextPort.fetch_add(1);
	}

	inline asIScriptFunction* FindScriptFunction(FAngelscriptEngine& Runtime, const char* FunctionName)
	{
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		if (ScriptEngine == nullptr)
		{
			return nullptr;
		}
		const asUINT ModuleCount = ScriptEngine->GetModuleCount();
		for (asUINT Index = 0; Index < ModuleCount; ++Index)
		{
			asIScriptModule* Module = ScriptEngine->GetModuleByIndex(Index);
			if (Module == nullptr)
			{
				continue;
			}
			if (asIScriptFunction* Fn = Module->GetFunctionByName(FunctionName))
			{
				return Fn;
			}
		}
		return nullptr;
	}

	struct FDapBreakpointSpec
	{
		int32 Line = 0;
		FString Condition;
		FString LogMessage;
	};

	class FLoopbackDapClient
	{
	public:
		FLoopbackDapClient() = default;
		~FLoopbackDapClient()
		{
			Disconnect();
		}

		FLoopbackDapClient(const FLoopbackDapClient&) = delete;
		FLoopbackDapClient& operator=(const FLoopbackDapClient&) = delete;

		bool Connect(int32 Port, FAngelscriptDebugServer* ServerToPump, double TimeoutSeconds = 3.0)
		{
			Disconnect();
			ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
			if (SocketSubsystem == nullptr)
			{
				return false;
			}

			Socket = SocketSubsystem->CreateSocket(NAME_Stream, TEXT("ASDebugDapClient"), false);
			if (Socket == nullptr)
			{
				return false;
			}

			Socket->SetNonBlocking(false);
			TSharedRef<FInternetAddr> Addr = SocketSubsystem->CreateInternetAddr();
			Addr->SetIp(FIPv4Address(127, 0, 0, 1).Value);
			Addr->SetPort(Port);

			if (!Socket->Connect(*Addr))
			{
				Disconnect();
				return false;
			}

			Socket->SetNonBlocking(true);

			if (ServerToPump != nullptr)
			{
				const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
				while (FPlatformTime::Seconds() < Deadline)
				{
					ServerToPump->ProcessMessages();
					if (ServerToPump->HasAnyClients())
					{
						return true;
					}
					FPlatformProcess::Sleep(0.002f);
				}
				return ServerToPump->HasAnyClients();
			}
			return true;
		}

		void Disconnect()
		{
			if (Socket != nullptr)
			{
				Socket->Close();
				if (ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
				{
					SocketSubsystem->DestroySocket(Socket);
				}
				Socket = nullptr;
			}
			RecvBuffer.Reset();
			PendingEvents.Reset();
			NextSeq = 1;
		}

		bool SendRawBytes(const TArray<uint8>& Wire)
		{
			if (Socket == nullptr)
			{
				return false;
			}

			int32 Offset = 0;
			const double Deadline = FPlatformTime::Seconds() + 2.0;
			while (Offset < Wire.Num())
			{
				int32 BytesSent = 0;
				if (!Socket->Send(Wire.GetData() + Offset, Wire.Num() - Offset, BytesSent))
				{
					return false;
				}
				if (BytesSent > 0)
				{
					Offset += BytesSent;
				}
				else
				{
					if (FPlatformTime::Seconds() >= Deadline)
					{
						return false;
					}
					FPlatformProcess::Sleep(0.001f);
				}
			}
			return true;
		}

		int32 SendRequest(const FString& Command, const TSharedPtr<FJsonObject>& Arguments = nullptr)
		{
			const int32 Seq = NextSeq++;
			TSharedRef<FJsonObject> Req = MakeShared<FJsonObject>();
			Req->SetNumberField(TEXT("seq"), Seq);
			Req->SetStringField(TEXT("type"), TEXT("request"));
			Req->SetStringField(TEXT("command"), Command);
			if (Arguments.IsValid())
			{
				Req->SetObjectField(TEXT("arguments"), Arguments);
			}

			FString Payload;
			TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
				TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Payload);
			FJsonSerializer::Serialize(Req, Writer);

			TArray<uint8> Wire;
			if (!SerializeDapFrame(Payload, Wire) || !SendRawBytes(Wire))
			{
				return -1;
			}
			return Seq;
		}

		bool WaitForNextMessage(
			TSharedPtr<FJsonObject>& OutObj,
			double TimeoutSeconds = 3.0,
			FAngelscriptDebugServer* ServerToPump = nullptr)
		{
			OutObj.Reset();
			const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
			while (FPlatformTime::Seconds() < Deadline)
			{
				if (ServerToPump != nullptr)
				{
					ServerToPump->ProcessMessages();
				}

				FString JsonPayload;
				bool bHasFrame = false;
				FString Error;
				if (!TryParseDapFrame(RecvBuffer, JsonPayload, bHasFrame, &Error))
				{
					return false;
				}
				if (bHasFrame)
				{
					TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonPayload);
					return FJsonSerializer::Deserialize(Reader, OutObj) && OutObj.IsValid();
				}

				uint32 Pending = 0;
				if (Socket != nullptr && Socket->HasPendingData(Pending) && Pending > 0)
				{
					TArray<uint8> Chunk;
					Chunk.SetNumUninitialized(static_cast<int32>(FMath::Min<uint32>(Pending, 65536)));
					int32 BytesRead = 0;
					if (Socket->Recv(Chunk.GetData(), Chunk.Num(), BytesRead) && BytesRead > 0)
					{
						Chunk.SetNum(BytesRead, EAllowShrinking::No);
						RecvBuffer.Append(Chunk);
						continue;
					}
				}

				FPlatformProcess::Sleep(0.001f);
			}
			return false;
		}

		bool WaitForResponse(
			int32 RequestSeq,
			TSharedPtr<FJsonObject>& OutResp,
			double TimeoutSeconds = 3.0,
			FAngelscriptDebugServer* ServerToPump = nullptr)
		{
			const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
			while (FPlatformTime::Seconds() < Deadline)
			{
				TSharedPtr<FJsonObject> Msg;
				const double Remaining = FMath::Max(0.05, Deadline - FPlatformTime::Seconds());
				if (!WaitForNextMessage(Msg, Remaining, ServerToPump))
				{
					return false;
				}

				FString Type;
				Msg->TryGetStringField(TEXT("type"), Type);
				if (Type == TEXT("event"))
				{
					PendingEvents.Add(Msg);
					continue;
				}

				int32 RespSeq = -1;
				if (Type == TEXT("response") && Msg->TryGetNumberField(TEXT("request_seq"), RespSeq) && RespSeq == RequestSeq)
				{
					OutResp = Msg;
					return true;
				}
			}
			return false;
		}

		bool WaitForEvent(
			const FString& EventName,
			TSharedPtr<FJsonObject>& OutEvent,
			double TimeoutSeconds = 3.0,
			FAngelscriptDebugServer* ServerToPump = nullptr)
		{
			for (int32 i = 0; i < PendingEvents.Num(); ++i)
			{
				FString Name;
				if (PendingEvents[i]->TryGetStringField(TEXT("event"), Name) && Name == EventName)
				{
					OutEvent = PendingEvents[i];
					PendingEvents.RemoveAt(i);
					return true;
				}
			}

			const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
			while (FPlatformTime::Seconds() < Deadline)
			{
				TSharedPtr<FJsonObject> Msg;
				const double Remaining = FMath::Max(0.05, Deadline - FPlatformTime::Seconds());
				if (!WaitForNextMessage(Msg, Remaining, ServerToPump))
				{
					return false;
				}

				FString Type;
				Msg->TryGetStringField(TEXT("type"), Type);
				if (Type == TEXT("event"))
				{
					FString Name;
					if (Msg->TryGetStringField(TEXT("event"), Name) && Name == EventName)
					{
						OutEvent = Msg;
						return true;
					}
					PendingEvents.Add(Msg);
				}
			}
			return false;
		}

		bool SendAndExpectSuccess(
			const FString& Command,
			const TSharedPtr<FJsonObject>& Arguments,
			TSharedPtr<FJsonObject>& OutResp,
			double TimeoutSeconds = 3.0,
			FAngelscriptDebugServer* ServerToPump = nullptr)
		{
			const int32 Seq = SendRequest(Command, Arguments);
			if (Seq <= 0)
			{
				return false;
			}
			if (!WaitForResponse(Seq, OutResp, TimeoutSeconds, ServerToPump))
			{
				return false;
			}
			bool bSuccess = false;
			return OutResp->TryGetBoolField(TEXT("success"), bSuccess) && bSuccess;
		}

		bool InitializeAndAttach(FAngelscriptDebugServer* ServerToPump = nullptr, double TimeoutSeconds = 3.0)
		{
			TSharedPtr<FJsonObject> InitResp;
			if (!SendAndExpectSuccess(TEXT("initialize"), nullptr, InitResp, TimeoutSeconds, ServerToPump))
			{
				return false;
			}
			TSharedPtr<FJsonObject> AttachResp;
			if (!SendAndExpectSuccess(TEXT("attach"), nullptr, AttachResp, TimeoutSeconds, ServerToPump))
			{
				return false;
			}
			TSharedPtr<FJsonObject> InitEvt;
			if (!WaitForEvent(TEXT("initialized"), InitEvt, TimeoutSeconds, ServerToPump))
			{
				return false;
			}
			TSharedPtr<FJsonObject> ConfigResp;
			return SendAndExpectSuccess(TEXT("configurationDone"), nullptr, ConfigResp, TimeoutSeconds, ServerToPump);
		}

		bool SetBreakpoints(
			const FString& SourcePath,
			const TArray<FDapBreakpointSpec>& Specs,
			TSharedPtr<FJsonObject>& OutResp,
			FAngelscriptDebugServer* ServerToPump = nullptr,
			double TimeoutSeconds = 3.0)
		{
			TSharedRef<FJsonObject> Args = MakeShared<FJsonObject>();
			TSharedRef<FJsonObject> Source = MakeShared<FJsonObject>();
			Source->SetStringField(TEXT("path"), SourcePath);
			Args->SetObjectField(TEXT("source"), Source);

			TArray<TSharedPtr<FJsonValue>> BpArray;
			for (const FDapBreakpointSpec& Spec : Specs)
			{
				TSharedRef<FJsonObject> Bp = MakeShared<FJsonObject>();
				Bp->SetNumberField(TEXT("line"), Spec.Line);
				if (!Spec.Condition.IsEmpty())
				{
					Bp->SetStringField(TEXT("condition"), Spec.Condition);
				}
				if (!Spec.LogMessage.IsEmpty())
				{
					Bp->SetStringField(TEXT("logMessage"), Spec.LogMessage);
				}
				BpArray.Add(MakeShared<FJsonValueObject>(Bp));
			}
			Args->SetArrayField(TEXT("breakpoints"), BpArray);

			return SendAndExpectSuccess(TEXT("setBreakpoints"), Args, OutResp, TimeoutSeconds, ServerToPump);
		}

		bool SetExceptionBreakpoints(
			const TArray<FString>& Filters,
			TSharedPtr<FJsonObject>& OutResp,
			FAngelscriptDebugServer* ServerToPump = nullptr,
			double TimeoutSeconds = 3.0)
		{
			TSharedRef<FJsonObject> Args = MakeShared<FJsonObject>();
			TArray<TSharedPtr<FJsonValue>> FilterArr;
			for (const FString& F : Filters)
			{
				FilterArr.Add(MakeShared<FJsonValueString>(F));
			}
			Args->SetArrayField(TEXT("filters"), FilterArr);
			return SendAndExpectSuccess(TEXT("setExceptionBreakpoints"), Args, OutResp, TimeoutSeconds, ServerToPump);
		}

		static void PumpServerUntil(FAngelscriptDebugServer* Server, TFunctionRef<bool()> Predicate, double TimeoutSeconds = 2.0)
		{
			if (Server == nullptr)
			{
				return;
			}
			const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
			while (FPlatformTime::Seconds() < Deadline)
			{
				Server->ProcessMessages();
				if (Predicate())
				{
					return;
				}
				FPlatformProcess::Sleep(0.001f);
			}
			Server->ProcessMessages();
		}

	private:
		FSocket* Socket = nullptr;
		TArray<uint8> RecvBuffer;
		TArray<TSharedPtr<FJsonObject>> PendingEvents;
		int32 NextSeq = 1;
	};

	struct FDiskScriptRuntimeFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/debugger-e2e") / Id);
		FAngelscriptEngine Runtime;

		~FDiskScriptRuntimeFixture()
		{
			Runtime.Stop();
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}

		bool Write(const FString& RelativeFileName, const FString& Code) const
		{
			const FString Full = Root / RelativeFileName;
			return IFileManager::Get().MakeDirectory(*FPaths::GetPath(Full), true)
				&& FFileHelper::SaveStringToFile(Code, *Full, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		}

		FString FullPath(const FString& RelativeFileName) const
		{
			return FPaths::ConvertRelativePathToFull(Root / RelativeFileName);
		}

		bool StartWithDebugServer(int32 Port)
		{
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(Root);
			Req.ScriptPackageName = TEXT("/Script/AngelscriptDbg_") + Id;
			Req.bEnableModuleCache = false;
			Req.DebugServerPort = Port;
			Runtime.Start(Req);
			return Runtime.IsReady() && Runtime.DebugServer != nullptr && Runtime.DebugServer->IsListening();
		}
	};

	struct FScriptRunResult
	{
		int ExecStatus = -1;
		int32 ReturnInt = 0;
		FString ExceptionText;
	};

	inline FScriptRunResult ExecuteFunctionWithClientThread(
		FAngelscriptEngine& Runtime,
		asIScriptFunction* Fn,
		TFunction<void()> ClientThreadFunc)
	{
		FScriptRunResult Result;
		if (Fn == nullptr || Runtime.GetScriptEngine() == nullptr)
		{
			return Result;
		}

		if (Runtime.DebugServer != nullptr)
		{
			Runtime.DebugServer->MaxPauseTimeoutSeconds = 5.0f;
		}

		std::thread ClientThread([&ClientThreadFunc]()
		{
			ClientThreadFunc();
		});

		{
			FAngelscriptEngineScope Scope(Runtime);
			asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
			asIScriptContext* Ctx = ScriptEngine->RequestContext();
			ON_SCOPE_EXIT
			{
				if (Ctx != nullptr)
				{
					ScriptEngine->ReturnContext(Ctx);
				}
			};

			if (Ctx != nullptr && Ctx->Prepare(Fn) >= 0)
			{
				Result.ExecStatus = Ctx->Execute();
				if (Result.ExecStatus == asEXECUTION_FINISHED)
				{
					Result.ReturnInt = static_cast<int32>(Ctx->GetReturnDWord());
				}
				else if (Result.ExecStatus == asEXECUTION_EXCEPTION)
				{
					const char* Exc = Ctx->GetExceptionString();
					Result.ExceptionText = Exc ? UTF8_TO_TCHAR(Exc) : TEXT("Exception");
				}
			}
		}

		if (ClientThread.joinable())
		{
			ClientThread.join();
		}
		return Result;
	}
}

#endif // WITH_AS_DEBUGSERVER
