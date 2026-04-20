/* 
    tzProgressBar.inc 

    --Functions

    // Starts a progress or countdown bar.
    StartPlayerActionProgress(playerid, const action[], const item[], const callback[], duration, mode = PB_MODE_PROGRESS) 
    
    playerid - The player ID.
    action - Text shown on the bar (e.g., "Eating", "Healing").
    item - Text to append (e.g., "Sandwich"). Pass "" to skip.
    callback - Public function called when the bar finishes.
    duration - Time in seconds.
    mode - PB_MODE_PROGRESS (fills up) or PB_MODE_COUNTDOWN (drains).

    // Stop the bar early
    StopPlayerActionProgress(playerid);
    // Freeze bar
    PausePlayerActionProgress(playerid); 
    // Unfreeze bar
    ResumePlayerActionProgress(playerid); 
    // Returns true/false
    IsPlayerInActionProgress(playerid);   
    // Returns 0.0 - 1.0
    GetPlayerActionProgress(playerid);

*/
#if defined _tzProgressBar_included
    #endinput
#endif

#tryinclude <open.mp>

#if !defined _INC_open_mp
	#error Could not find the latest version of the open.mp includes.
#endif

#define _tzProgressBar_included

#define PB_MODE_PROGRESS    0
#define PB_MODE_COUNTDOWN   1

#define PB_WIDTH_MIN        0.0
#define PB_WIDTH_MAX        94.5
#define PB_TICK_MS          42
#define PB_DURATION_MIN     1
#define PB_DURATION_MAX     60

#define PB_COLOR_BG_OUTER   1094795665
#define PB_COLOR_BG_INNER   673720496
#define PB_COLOR_PROGRESS   193631382
#define PB_COLOR_COUNTDOWN  -162457194
#define PB_COLOR_TEXT       0xFFFFFFFF

//ALS Hook
#if defined _TZPB_OnPlayerDisconnect
    forward _TZPB_OnPlayerDisconnect(playerid, reason);
#endif
#if defined _TZPB_OnPlayerDeath
    forward _TZPB_OnPlayerDeath(playerid, killerid, WEAPON:reason);
#endif
#if defined _TZPB_OnPlayerConnect
    forward _TZPB_OnPlayerConnect(playerid);
#endif

forward _TZPB_Tick(playerid);

static PlayerText:_pb_Draw[MAX_PLAYERS][4];
static tzTimer:_pb_Timer[MAX_PLAYERS] = { tzTimer:INVALID_TIMER, ... };
static Float:_pb_Value[MAX_PLAYERS];
static _pb_Mode[MAX_PLAYERS];
static _pb_Duration[MAX_PLAYERS];//in seconds
static _pb_Paused[MAX_PLAYERS];
static _pb_Callback[MAX_PLAYERS][32];
static _pb_ActionName[MAX_PLAYERS][32];
static _pb_ActionItem[MAX_PLAYERS][32];

stock bool:IsPlayerInActionProgress(playerid) {
    return (_:_pb_Timer[playerid] != INVALID_TIMER);
}

stock Float:GetPlayerActionProgress(playerid) {
    return (_pb_Value[playerid] - PB_WIDTH_MIN) / (PB_WIDTH_MAX - PB_WIDTH_MIN);
}

stock bool:StartPlayerActionProgress(playerid, const action[], const item[], const callback[], duration, mode = PB_MODE_PROGRESS) {
    if (!IsPlayerConnected(playerid)) return false;

    if (IsPlayerInActionProgress(playerid)) {
        SendClientMessage(playerid, 0x999999FF, "[!] You cant do this at this moment.");
        return false;
    }

    duration = clamp(duration, PB_DURATION_MIN, PB_DURATION_MAX);

    if (_:_pb_Timer[playerid] != INVALID_TIMER) {
        KillTimer(_pb_Timer[playerid]);
        _pb_Timer[playerid] = tzTimer:INVALID_TIMER;
    }

    _pb_Mode[playerid] = mode;
    _pb_Duration[playerid] = duration;
    _pb_Paused[playerid] = false;
    _pb_Value[playerid] = (mode == PB_MODE_COUNTDOWN) ? PB_WIDTH_MAX : PB_WIDTH_MIN;

    new fillColor = (mode == PB_MODE_COUNTDOWN) ? PB_COLOR_COUNTDOWN : PB_COLOR_PROGRESS;
    PlayerTextDrawColour(playerid, _pb_Draw[playerid][2], fillColor);

    strcopy(_pb_Callback[playerid], callback, 32);
    strcopy(_pb_ActionName[playerid], action, 32);
    strcopy(_pb_ActionItem[playerid], item, 32);

    for (new i = 0; i < 4; i++)
        PlayerTextDrawShow(playerid, _pb_Draw[playerid][i]);

    _pb_Timer[playerid] = tzTimer:SetTimerEx("_TZPB_Tick", PB_TICK_MS, true, "i", playerid);
    return true;
}

