#include "AngelscriptDebugServer.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptPerformanceStats.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "SocketSubsystem.h"
#include "Common/TcpSocketBuilder.h"

namespace
{
	constexpr int32 MaxDapHeaderBytes = 8 * 1024;
	constexpr int32 MaxDapBodyBytes = 16 * 1024 * 1024;
	constexpr int32 DefaultAngelscriptThreadId = 1;

	int32 FindHeaderTerminator(const TArray<uint8>& Buffer)
	{
		const int32 Num = Buffer.Num();
		const uint8* Data = Buffer.GetData();
		for (int32 i = 0; i + 3 < Num; ++i)
		{
			if (Data[i] == '\r' && Data[i + 1] == '\n' && Data[i + 2] == '\r' && Data[i + 3] == '\n')
			{
				return i;
			}
		}
		return INDEX_NONE;
	}

	FString SerializeJsonObjectToString(const TSharedRef<FJsonObject>& JsonObj)
	{
		FString Output;
		TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
			TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Output);
		FJsonSerializer::Serialize(JsonObj, Writer);
		return Output;
	}

	TSharedRef<FJsonObject> MakeExceptionFilterJson(const FString& Filter, const FString& Label, bool bDefault)
	{
		TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetStringField(TEXT("filter"), Filter);
		Obj->SetStringField(TEXT("label"), Label);
		Obj->SetBoolField(TEXT("default"), bDefault);
		return Obj;
	}

	FString BuildChildVariablePath(const FString& ParentPath, const FString& ChildName)
	{
		if (ChildName.StartsWith(TEXT("[")))
		{
			return ParentPath + ChildName;
		}
		return ParentPath + TEXT(".") + ChildName;
	}
}

bool SerializeDapFrame(const FString& JsonPayload, TArray<uint8>& OutBuffer)
{
	OutBuffer.Reset();

	FTCHARToUTF8 Utf8Payload(*JsonPayload);
	const int32 PayloadBytes = Utf8Payload.Length();
	if (PayloadBytes < 0 || PayloadBytes > MaxDapBodyBytes)
	{
		return false;
	}

	const FString Header = FString::Printf(TEXT("Content-Length: %d\r\n\r\n"), PayloadBytes);
	FTCHARToUTF8 Utf8Header(*Header);

	OutBuffer.Reserve(Utf8Header.Length() + PayloadBytes);
	OutBuffer.Append(reinterpret_cast<const uint8*>(Utf8Header.Get()), Utf8Header.Length());
	if (PayloadBytes > 0)
	{
		OutBuffer.Append(reinterpret_cast<const uint8*>(Utf8Payload.Get()), PayloadBytes);
	}
	return true;
}

bool TryParseDapFrame(TArray<uint8>& InOutBuffer, FString& OutJsonPayload, bool& bOutHasFrame, FString* OutError)
{
	bOutHasFrame = false;
	OutJsonPayload.Reset();

	if (InOutBuffer.Num() == 0)
	{
		return true;
	}

	const int32 HeaderEnd = FindHeaderTerminator(InOutBuffer);
	if (HeaderEnd == INDEX_NONE)
	{
		if (InOutBuffer.Num() > MaxDapHeaderBytes)
		{
			if (OutError != nullptr)
			{
				*OutError = TEXT("DAP header exceeded maximum allowed size without terminator.");
			}
			return false;
		}
		return true;
	}

	if (HeaderEnd > MaxDapHeaderBytes)
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT("DAP header exceeded maximum allowed size.");
		}
		return false;
	}

	const FUTF8ToTCHAR HeaderText(reinterpret_cast<const ANSICHAR*>(InOutBuffer.GetData()), HeaderEnd);
	const FString HeaderString(HeaderText.Length(), HeaderText.Get());

	TArray<FString> HeaderLines;
	HeaderString.ParseIntoArray(HeaderLines, TEXT("\r\n"), true);

	int32 ContentLength = -1;
	for (const FString& Line : HeaderLines)
	{
		FString Key;
		FString Value;
		if (Line.Split(TEXT(":"), &Key, &Value))
		{
			if (Key.TrimStartAndEnd().Equals(TEXT("Content-Length"), ESearchCase::IgnoreCase))
			{
				int32 ParsedLen = -1;
				if (LexTryParseString(ParsedLen, *Value.TrimStartAndEnd()))
				{
					ContentLength = ParsedLen;
				}
				break;
			}
		}
	}

	if (ContentLength < 0 || ContentLength > MaxDapBodyBytes)
	{
		if (OutError != nullptr)
		{
			*OutError = FString::Printf(TEXT("Invalid DAP Content-Length header (%d)."), ContentLength);
		}
		return false;
	}

	const int32 BodyStart = HeaderEnd + 4;
	const int32 TotalFrameBytes = BodyStart + ContentLength;
	if (InOutBuffer.Num() < TotalFrameBytes)
	{
		return true;
	}

	if (ContentLength > 0)
	{
		const FUTF8ToTCHAR BodyText(reinterpret_cast<const ANSICHAR*>(InOutBuffer.GetData() + BodyStart), ContentLength);
		OutJsonPayload = FString(BodyText.Length(), BodyText.Get());
	}

	InOutBuffer.RemoveAt(0, TotalFrameBytes, EAllowShrinking::No);
	bOutHasFrame = true;
	return true;
}

