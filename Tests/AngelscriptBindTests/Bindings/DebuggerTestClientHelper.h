#pragma once

#include "BindTestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "Misc/ScopeExit.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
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

	inline int32 ByteOffsetToOneBasedLine(TConstArrayView<uint8> Bytes, int32 ByteOffset)
	{
		const int32 Clamped = FMath::Clamp(ByteOffset, 0, Bytes.Num());
		int32 Line = 1;
		for (int32 i = 0; i < Clamped; ++i)
		{
			if (Bytes[i] == static_cast<uint8>('\n'))
			{
				++Line;
			}
		}
		return Line;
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

	class FLoopbackDebugClient
	{
	public:
		FLoopbackDebugClient() = default;
		~FLoopbackDebugClient()
		{
			Disconnect();
		}

		FLoopbackDebugClient(const FLoopbackDebugClient&) = delete;
		FLoopbackDebugClient& operator=(const FLoopbackDebugClient&) = delete;

		bool Connect(int32 Port, FAngelscriptDebugServer* ServerToPump, double TimeoutSeconds = 3.0)
		{
			Disconnect();
			ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
			if (SocketSubsystem == nullptr)
			{
				return false;
			}

			Socket = SocketSubsystem->CreateSocket(NAME_Stream, TEXT("ASDebugLoopbackClient"), false);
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
		}

		bool SendRaw(EDebugMessageType MessageType, const TArray<uint8>& Body)
		{
			if (Socket == nullptr)
			{
				return false;
			}

			TArray<uint8> Wire;
			if (!SerializeDebugMessageEnvelope(MessageType, Body, Wire))
			{
				return false;
			}

			int32 TotalSent = 0;
			const double Deadline = FPlatformTime::Seconds() + 3.0;
			while (TotalSent < Wire.Num() && FPlatformTime::Seconds() < Deadline)
			{
				int32 Sent = 0;
				if (!Socket->Send(Wire.GetData() + TotalSent, Wire.Num() - TotalSent, Sent))
				{
					return false;
				}
				if (Sent > 0)
				{
					TotalSent += Sent;
				}
				else
				{
					FPlatformProcess::Sleep(0.001f);
				}
			}
			return TotalSent == Wire.Num();
		}

		template <typename TMsg>
		bool Send(EDebugMessageType MessageType, TMsg& Msg)
		{
			TArray<uint8> Body;
			FMemoryWriter Writer(Body);
			Writer << Msg;
			return SendRaw(MessageType, Body);
		}

		bool SendEmpty(EDebugMessageType MessageType)
		{
			FEmptyMessage Empty;
			return Send(MessageType, Empty);
		}

		bool SendStartDebugging(int32 AdapterVersion = 2)
		{
			FStartDebuggingMessage Msg;
			Msg.DebugAdapterVersion = AdapterVersion;
			return Send(EDebugMessageType::StartDebugging, Msg);
		}

		bool SendStopDebugging()
		{
			return SendEmpty(EDebugMessageType::StopDebugging);
		}

		bool SendSetBreakpoint(const FString& Filename, int32 LineNumber, int32 Id = 1, const FString& ModuleName = FString(), const FString& Condition = FString())
		{
			FAngelscriptBreakpoint BP;
			BP.Filename = Filename;
			BP.LineNumber = LineNumber;
			BP.Id = Id;
			BP.ModuleName = ModuleName;
			BP.Condition = Condition;
			return Send(EDebugMessageType::SetBreakpoint, BP);
		}

		bool SendClearBreakpoints(const FString& Filename, const FString& ModuleName = FString())
		{
			FAngelscriptClearBreakpoints ClearMsg;
			ClearMsg.Filename = Filename;
			ClearMsg.ModuleName = ModuleName;
			return Send(EDebugMessageType::ClearBreakpoints, ClearMsg);
		}

		bool SendRequestVariables(const FString& Path)
		{
			TArray<uint8> Body;
			FMemoryWriter Writer(Body);
			FString PathCopy = Path;
			Writer << PathCopy;
			return SendRaw(EDebugMessageType::RequestVariables, Body);
		}

		bool SendRequestEvaluate(const FString& Path, int32 DefaultFrame = 0)
		{
			TArray<uint8> Body;
			FMemoryWriter Writer(Body);
			FString PathCopy = Path;
			int32 FrameCopy = DefaultFrame;
			Writer << PathCopy;
			Writer << FrameCopy;
			return SendRaw(EDebugMessageType::RequestEvaluate, Body);
		}

		bool ReceiveNext(
			FAngelscriptDebugMessageEnvelope& OutEnvelope,
			double TimeoutSeconds = 3.0,
			FAngelscriptDebugServer* ServerToPump = nullptr,
			bool bSkipPing = true)
		{
			if (Socket == nullptr)
			{
				return false;
			}

			const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
			while (FPlatformTime::Seconds() < Deadline)
			{
				if (ServerToPump != nullptr)
				{
					ServerToPump->ProcessMessages();
				}

				uint32 Pending = 0;
				while (Socket->HasPendingData(Pending) && Pending > 0)
				{
					const int32 ChunkSize = static_cast<int32>(FMath::Min<uint32>(Pending, 64 * 1024));
					TArray<uint8> Chunk;
					Chunk.SetNumUninitialized(ChunkSize);
					int32 BytesRead = 0;
					if (!Socket->Recv(Chunk.GetData(), Chunk.Num(), BytesRead) || BytesRead <= 0)
					{
						break;
					}
					Chunk.SetNum(BytesRead, EAllowShrinking::No);
					RecvBuffer.Append(Chunk);
				}

				bool bHasEnvelope = false;
				FString Error;
				if (!TryDeserializeDebugMessageEnvelope(RecvBuffer, OutEnvelope, bHasEnvelope, &Error))
				{
					return false;
				}
				if (bHasEnvelope)
				{
					if (bSkipPing && OutEnvelope.MessageType == EDebugMessageType::PingAlive)
					{
						continue;
					}
					return true;
				}

				FPlatformProcess::Sleep(0.001f);
			}
			return false;
		}

		bool WaitForMessageType(
			EDebugMessageType ExpectedType,
			FAngelscriptDebugMessageEnvelope& OutEnvelope,
			double TimeoutSeconds = 3.0,
			FAngelscriptDebugServer* ServerToPump = nullptr)
		{
			const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
			while (FPlatformTime::Seconds() < Deadline)
			{
				const double Remaining = FMath::Max(0.01, Deadline - FPlatformTime::Seconds());
				FAngelscriptDebugMessageEnvelope Env;
				if (!ReceiveNext(Env, Remaining, ServerToPump, true))
				{
					return false;
				}
				if (Env.MessageType == ExpectedType)
				{
					OutEnvelope = MoveTemp(Env);
					return true;
				}
			}
			return false;
		}

		template <typename TMsg>
		static bool Deserialize(const FAngelscriptDebugMessageEnvelope& Envelope, TMsg& OutMsg)
		{
			FMemoryReader Reader(Envelope.Body);
			Reader << OutMsg;
			return !Reader.IsError();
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