stock void:StopPlayerActionProgress(playerid) {
    if (!IsPlayerInActionProgress(playerid))
        return;

    KillTimer(_pb_Timer[playerid]);
    _pb_Timer[playerid] = tzTimer:INVALID_TIMER;

    _tzpb_ResetState(playerid);
    _tzpb_HideBar(playerid);
}

stock void:PausePlayerActionProgress(playerid) {
    if (IsPlayerInActionProgress(playerid))
        _pb_Paused[playerid] = true;
}

stock void:ResumePlayerActionProgress(playerid) {
    if (IsPlayerInActionProgress(playerid))
        _pb_Paused[playerid] = false;
}

public _TZPB_Tick(playerid)
{
    if (!IsPlayerConnected(playerid)) {
        if (_:_pb_Timer[playerid] != INVALID_TIMER) {
            KillTimer(_pb_Timer[playerid]);
            _pb_Timer[playerid] = tzTimer:INVALID_TIMER;
        }
        return 0;
    }

    if (_pb_Paused[playerid]) return 1;

    new duration = _pb_Duration[playerid], mode = _pb_Mode[playerid], label[128];
    new Float:barval = (PB_WIDTH_MAX - PB_WIDTH_MIN) / (duration * 1000 / PB_TICK_MS);
    if(mode == PB_MODE_COUNTDOWN) 
        _pb_Value[playerid] -= barval;
    else
        _pb_Value[playerid] += barval;

    PlayerTextDrawTextSize(playerid, _pb_Draw[playerid][2], _pb_Value[playerid], 10.0);

    if (_pb_ActionItem[playerid][0] != EOS && strcmp(_pb_ActionItem[playerid], "None") != 0)
        format(label, sizeof label, "%s %s", _pb_ActionName[playerid], _pb_ActionItem[playerid]);
    else
        format(label, sizeof label, "%s...", _pb_ActionName[playerid]);

    PlayerTextDrawSetString(playerid, _pb_Draw[playerid][3], label);
    PlayerTextDrawShow(playerid, _pb_Draw[playerid][2]);
    PlayerTextDrawShow(playerid, _pb_Draw[playerid][3]);

    new bool:done = (mode == PB_MODE_COUNTDOWN) ? (_pb_Value[playerid] <= PB_WIDTH_MIN + 0.001) : (_pb_Value[playerid] >= PB_WIDTH_MAX - 0.001);

    if (done) {
        KillTimer(_pb_Timer[playerid]);
        _pb_Timer[playerid] = tzTimer:INVALID_TIMER;

        _tzpb_HideBar(playerid);
        _tzpb_ResetState(playerid);

        if (IsPlayerConnected(playerid))
            CallLocalFunction(_pb_Callback[playerid], "d", playerid);
    }

    return 1;
}

static stock void:_tzpb_HideBar(playerid) {
    PlayerTextDrawTextSize(playerid, _pb_Draw[playerid][2], PB_WIDTH_MIN, 10.0);
    PlayerTextDrawSetString(playerid, _pb_Draw[playerid][3], " ");
    for (new i = 0; i < 4; i++)
        PlayerTextDrawHide(playerid, _pb_Draw[playerid][i]);
}

static stock void:_tzpb_ResetState(playerid) {
    _pb_Value[playerid]     = PB_WIDTH_MIN;
    _pb_Paused[playerid]    = false;
    _pb_ActionItem[playerid][0] = EOS;
}