FAngelscriptDebugServer::FAngelscriptDebugServer(FAngelscriptEngine* InOwnerEngine, int32 Port)
	: OwnerEngine(InOwnerEngine)
	, Session(InOwnerEngine)
	, bBreakNextScriptLine(Session.bBreakNextScriptLine)
	, bPauseRequested(Session.bPauseRequested)
	, bIsPaused(Session.bIsPaused)
	, bIsEvaluatingDebuggerWatch(Session.bIsEvaluatingDebuggerWatch)
	, bIsDebugging(Session.bIsDebugging)
	, MaxPauseTimeoutSeconds(Session.MaxPauseTimeoutSeconds)
	, BreakpointCount(Session.BreakpointCount)
	, Breakpoints(Session.Breakpoints)
	, DataBreakpoints(Session.DataBreakpoints)
{
	LLM_SCOPE_BYTAG(Angelscript);

	// Wire protocol-independent session callbacks to DAP event emitters.
	Session.OnStopped = [this](const FAngelscriptStoppedInfo& StopInfo)
	{
		ClearVariableReferences();

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetStringField(TEXT("reason"), StopInfo.Reason.IsEmpty() ? TEXT("pause") : StopInfo.Reason);
		Body->SetNumberField(TEXT("threadId"), DefaultAngelscriptThreadId);
		Body->SetBoolField(TEXT("allThreadsStopped"), true);
		if (!StopInfo.Description.IsEmpty())
		{
			Body->SetStringField(TEXT("description"), StopInfo.Description);
		}
		if (!StopInfo.Text.IsEmpty())
		{
			Body->SetStringField(TEXT("text"), StopInfo.Text);
		}
		if (StopInfo.HitBreakpointIds.Num() > 0)
		{
			TArray<TSharedPtr<FJsonValue>> HitIds;
			HitIds.Reserve(StopInfo.HitBreakpointIds.Num());
			for (int32 BpId : StopInfo.HitBreakpointIds)
			{
				HitIds.Add(MakeShared<FJsonValueNumber>(BpId));
			}
			Body->SetArrayField(TEXT("hitBreakpointIds"), HitIds);
		}

		SendDapEvent(nullptr, TEXT("stopped"), Body);
	};

	Session.OnContinued = [this]()
	{
		ClearVariableReferences();

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetNumberField(TEXT("threadId"), DefaultAngelscriptThreadId);
		Body->SetBoolField(TEXT("allThreadsContinued"), true);
		SendDapEvent(nullptr, TEXT("continued"), Body);
	};

	Session.OnOutput = [this](const FString& Category, const FString& Output, const FString& SourcePath, int32 Line)
	{
		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetStringField(TEXT("category"), Category.IsEmpty() ? TEXT("console") : Category);
		Body->SetStringField(TEXT("output"), Output);
		if (!SourcePath.IsEmpty())
		{
			TSharedRef<FJsonObject> SourceObj = MakeShared<FJsonObject>();
			SourceObj->SetStringField(TEXT("name"), FPaths::GetCleanFilename(SourcePath));
			SourceObj->SetStringField(TEXT("path"), SourcePath);
			Body->SetObjectField(TEXT("source"), SourceObj);
		}
		if (Line > 0)
		{
			Body->SetNumberField(TEXT("line"), Line);
		}
		SendDapEvent(nullptr, TEXT("output"), Body);
	};

	Session.OnPollTransport = [this]()
	{
		ProcessMessages();
	};

	if (IsInGameThread())
	{
		FModuleManager::Get().LoadModule(TEXT("Sockets"));
		FModuleManager::Get().LoadModule(TEXT("Networking"));
		ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	}

	ListenEndpoint = FIPv4Endpoint(FIPv4Address::Any, Port);
	ListenSocket = FTcpSocketBuilder(TEXT("AngelscriptDebugServer"))
		.AsReusable(true)
		.AsNonBlocking()
		.BoundToEndpoint(ListenEndpoint)
		.Listening(8)
		.WithSendBufferSize(2 * 1024 * 1024);

	if (ListenSocket != nullptr)
	{
		if (ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		{
			TSharedRef<FInternetAddr> LocalAddress = SocketSubsystem->CreateInternetAddr();
			ListenSocket->GetAddress(*LocalAddress);
			ListenEndpoint = FIPv4Endpoint(LocalAddress);
		}
		UE_LOG(Angelscript, Log, TEXT("Angelscript DAP debug server listening on %s"), *ListenEndpoint.ToText().ToString());
	}
	else
	{
		UE_LOG(Angelscript, Warning, TEXT("Angelscript DAP debug server failed to listen on %s"), *ListenEndpoint.ToText().ToString());
	}
}

FAngelscriptDebugServer::~FAngelscriptDebugServer()
{
	Session.OnStopped = nullptr;
	Session.OnContinued = nullptr;
	Session.OnOutput = nullptr;
	Session.OnPollTransport = nullptr;

	if (ListenSocket != nullptr)
	{
		ListenSocket->Close();
		if (ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		{
			SocketSubsystem->DestroySocket(ListenSocket);
		}
		ListenSocket = nullptr;
	}

	ResetClientStateForShutdown();
}

FAngelscriptEngine& FAngelscriptDebugServer::GetEngine() const
{
	return OwnerEngine != nullptr ? *OwnerEngine : FAngelscriptEngine::Get();
}

uint16 FAngelscriptDebugServer::GetListeningPort() const
{
	return ListenSocket != nullptr ? ListenEndpoint.Port : 0;
}

bool FAngelscriptDebugServer::IsListening() const
{
	return ListenSocket != nullptr;
}

bool FAngelscriptDebugServer::WaitForClientAttached(double TimeoutSeconds)
{
	if (!IsListening())
	{
		return false;
	}

	const double Deadline = TimeoutSeconds > 0.0 ? FPlatformTime::Seconds() + TimeoutSeconds : 0.0;
	while (!bHasConfiguredClient && !IsEngineExitRequested())
	{
		ProcessMessages();
		if (bHasConfiguredClient)
		{
			return true;
		}
		if (Deadline > 0.0 && FPlatformTime::Seconds() >= Deadline)
		{
			return false;
		}
		FPlatformProcess::Sleep(0.005f);
	}
	return bHasConfiguredClient;
}

bool FAngelscriptDebugServer::HandleConnectionAccepted(FSocket* ClientSocket, const FIPv4Endpoint& ClientEndpoint)
{
	UE_LOG(Angelscript, Log, TEXT("Received Angelscript DAP client connection from %s"), *ClientEndpoint.ToText().ToString());
	PendingClients.Enqueue(ClientSocket);
	return true;
}

void FAngelscriptDebugServer::RemoveClientState(FSocket* Client, bool bResetDebugStateIfLastDebuggingClient)
{
	if (Client == nullptr)
	{
		return;
	}

	const int32 RemovedDebuggingClients = ClientsThatAreDebugging.RemoveSwap(Client);
	QueuedSends.Remove(Client);
	ReceivedMessageBuffers.Remove(Client);

	if (bResetDebugStateIfLastDebuggingClient && RemovedDebuggingClients > 0 && ClientsThatAreDebugging.Num() == 0)
	{
		bHasConfiguredClient = false;
		ClearVariableReferences();
		Session.EndSession();
	}
}

void FAngelscriptDebugServer::CloseAndDestroyClient(FSocket*& Client)
{
	if (Client == nullptr)
	{
		return;
	}

	Client->Close();
	if (ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
	{
		SocketSubsystem->DestroySocket(Client);
	}
	Client = nullptr;
}

void FAngelscriptDebugServer::ResetClientStateForShutdown()
{
	FSocket* PendingClient = nullptr;
	while (PendingClients.Dequeue(PendingClient))
	{
		CloseAndDestroyClient(PendingClient);
	}

	for (FSocket*& Client : Clients)
	{
		RemoveClientState(Client, false);
		CloseAndDestroyClient(Client);
	}

	Clients.Empty();
	ClientsThatAreDebugging.Empty();
	ReceivedMessageBuffers.Empty();
	QueuedSends.Empty();
	ClearVariableReferences();
	bHasConfiguredClient = false;
	Session.ResetState();
}

void FAngelscriptDebugServer::Tick()
{
	AS_PERF_SCOPE_DEBUG_SERVER_TICK();
	ProcessMessages();
}

void FAngelscriptDebugServer::SleepForCommunicate(float Duration)
{
	const double UnSleepTime = FPlatformTime::Seconds() + Duration;
	while (FPlatformTime::Seconds() < UnSleepTime)
	{
		ProcessMessages();
		FPlatformProcess::Sleep(0);
	}
}

void FAngelscriptDebugServer::ProcessMessages()
{
	TOptional<FAngelscriptEngineScope> EngineScope;
	if (OwnerEngine != nullptr)
	{
		EngineScope.Emplace(*OwnerEngine);
	}

	if (ListenSocket != nullptr)
	{
		if (ISocketSubsystem* SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		{
			bool bHasPendingConnection = false;
			while (ListenSocket->HasPendingConnection(bHasPendingConnection) && bHasPendingConnection)
			{
				TSharedRef<FInternetAddr> RemoteAddress = SocketSubsystem->CreateInternetAddr();
				FSocket* ClientSocket = ListenSocket->Accept(*RemoteAddress, TEXT("AngelscriptDebugServer DAP client"));
				if (ClientSocket == nullptr)
				{
					break;
				}
				ClientSocket->SetNonBlocking(true);
				if (!HandleConnectionAccepted(ClientSocket, FIPv4Endpoint(RemoteAddress)))
				{
					CloseAndDestroyClient(ClientSocket);
				}
			}
		}
	}

	if (!PendingClients.IsEmpty())
	{
		FSocket* Client = nullptr;
		while (PendingClients.Dequeue(Client))
		{
			UE_LOG(Angelscript, Log, TEXT("Added Angelscript DAP client from %s"), *Client->GetDescription());
			Clients.Add(Client);
		}
	}

	for (int32 ClientIndex = Clients.Num() - 1; ClientIndex >= 0; --ClientIndex)
	{
		FSocket* Client = Clients[ClientIndex];
		if (Client == nullptr)
		{
			QueuedSends.Remove(nullptr);
			ReceivedMessageBuffers.Remove(nullptr);
			Clients.RemoveAtSwap(ClientIndex);
			continue;
		}

		TArray<FQueuedMessage>& Queue = QueuedSends.FindOrAdd(Client);
		if (Client->GetConnectionState() != SCS_Connected
			|| (Queue.Num() > 0 && Queue[0].FirstTry >= 0.0 && Queue[0].FirstTry < FPlatformTime::Seconds() - 10.0))
		{
			UE_LOG(Angelscript, Log, TEXT("Removing Angelscript DAP client from %s"), *Client->GetDescription());
			RemoveClientState(Client, true);
			CloseAndDestroyClient(Client);
			Clients.RemoveAtSwap(ClientIndex);
		}
	}

	for (int32 ClientIndex = Clients.Num() - 1; ClientIndex >= 0; --ClientIndex)
	{
		FSocket* Client = Clients[ClientIndex];
		TArray<uint8>& ReceiveBuffer = ReceivedMessageBuffers.FindOrAdd(Client);
		uint32 DataSize = 0;
		bool bRemoveClient = false;

		while (Client->HasPendingData(DataSize) && DataSize > 0)
		{
			const int32 ChunkSize = static_cast<int32>(FMath::Min<uint32>(DataSize, 64 * 1024));
			TArray<uint8> Chunk;
			Chunk.SetNumUninitialized(ChunkSize);

			int32 BytesRead = 0;
			if (!Client->Recv(Chunk.GetData(), Chunk.Num(), BytesRead) || BytesRead <= 0)
			{
				break;
			}

			Chunk.SetNum(BytesRead, EAllowShrinking::No);
			ReceiveBuffer.Append(Chunk);

			while (true)
			{
				FString JsonPayload;
				bool bHasFrame = false;
				FString FrameError;
				if (!TryParseDapFrame(ReceiveBuffer, JsonPayload, bHasFrame, &FrameError))
				{
					UE_LOG(Angelscript, Warning, TEXT("Removing Angelscript DAP client from %s: %s"), *Client->GetDescription(), *FrameError);
					bRemoveClient = true;
					break;
				}

				if (!bHasFrame)
				{
					break;
				}

				bool bShouldDisconnect = false;
				HandleDapMessage(JsonPayload, Client, bShouldDisconnect);
				if (bShouldDisconnect)
				{
					TrySendingMessages(Client);
					bRemoveClient = true;
					break;
				}
			}

			if (bRemoveClient)
			{
				break;
			}
		}

		if (bRemoveClient)
		{
			RemoveClientState(Client, true);
			CloseAndDestroyClient(Client);
			Clients.RemoveAtSwap(ClientIndex);
			continue;
		}

		TrySendingMessages(Client);
	}
}

void FAngelscriptDebugServer::EmitCompileDiagnostics(
	const FString& Filename,
	const TArray<FAngelscriptDebugDiagnosticEntry>& Diagnostics,
	FSocket* TargetClient)
{
	if (!HasAnyClients())
	{
		return;
	}

	for (const FAngelscriptDebugDiagnosticEntry& Entry : Diagnostics)
	{
		const FString Severity = Entry.bIsError ? TEXT("error") : (Entry.bIsInfo ? TEXT("info") : TEXT("warning"));
		const FString Category = Entry.bIsError ? TEXT("stderr") : TEXT("console");
		const FString Output = FString::Printf(
			TEXT("%s(%d,%d): %s: %s\n"),
			*Filename,
			Entry.Line,
			Entry.Character,
			*Severity,
			*Entry.Message);

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetStringField(TEXT("category"), Category);
		Body->SetStringField(TEXT("output"), Output);
		if (!Filename.IsEmpty())
		{
			TSharedRef<FJsonObject> SourceObj = MakeShared<FJsonObject>();
			SourceObj->SetStringField(TEXT("name"), FPaths::GetCleanFilename(Filename));
			SourceObj->SetStringField(TEXT("path"), Filename);
			Body->SetObjectField(TEXT("source"), SourceObj);
		}
		if (Entry.Line > 0)
		{
			Body->SetNumberField(TEXT("line"), Entry.Line);
		}
		if (Entry.Character > 0)
		{
			Body->SetNumberField(TEXT("column"), Entry.Character);
		}

		SendDapEvent(TargetClient, TEXT("output"), Body);
	}
}

void FAngelscriptDebugServer::HandleDapMessage(const FString& JsonPayload, FSocket* Client, bool& bOutShouldDisconnect)
{
	bOutShouldDisconnect = false;

	TSharedPtr<FJsonObject> MessageObj;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonPayload);
	if (!FJsonSerializer::Deserialize(Reader, MessageObj) || !MessageObj.IsValid())
	{
		UE_LOG(Angelscript, Warning, TEXT("Failed to parse DAP JSON payload."));
		return;
	}

	FString MessageType;
	if (!MessageObj->TryGetStringField(TEXT("type"), MessageType) || MessageType != TEXT("request"))
	{
		return;
	}

	int32 RequestSeq = 0;
	MessageObj->TryGetNumberField(TEXT("seq"), RequestSeq);

	FString Command;
	if (!MessageObj->TryGetStringField(TEXT("command"), Command))
	{
		SendDapResponse(Client, RequestSeq, TEXT(""), false, nullptr, TEXT("Missing DAP command field."));
		return;
	}

	const TSharedPtr<FJsonObject>* ArgsPtr = nullptr;
	TSharedPtr<FJsonObject> Args = MessageObj->TryGetObjectField(TEXT("arguments"), ArgsPtr) && ArgsPtr != nullptr
		? *ArgsPtr
		: MakeShared<FJsonObject>();

	if (Command == TEXT("initialize"))
	{
		TSharedRef<FJsonObject> Caps = MakeShared<FJsonObject>();
		Caps->SetBoolField(TEXT("supportsConfigurationDoneRequest"), true);
		Caps->SetBoolField(TEXT("supportsConditionalBreakpoints"), true);
		Caps->SetBoolField(TEXT("supportsLogPoints"), true);
		Caps->SetBoolField(TEXT("supportsExceptionInfoRequest"), true);
#if PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER
		Caps->SetBoolField(TEXT("supportsDataBreakpoints"), true);
#else
		Caps->SetBoolField(TEXT("supportsDataBreakpoints"), false);
#endif
		Caps->SetBoolField(TEXT("supportsEvaluateForHovers"), true);
		Caps->SetBoolField(TEXT("supportsTerminateRequest"), true);

		TArray<TSharedPtr<FJsonValue>> ExceptionFilters;
		ExceptionFilters.Add(MakeShared<FJsonValueObject>(MakeExceptionFilterJson(TEXT("all"), TEXT("All Exceptions"), true)));
		ExceptionFilters.Add(MakeShared<FJsonValueObject>(MakeExceptionFilterJson(TEXT("uncaught"), TEXT("Uncaught Exceptions"), true)));
		Caps->SetArrayField(TEXT("exceptionBreakpointFilters"), ExceptionFilters);

		SendDapResponse(Client, RequestSeq, Command, true, Caps);
	}
	else if (Command == TEXT("attach") || Command == TEXT("launch"))
	{
		const bool bIsFirstDebuggingClient = ClientsThatAreDebugging.Num() == 0;
		if (bIsFirstDebuggingClient)
		{
			Session.ClearAllBreakpoints();
		}
		ClientsThatAreDebugging.AddUnique(Client);
		Session.BeginSession();

		SendDapResponse(Client, RequestSeq, Command, true);
		// Standard DAP sequence: emit initialized AFTER attach/launch clears stale state
		// so client setBreakpoints / setExceptionBreakpoints are never wiped by attach.
		SendDapEvent(Client, TEXT("initialized"), nullptr);
	}
	else if (Command == TEXT("configurationDone"))
	{
		bHasConfiguredClient = true;
		SendDapResponse(Client, RequestSeq, Command, true);
	}
	else if (Command == TEXT("setBreakpoints"))
	{
		FString SourcePath;
		FString SourceName;
		const TSharedPtr<FJsonObject>* SourceObjPtr = nullptr;
		if (Args->TryGetObjectField(TEXT("source"), SourceObjPtr) && SourceObjPtr != nullptr && (*SourceObjPtr).IsValid())
		{
			(*SourceObjPtr)->TryGetStringField(TEXT("path"), SourcePath);
			(*SourceObjPtr)->TryGetStringField(TEXT("name"), SourceName);
		}

		TArray<FAngelscriptSourceBreakpointRequest> Requests;
		const TArray<TSharedPtr<FJsonValue>>* BpArrayPtr = nullptr;
		if (Args->TryGetArrayField(TEXT("breakpoints"), BpArrayPtr) && BpArrayPtr != nullptr)
		{
			for (const TSharedPtr<FJsonValue>& Val : *BpArrayPtr)
			{
				const TSharedPtr<FJsonObject>* BpObjPtr = nullptr;
				if (Val.IsValid() && Val->TryGetObject(BpObjPtr) && BpObjPtr != nullptr && (*BpObjPtr).IsValid())
				{
					FAngelscriptSourceBreakpointRequest Req;
					(*BpObjPtr)->TryGetNumberField(TEXT("line"), Req.Line);
					(*BpObjPtr)->TryGetStringField(TEXT("condition"), Req.Condition);
					(*BpObjPtr)->TryGetStringField(TEXT("logMessage"), Req.LogMessage);
					Requests.Add(MoveTemp(Req));
				}
			}
		}

		TArray<FAngelscriptResolvedBreakpoint> Resolved;
		Session.SetSourceBreakpoints(SourcePath, SourceName, Requests, Resolved);

		TArray<TSharedPtr<FJsonValue>> BpJsonList;
		BpJsonList.Reserve(Resolved.Num());
		for (const FAngelscriptResolvedBreakpoint& Item : Resolved)
		{
			TSharedRef<FJsonObject> BpJson = MakeShared<FJsonObject>();
			BpJson->SetNumberField(TEXT("id"), Item.Id);
			BpJson->SetBoolField(TEXT("verified"), Item.bVerified);
			BpJson->SetNumberField(TEXT("line"), Item.Line);
			if (!Item.SourcePath.IsEmpty())
			{
				TSharedRef<FJsonObject> ResSource = MakeShared<FJsonObject>();
				ResSource->SetStringField(TEXT("name"), FPaths::GetCleanFilename(Item.SourcePath));
				ResSource->SetStringField(TEXT("path"), Item.SourcePath);
				BpJson->SetObjectField(TEXT("source"), ResSource);
			}
			if (!Item.Message.IsEmpty())
			{
				BpJson->SetStringField(TEXT("message"), Item.Message);
			}
			BpJsonList.Add(MakeShared<FJsonValueObject>(BpJson));
		}

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetArrayField(TEXT("breakpoints"), BpJsonList);
		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("setExceptionBreakpoints"))
	{
		TArray<FString> Filters;
		const TArray<TSharedPtr<FJsonValue>>* FiltersPtr = nullptr;
		if (Args->TryGetArrayField(TEXT("filters"), FiltersPtr) && FiltersPtr != nullptr)
		{
			for (const TSharedPtr<FJsonValue>& Val : *FiltersPtr)
			{
				FString FilterStr;
				if (Val.IsValid() && Val->TryGetString(FilterStr))
				{
					Filters.Add(MoveTemp(FilterStr));
				}
			}
		}

		Session.SetExceptionFilters(Filters);
		SendDapResponse(Client, RequestSeq, Command, true);
	}
	else if (Command == TEXT("exceptionInfo"))
	{
		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		const FString ExceptionId = Session.GetLastExceptionId().IsEmpty()
			? TEXT("AngelscriptException")
			: Session.GetLastExceptionId();
		Body->SetStringField(TEXT("exceptionId"), ExceptionId);
		if (!Session.GetLastExceptionDescription().IsEmpty())
		{
			Body->SetStringField(TEXT("description"), Session.GetLastExceptionDescription());
		}
		Body->SetStringField(TEXT("breakMode"), TEXT("always"));
		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("dataBreakpointInfo"))
	{
		int32 VariablesReference = 0;
		Args->TryGetNumberField(TEXT("variablesReference"), VariablesReference);

		FString Name;
		Args->TryGetStringField(TEXT("name"), Name);

		int32 FrameId = 0;
		Args->TryGetNumberField(TEXT("frameId"), FrameId);

		FString LookupPath;
		if (VariablesReference > 0)
		{
			if (const FVariableRefEntry* Entry = VariableReferences.Find(VariablesReference))
			{
				FrameId = Entry->FrameId;
				LookupPath = BuildChildVariablePath(Entry->Path, Name);
			}
		}
		if (LookupPath.IsEmpty())
		{
			LookupPath = FString::Printf(TEXT("%d:%s"), FrameId, *Name);
		}

		FAngelscriptDataBreakpointInfo Info;
		const bool bResolved = Session.QueryDataBreakpointInfo(LookupPath, FrameId, Info);

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		if (bResolved && Info.bSupported)
		{
			Body->SetStringField(TEXT("dataId"), Info.DataId);
			Body->SetStringField(TEXT("description"), Info.Description);
			TArray<TSharedPtr<FJsonValue>> AccessTypes;
			for (const FString& AccessType : Info.AccessTypes)
			{
				AccessTypes.Add(MakeShared<FJsonValueString>(AccessType));
			}
			Body->SetArrayField(TEXT("accessTypes"), AccessTypes);
			Body->SetBoolField(TEXT("canPersist"), Info.bCanPersist);
		}
		else
		{
			Body->SetField(TEXT("dataId"), MakeShared<FJsonValueNull>());
			Body->SetStringField(TEXT("description"), Info.Description.IsEmpty() ? TEXT("Data breakpoint not supported for this expression.") : Info.Description);
		}

		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("setDataBreakpoints"))
	{
		TArray<FAngelscriptDataBreakpoint> NewDataBreakpoints;
		TArray<TSharedPtr<FJsonValue>> ResponseBreakpoints;

		const TArray<TSharedPtr<FJsonValue>>* BpArrayPtr = nullptr;
		if (Args->TryGetArrayField(TEXT("breakpoints"), BpArrayPtr) && BpArrayPtr != nullptr)
		{
			int32 NextDataBpId = 1;
			for (const TSharedPtr<FJsonValue>& Val : *BpArrayPtr)
			{
				const TSharedPtr<FJsonObject>* BpObjPtr = nullptr;
				if (!Val.IsValid() || !Val->TryGetObject(BpObjPtr) || BpObjPtr == nullptr || !(*BpObjPtr).IsValid())
				{
					continue;
				}

				FString DataId;
				(*BpObjPtr)->TryGetStringField(TEXT("dataId"), DataId);

				FString HitCondition;
				(*BpObjPtr)->TryGetStringField(TEXT("hitCondition"), HitCondition);

				TSharedRef<FJsonObject> ResObj = MakeShared<FJsonObject>();
				const int32 AssignedId = NextDataBpId++;
				ResObj->SetNumberField(TEXT("id"), AssignedId);

				uint64 Address = 0;
				uint8 Size = 0;
				FString Name;
#if !(PLATFORM_WINDOWS && WITH_AS_DEBUGSERVER)
				ResObj->SetBoolField(TEXT("verified"), false);
				ResObj->SetStringField(TEXT("message"), TEXT("Hardware data breakpoints are only supported on Windows."));
#else
				if (NewDataBreakpoints.Num() >= DATA_BREAKPOINT_HARDWARE_LIMIT)
				{
					ResObj->SetBoolField(TEXT("verified"), false);
					ResObj->SetStringField(TEXT("message"), TEXT("Hardware data breakpoint limit (4) exceeded."));
				}
				else if (!FAngelscriptDebugSession::TryParseDataBreakpointId(DataId, Address, Size, Name))
				{
					ResObj->SetBoolField(TEXT("verified"), false);
					ResObj->SetStringField(TEXT("message"), TEXT("Invalid data breakpoint dataId."));
				}
				else
				{
					FAngelscriptDataBreakpoint Bp;
					Bp.Id = AssignedId;
					Bp.Address = Address;
					Bp.AddressSize = Size;
					Bp.Name = Name;
					int32 ParsedHitCount = 0;
					if (!HitCondition.IsEmpty() && LexTryParseString(ParsedHitCount, *HitCondition.TrimStartAndEnd()) && ParsedHitCount > 0)
					{
						Bp.HitCount = static_cast<int8>(FMath::Clamp(ParsedHitCount, 1, 127));
					}
					NewDataBreakpoints.Add(MoveTemp(Bp));
					ResObj->SetBoolField(TEXT("verified"), true);
				}
#endif

				ResponseBreakpoints.Add(MakeShared<FJsonValueObject>(ResObj));
			}
		}

		Session.SetDataBreakpoints(NewDataBreakpoints);

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetArrayField(TEXT("breakpoints"), ResponseBreakpoints);
		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("threads"))
	{
		TSharedRef<FJsonObject> ThreadObj = MakeShared<FJsonObject>();
		ThreadObj->SetNumberField(TEXT("id"), DefaultAngelscriptThreadId);
		ThreadObj->SetStringField(TEXT("name"), TEXT("Angelscript Main Thread"));

		TArray<TSharedPtr<FJsonValue>> Threads;
		Threads.Add(MakeShared<FJsonValueObject>(ThreadObj));

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetArrayField(TEXT("threads"), Threads);
		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("stackTrace"))
	{
		int32 StartFrame = 0;
		int32 Levels = 0;
		Args->TryGetNumberField(TEXT("startFrame"), StartFrame);
		Args->TryGetNumberField(TEXT("levels"), Levels);

		TArray<FAngelscriptCallFrame> AllFrames;
		Session.BuildCallStack(AllFrames);

		const int32 TotalFrames = AllFrames.Num();
		const int32 BeginIdx = FMath::Clamp(StartFrame, 0, TotalFrames);
		const int32 EndIdx = Levels > 0 ? FMath::Min(BeginIdx + Levels, TotalFrames) : TotalFrames;

		TArray<TSharedPtr<FJsonValue>> FrameArray;
		FrameArray.Reserve(EndIdx - BeginIdx);
		for (int32 i = BeginIdx; i < EndIdx; ++i)
		{
			const FAngelscriptCallFrame& Frame = AllFrames[i];
			TSharedRef<FJsonObject> FrameObj = MakeShared<FJsonObject>();
			FrameObj->SetNumberField(TEXT("id"), Frame.FrameId);
			FrameObj->SetStringField(TEXT("name"), Frame.Name);
			FrameObj->SetNumberField(TEXT("line"), Frame.LineNumber);
			FrameObj->SetNumberField(TEXT("column"), Frame.Column);

			if (!Frame.Source.IsEmpty())
			{
				TSharedRef<FJsonObject> SourceObj = MakeShared<FJsonObject>();
				SourceObj->SetStringField(TEXT("name"), FPaths::GetCleanFilename(Frame.Source));
				SourceObj->SetStringField(TEXT("path"), Frame.Source);
				FrameObj->SetObjectField(TEXT("source"), SourceObj);
			}

			FrameArray.Add(MakeShared<FJsonValueObject>(FrameObj));
		}

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetArrayField(TEXT("stackFrames"), FrameArray);
		Body->SetNumberField(TEXT("totalFrames"), TotalFrames);
		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("scopes"))
	{
		int32 FrameId = 0;
		Args->TryGetNumberField(TEXT("frameId"), FrameId);

		TArray<TSharedPtr<FJsonValue>> ScopesArray;

		auto AddScope = [&](const FString& ScopeName, const FString& PathPrefix, const FString& PresentationHint, bool bExpensive)
		{
			const int32 Ref = RegisterVariableReference(FString::Printf(TEXT("%d:%s"), FrameId, *PathPrefix), FrameId);
			TSharedRef<FJsonObject> ScopeObj = MakeShared<FJsonObject>();
			ScopeObj->SetStringField(TEXT("name"), ScopeName);
			ScopeObj->SetNumberField(TEXT("variablesReference"), Ref);
			ScopeObj->SetBoolField(TEXT("expensive"), bExpensive);
			if (!PresentationHint.IsEmpty())
			{
				ScopeObj->SetStringField(TEXT("presentationHint"), PresentationHint);
			}
			ScopesArray.Add(MakeShared<FJsonValueObject>(ScopeObj));
		};

		AddScope(TEXT("Locals"), TEXT("%local%"), TEXT("locals"), false);
		AddScope(TEXT("This"), TEXT("%this%"), TEXT(""), false);
		AddScope(TEXT("Module Globals"), TEXT("%module%"), TEXT("globals"), false);

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetArrayField(TEXT("scopes"), ScopesArray);
		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("variables"))
	{
		int32 VariablesReference = 0;
		int32 StartIndex = 0;
		int32 CountLimit = 0;
		Args->TryGetNumberField(TEXT("variablesReference"), VariablesReference);
		Args->TryGetNumberField(TEXT("start"), StartIndex);
		Args->TryGetNumberField(TEXT("count"), CountLimit);

		TArray<TSharedPtr<FJsonValue>> VariablesArray;
		if (const FVariableRefEntry* Entry = VariableReferences.Find(VariablesReference))
		{
			const FString EntryPath = Entry->Path;
			const int32 EntryFrameId = Entry->FrameId;

			FDebuggerScope Scope;
			if (Session.GetDebuggerScope(EntryPath, Scope))
			{
				const int32 TotalValues = Scope.Values.Num();
				const int32 BeginIdx = FMath::Clamp(StartIndex, 0, TotalValues);
				const int32 EndIdx = CountLimit > 0 ? FMath::Min(BeginIdx + CountLimit, TotalValues) : TotalValues;
				VariablesArray.Reserve(EndIdx - BeginIdx);
				for (int32 ValueIdx = BeginIdx; ValueIdx < EndIdx; ++ValueIdx)
				{
					const FDebuggerValue& Value = Scope.Values[ValueIdx];
					TSharedRef<FJsonObject> VarObj = MakeShared<FJsonObject>();
					VarObj->SetStringField(TEXT("name"), Value.Name);
					VarObj->SetStringField(TEXT("value"), Value.Value);
					VarObj->SetStringField(TEXT("type"), Value.Type);

					const FString ChildPath = BuildChildVariablePath(EntryPath, Value.Name);
					VarObj->SetStringField(TEXT("evaluateName"), ChildPath);

					int32 ChildRef = 0;
					if (Value.bHasMembers)
					{
						ChildRef = RegisterVariableReference(ChildPath, EntryFrameId);
					}
					VarObj->SetNumberField(TEXT("variablesReference"), ChildRef);

					const uint64 Addr = reinterpret_cast<uint64>(Value.GetAddressToMonitor());
					if (Addr != 0)
					{
						VarObj->SetStringField(TEXT("memoryReference"), FString::Printf(TEXT("0x%llx"), Addr));
					}

					VariablesArray.Add(MakeShared<FJsonValueObject>(VarObj));
				}
			}
		}

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetArrayField(TEXT("variables"), VariablesArray);
		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("evaluate"))
	{
		FString Expression;
		Args->TryGetStringField(TEXT("expression"), Expression);

		int32 FrameId = 0;
		Args->TryGetNumberField(TEXT("frameId"), FrameId);

		FAngelscriptEvaluatedValue EvalVal;
		if (Session.EvaluateExpression(Expression, FrameId, EvalVal))
		{
			TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
			Body->SetStringField(TEXT("result"), EvalVal.Value);
			Body->SetStringField(TEXT("type"), EvalVal.Type);

			int32 ChildRef = 0;
			if (EvalVal.bHasMembers)
			{
				const FString FullPath = Expression.Contains(TEXT(":"))
					? Expression
					: FString::Printf(TEXT("%d:%s"), FrameId, *Expression);
				ChildRef = RegisterVariableReference(FullPath, FrameId);
			}
			Body->SetNumberField(TEXT("variablesReference"), ChildRef);

			if (EvalVal.ValueAddress != 0)
			{
				Body->SetStringField(TEXT("memoryReference"), FString::Printf(TEXT("0x%llx"), EvalVal.ValueAddress));
			}

			SendDapResponse(Client, RequestSeq, Command, true, Body);
		}
		else
		{
			SendDapResponse(
				Client,
				RequestSeq,
				Command,
				false,
				nullptr,
				FString::Printf(TEXT("Unable to evaluate expression '%s'."), *Expression));
		}
	}
	else if (Command == TEXT("continue"))
	{
		Session.RequestContinue();

		TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
		Body->SetBoolField(TEXT("allThreadsContinued"), true);
		SendDapResponse(Client, RequestSeq, Command, true, Body);
	}
	else if (Command == TEXT("next"))
	{
		Session.RequestStepOver();
		SendDapResponse(Client, RequestSeq, Command, true);
	}
	else if (Command == TEXT("stepIn"))
	{
		Session.RequestStepIn();
		SendDapResponse(Client, RequestSeq, Command, true);
	}
	else if (Command == TEXT("stepOut"))
	{
		Session.RequestStepOut();
		SendDapResponse(Client, RequestSeq, Command, true);
	}
	else if (Command == TEXT("pause"))
	{
		Session.RequestPause();
		SendDapResponse(Client, RequestSeq, Command, true);
	}
	else if (Command == TEXT("disconnect"))
	{
		SendDapResponse(Client, RequestSeq, Command, true);
		bOutShouldDisconnect = true;
	}
	else if (Command == TEXT("terminate"))
	{
		SendDapResponse(Client, RequestSeq, Command, true);
		SendDapEvent(Client, TEXT("terminated"), nullptr);
		bOutShouldDisconnect = true;
	}
	else
	{
		SendDapResponse(
			Client,
			RequestSeq,
			Command,
			false,
			nullptr,
			FString::Printf(TEXT("Unsupported DAP command '%s'."), *Command));
	}
}

void FAngelscriptDebugServer::SendDapJsonToClient(FSocket* Client, const TSharedRef<FJsonObject>& JsonObj)
{
	if (Client == nullptr)
	{
		return;
	}

	const FString Payload = SerializeJsonObjectToString(JsonObj);
	TArray<uint8> WireBytes;
	if (!SerializeDapFrame(Payload, WireBytes))
	{
		return;
	}

	FQueuedMessage& Msg = QueuedSends.FindOrAdd(Client).Emplace_GetRef();
	Msg.Buffer = MoveTemp(WireBytes);
	TrySendingMessages(Client);
}

void FAngelscriptDebugServer::SendDapJsonToAll(const TSharedRef<FJsonObject>& JsonObj)
{
	if (Clients.Num() == 0)
	{
		return;
	}

	const FString Payload = SerializeJsonObjectToString(JsonObj);
	TArray<uint8> WireBytes;
	if (!SerializeDapFrame(Payload, WireBytes))
	{
		return;
	}

	for (FSocket* Client : Clients)
	{
		if (Client == nullptr)
		{
			continue;
		}
		FQueuedMessage& Msg = QueuedSends.FindOrAdd(Client).Emplace_GetRef();
		Msg.Buffer = WireBytes;
		TrySendingMessages(Client);
	}
}

void FAngelscriptDebugServer::SendDapResponse(
	FSocket* Client,
	int32 RequestSeq,
	const FString& Command,
	bool bSuccess,
	const TSharedPtr<FJsonObject>& Body,
	const FString& ErrorMessage)
{
	TSharedRef<FJsonObject> Resp = MakeShared<FJsonObject>();
	Resp->SetNumberField(TEXT("seq"), NextDapSeq++);
	Resp->SetStringField(TEXT("type"), TEXT("response"));
	Resp->SetNumberField(TEXT("request_seq"), RequestSeq);
	Resp->SetBoolField(TEXT("success"), bSuccess);
	Resp->SetStringField(TEXT("command"), Command);

	if (!bSuccess && !ErrorMessage.IsEmpty())
	{
		Resp->SetStringField(TEXT("message"), ErrorMessage);
	}
	if (Body.IsValid())
	{
		Resp->SetObjectField(TEXT("body"), Body);
	}

	SendDapJsonToClient(Client, Resp);
}

void FAngelscriptDebugServer::SendDapEvent(
	FSocket* TargetClient,
	const FString& EventName,
	const TSharedPtr<FJsonObject>& Body)
{
	TSharedRef<FJsonObject> Evt = MakeShared<FJsonObject>();
	Evt->SetNumberField(TEXT("seq"), NextDapSeq++);
	Evt->SetStringField(TEXT("type"), TEXT("event"));
	Evt->SetStringField(TEXT("event"), EventName);

	if (Body.IsValid())
	{
		Evt->SetObjectField(TEXT("body"), Body);
	}

	if (TargetClient != nullptr)
	{
		SendDapJsonToClient(TargetClient, Evt);
	}
	else
	{
		SendDapJsonToAll(Evt);
	}
}

int32 FAngelscriptDebugServer::RegisterVariableReference(const FString& Path, int32 FrameId)
{
	const int32 Ref = NextVariableReference++;
	VariableReferences.Add(Ref, FVariableRefEntry { Path, FrameId });
	return Ref;
}

void FAngelscriptDebugServer::ClearVariableReferences()
{
	VariableReferences.Empty();
	NextVariableReference = 1;
}

void FAngelscriptDebugServer::TrySendingMessages(FSocket* Client)
{
	TArray<FQueuedMessage>& Queue = QueuedSends.FindOrAdd(Client);
	while (Queue.Num() != 0)
	{
		FQueuedMessage& Msg = Queue[0];
		if (Msg.FirstTry < 0.0)
		{
			Msg.FirstTry = FPlatformTime::Seconds();
		}

		int32 BytesSent = 0;
		if (!Client->Send(Msg.Buffer.GetData(), Msg.Buffer.Num(), BytesSent) || BytesSent <= 0)
		{
			break;
		}

		if (BytesSent < Msg.Buffer.Num())
		{
			Msg.Buffer.RemoveAt(0, BytesSent);
			break;
		}

		Queue.RemoveAt(0);
	}
}
