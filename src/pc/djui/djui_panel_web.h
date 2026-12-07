#pragma once
#include "djui.h"

// HyperBrowser build: the page knows who is around (see websocket.c's header), these list them.
void djui_panel_web_lobbies_create(struct DjuiBase* caller);
void djui_panel_web_invite_create(struct DjuiBase* caller);
void djui_panel_web_update(void); // each tick
