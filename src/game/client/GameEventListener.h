//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: base class for classes that want to listen for game events; it
//          registers and unregisters itself with the event manager.
//
//=============================================================================//

#if !defined( GAMEEVENTLISTENER_H )
#define GAMEEVENTLISTENER_H

#ifdef _WIN32
#pragma once
#endif

#include <igameevents.h>
#include "cdll_client_int.h"

class CGameEventListener : public IGameEventListener2
{
public:
	CGameEventListener() { ListenForEvents(); }
	virtual ~CGameEventListener() { StopListening(); }

	virtual void StartListening( IGameEventManager2 *pGameEventManager )
	{
		if ( pGameEventManager )
			pGameEventManager->AddListener( this, NULL, false );
	}

	virtual void ListenForEvents()
	{
		StartListening( gameeventmanager );
	}

	virtual void StopListening()
	{
		if ( gameeventmanager )
			gameeventmanager->RemoveListener( this );
	}

	// Implemented by subclasses that care about events.
	virtual void FireGameEvent( IGameEvent *event ) {}
};

#endif // GAMEEVENTLISTENER_H