public OnPlayerConnect(playerid) {
    _pb_Draw[playerid][0] = CreatePlayerTextDraw(playerid, 271.000, 388.000, "ld_dual:white");
    PlayerTextDrawLetterSize(playerid, _pb_Draw[playerid][0], 0.600, 2.000);
    PlayerTextDrawTextSize(playerid, _pb_Draw[playerid][0], 98.199, 16.000);
    PlayerTextDrawAlignment(playerid, _pb_Draw[playerid][0], TEXT_DRAW_ALIGN_LEFT);
    PlayerTextDrawColour(playerid, _pb_Draw[playerid][0], PB_COLOR_BG_OUTER);
    PlayerTextDrawUseBox(playerid, _pb_Draw[playerid][0], true);
    PlayerTextDrawBoxColour(playerid, _pb_Draw[playerid][0], 100);
    PlayerTextDrawSetShadow(playerid, _pb_Draw[playerid][0], 0);
    PlayerTextDrawSetOutline(playerid, _pb_Draw[playerid][0], 1);
    PlayerTextDrawBackgroundColour(playerid, _pb_Draw[playerid][0], 255);
    PlayerTextDrawFont(playerid, _pb_Draw[playerid][0], TEXT_DRAW_FONT_SPRITE_DRAW);
    PlayerTextDrawSetProportional(playerid, _pb_Draw[playerid][0], true);

    _pb_Draw[playerid][1] = CreatePlayerTextDraw(playerid, 273.000, 391.000, "ld_dual:white");
    PlayerTextDrawLetterSize(playerid, _pb_Draw[playerid][1], 0.600, 2.000);
    PlayerTextDrawTextSize(playerid, _pb_Draw[playerid][1], 94.000, 10.000);
    PlayerTextDrawAlignment(playerid, _pb_Draw[playerid][1], TEXT_DRAW_ALIGN_LEFT);
    PlayerTextDrawColour(playerid, _pb_Draw[playerid][1], PB_COLOR_BG_INNER);
    PlayerTextDrawUseBox(playerid, _pb_Draw[playerid][1], true);
    PlayerTextDrawBoxColour(playerid, _pb_Draw[playerid][1], 100);
    PlayerTextDrawSetShadow(playerid, _pb_Draw[playerid][1], 0);
    PlayerTextDrawSetOutline(playerid, _pb_Draw[playerid][1], 1);
    PlayerTextDrawBackgroundColour(playerid, _pb_Draw[playerid][1], 255);
    PlayerTextDrawFont(playerid, _pb_Draw[playerid][1], TEXT_DRAW_FONT_SPRITE_DRAW);
    PlayerTextDrawSetProportional(playerid, _pb_Draw[playerid][1], true);

    _pb_Draw[playerid][2] = CreatePlayerTextDraw(playerid, 273.000, 391.000, "ld_dual:white");
    PlayerTextDrawLetterSize(playerid, _pb_Draw[playerid][2], 0.600, 2.000);
    PlayerTextDrawTextSize(playerid, _pb_Draw[playerid][2], -0.500, 10.000);
    PlayerTextDrawAlignment(playerid, _pb_Draw[playerid][2], TEXT_DRAW_ALIGN_LEFT);
    PlayerTextDrawColour(playerid, _pb_Draw[playerid][2], PB_COLOR_PROGRESS);
    PlayerTextDrawUseBox(playerid, _pb_Draw[playerid][2], true);
    PlayerTextDrawBoxColour(playerid, _pb_Draw[playerid][2], 100);
    PlayerTextDrawSetShadow(playerid, _pb_Draw[playerid][2], 0);
    PlayerTextDrawSetOutline(playerid, _pb_Draw[playerid][2], 1);
    PlayerTextDrawBackgroundColour(playerid, _pb_Draw[playerid][2], 255);
    PlayerTextDrawFont(playerid, _pb_Draw[playerid][2], TEXT_DRAW_FONT_SPRITE_DRAW);
    PlayerTextDrawSetProportional(playerid, _pb_Draw[playerid][2], true);

    _pb_Draw[playerid][3] = CreatePlayerTextDraw(playerid, 320.000, 393.000, "");
    PlayerTextDrawLetterSize(playerid, _pb_Draw[playerid][3], 0.154, 0.649);
    PlayerTextDrawTextSize(playerid, _pb_Draw[playerid][3], 16.500, 90.500);
    PlayerTextDrawAlignment(playerid, _pb_Draw[playerid][3], TEXT_DRAW_ALIGN_CENTER);
    PlayerTextDrawColour(playerid, _pb_Draw[playerid][3], PB_COLOR_TEXT);
    PlayerTextDrawSetShadow(playerid, _pb_Draw[playerid][3], 0);
    PlayerTextDrawSetOutline(playerid, _pb_Draw[playerid][3], 0);
    PlayerTextDrawBackgroundColour(playerid, _pb_Draw[playerid][3], 255);
    PlayerTextDrawFont(playerid, _pb_Draw[playerid][3], TEXT_DRAW_FONT_2);
    PlayerTextDrawSetProportional(playerid, _pb_Draw[playerid][3], true);

    _pb_Timer[playerid]   = tzTimer:INVALID_TIMER;
    _pb_Value[playerid]   = PB_WIDTH_MIN;
    _pb_Paused[playerid]  = false;

    #if defined _TZPB_OnPlayerConnect
        return _TZPB_OnPlayerConnect(playerid);
    #else
        return 1;
    #endif
}

public OnPlayerDeath(playerid, killerid, WEAPON:reason) {
    StopPlayerActionProgress(playerid);
    #if defined _TZPB_OnPlayerDeath
        return _TZPB_OnPlayerDeath(playerid, killerid, reason);
    #else
        return 1;
    #endif
}

public OnPlayerDisconnect(playerid, reason) {
    StopPlayerActionProgress(playerid);
    for (new i = 0; i < 4; i++)
        PlayerTextDrawDestroy(playerid, _pb_Draw[playerid][i]);

    #if defined _TZPB_OnPlayerDisconnect
        return _TZPB_OnPlayerDisconnect(playerid, reason);
    #else
        return 1;
    #endif
}

//ALS Hooks 
#if defined _ALS_OnPlayerDisconnect
	#undef OnPlayerDisconnect
#else
	#define _ALS_OnPlayerDisconnect
#endif

#define OnPlayerDisconnect _TZPB_OnPlayerDisconnect

#if defined _ALS_OnPlayerDeath
    #undef OnPlayerDeath
#else
    #define _ALS_OnPlayerDeath
#endif
#define OnPlayerDeath _TZPB_OnPlayerDeath

#if defined _ALS_OnPlayerConnect
    #undef OnPlayerConnect
#else
    #define _ALS_OnPlayerConnect
#endif
#define OnPlayerConnect _TZPB_OnPlayerConnect