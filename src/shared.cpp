//
// Created by Michal Přikryl on 20.09.2025.
// Copyright (c) 2025 slynxcz. All rights reserved.
//
#include "shared.h"
#include <icvar.h>
#include <engine2/inetworkgameserver.h>
#include <engine2/inetworkserverservice.h>
#include <engine2/networkgameserverbase.h>
#include <schemasystem/schemasystem.h>

namespace RayTracePlugin::shared
{
    ICvar* g_pCVar = nullptr;
    IServerGameDLL* g_pServer = nullptr;
    ISource2Server* g_pSource2Server = nullptr;
    IVEngineServer* g_pEngine = nullptr;
    CSchemaSystem* g_pSchemaSystem = nullptr;
    IGameEventManager2* g_pGameEventManager = nullptr;
    IGameEventSystem* g_pGameEventSystem = nullptr;
    ISource2GameEntities* g_pGameEntities = nullptr;
    INetworkMessages* g_pNetworkMessages = nullptr;
    INetworkServerService* g_pNetworkServerService = nullptr;
    CGameEntitySystem* g_pEntitySystem = nullptr;
    IServerGameClients* g_pGameClients = nullptr;
    CGlobalVars *g_pGlobalVars = nullptr;
    CGameResourceService *g_pGameResourceServiceServer = nullptr;
    CGameConfig *g_pGameConfig = nullptr;

    CGlobalVars* getGlobalVars()
    {
        CNetworkGameServerBase* server = g_pNetworkServerService->GetIGameServer();
        if (!server)
            return nullptr;
        if (!g_pGlobalVars)
            g_pGlobalVars = server->GetGlobals();
        return server->GetGlobals();
    }

    bool g_bDetoursLoaded = false;
}
