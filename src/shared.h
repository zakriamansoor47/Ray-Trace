//
// Created by Michal Přikryl on 20.09.2025.
// Copyright (c) 2025 slynxcz. All rights reserved.
//
#pragma once
#include <icvar.h>
#include <memory>
#include <schemasystem/schemasystem.h>
#include <vector>
#include <engine2/isource2server.h>
#include <engine2/ivengineserver2.h>
#include <engine2/inetworkserverservice.h>
#include <engine2/igameresourceservice.h>
#include <networksystem/inetworkmessages.h>
#include <gameconfig.h>
#include <igameevents.h>
#include <igameeventsystem.h>

class CGameEntitySystem;

namespace RayTracePlugin::shared
{
    extern ICvar* g_pCVar;
    extern IServerGameDLL* g_pServer;
    extern ISource2Server* g_pSource2Server;
    extern IVEngineServer* g_pEngine;
    extern CSchemaSystem* g_pSchemaSystem;
    extern IGameEventManager2* g_pGameEventManager;
    extern IGameEventSystem* g_pGameEventSystem;
    extern ISource2GameEntities* g_pGameEntities;
    extern INetworkMessages* g_pNetworkMessages;
    extern INetworkServerService* g_pNetworkServerService;
    extern CGameEntitySystem* g_pEntitySystem;
    extern IServerGameClients* g_pGameClients;
    extern CGlobalVars* g_pGlobalVars;
    extern CGameResourceService* g_pGameResourceServiceServer;
    extern CGameConfig *g_pGameConfig;

    CGlobalVars* getGlobalVars();

    extern bool g_bDetoursLoaded;
}
