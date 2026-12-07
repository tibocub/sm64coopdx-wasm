#ifdef TARGET_WEB

#include <stdio.h>
#include <emscripten.h>
#include "djui.h"
#include "djui_panel.h"
#include "djui_panel_menu.h"
#include "djui_panel_web.h"
#include "djui_panel_join_message.h"
#include "djui_lobby_entry.h"
#include "pc/network/network.h"

// shortcut: these panels' texts are English only, add them to lang/*.ini if the app gets translated users

static struct DjuiPaginated* sList = NULL;
static struct DjuiBase* sCaller = NULL;
static bool sInviting = false;

// The page answers with one web_list_add() per row; a row's tag is its index in that answer.
EM_JS(void, web_list_fill, (int inviting), {
    const rows = inviting ? Module.net.people() : Module.net.games();
    rows.forEach((r, i) => Module.ccall('web_list_add', null,
        ['number', 'string', 'string', 'string', 'number'], [i, r.name, r.label, r.info, r.disabled ? 1 : 0]));
});
EM_JS(void, web_list_pick, (int inviting, int index), {
    if (inviting) { Module.net.invite(index); } else { Module.net.join(index); }
});

static void djui_panel_web_pick(struct DjuiBase* caller) {
    web_list_pick(sInviting, (int)caller->tag);
}

EMSCRIPTEN_KEEPALIVE void web_list_add(int index, char* name, char* label, char* info, int disabled) {
    if (!sList) { return; }
    struct DjuiLobbyEntry* entry = djui_lobby_entry_create(&sList->layout->base, name, label, info, "", disabled, djui_panel_web_pick, NULL, NULL);
    entry->base.tag = index;
}

static void djui_panel_web_refresh(UNUSED struct DjuiBase* caller) {
    if (!sList) { return; }
    djui_base_destroy_children(&sList->layout->base);
    web_list_fill(sInviting);
    if (sList->layout->base.child == NULL) {
        struct DjuiText* text = djui_text_create(&sList->layout->base, sInviting ? "Nobody else has the app open" : "No games found");
        djui_base_set_size_type(&text->base, DJUI_SVT_RELATIVE, DJUI_SVT_RELATIVE);
        djui_base_set_size(&text->base, 1, 1);
        djui_text_set_alignment(text, DJUI_HALIGN_CENTER, DJUI_VALIGN_CENTER);
    }
    djui_paginated_update_page_buttons(sList);
}

static void djui_panel_web_destroy(UNUSED struct DjuiBase* caller) {
    sList = NULL;
}

static void djui_panel_web_list_create(struct DjuiBase* caller, const char* title, bool inviting) {
    sInviting = inviting;
    sCaller = caller;
    struct DjuiThreePanel* panel = djui_panel_menu_create((char*)title, true);
    struct DjuiBase* body = djui_three_panel_get_body(panel);
    struct DjuiBase* defaultBase = NULL;
    {
        sList = djui_paginated_create(body, 8);
        djui_flow_layout_set_margin(sList->layout, 4);

        struct DjuiRect* rect = djui_rect_container_create(body, 64);
        {
            struct DjuiButton* back = djui_button_create(&rect->base, DLANG(MENU, BACK), DJUI_BUTTON_STYLE_BACK, djui_panel_menu_back);
            djui_base_set_size(&back->base, 0.485f, 64);
            djui_base_set_alignment(&back->base, DJUI_HALIGN_LEFT, DJUI_VALIGN_TOP);

            struct DjuiButton* refresh = djui_button_create(&rect->base, DLANG(LOBBIES, REFRESH), DJUI_BUTTON_STYLE_NORMAL, djui_panel_web_refresh);
            djui_base_set_size(&refresh->base, 0.485f, 64);
            djui_base_set_alignment(&refresh->base, DJUI_HALIGN_RIGHT, DJUI_VALIGN_TOP);
            defaultBase = &refresh->base;
        }
        djui_panel_web_refresh(NULL);
    }

    struct DjuiPanel* p = djui_panel_add(caller, panel, defaultBase);
    if (p) { p->on_panel_destroy = djui_panel_web_destroy; }
}

void djui_panel_web_lobbies_create(struct DjuiBase* caller) {
    djui_panel_web_list_create(caller, DLANG(JOIN, JOIN_TITLE), false);
}

void djui_panel_web_invite_create(struct DjuiBase* caller) {
    djui_panel_web_list_create(caller, "INVITE", true);
}

// The page calls these whenever it likes, even mid-frame: only note it, and act on the game's tick.
static bool sJoinPending = false;
static char sPopup[256] = { 0 };

EMSCRIPTEN_KEEPALIVE void web_join_start(void) {
    sJoinPending = true;
}

EMSCRIPTEN_KEEPALIVE void web_popup(char* message) {
    snprintf(sPopup, sizeof(sPopup), "%s", message);
}

void djui_panel_web_update(void) {
    if (sPopup[0] != '\0') {
        djui_popup_create(sPopup, 3);
        sPopup[0] = '\0';
    }
    if (!sJoinPending) { return; }
    sJoinPending = false;
    if (gNetworkType != NT_NONE) { return; }
    // the page is in the game's room: connect
    network_reset_reconnect_and_rehost();
    network_set_system(NS_SOCKET);
    network_init(NT_CLIENT, false);
    djui_panel_join_message_create(sCaller);
}

#endif // TARGET_WEB
