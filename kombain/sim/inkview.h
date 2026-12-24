#pragma once
// Имитатор InkView: только то, что использует программа; рисует в память и сохраняет PGM
#ifdef __cplusplus
extern "C"{
#endif
typedef struct ifont_s{char*name;int size;void*fd;}ifont;typedef int(*iv_handler)(int,int,int);typedef void(*iv_timerproc)();typedef void(*iv_keyboardhandler)(char*);
#define EVT_INIT 21
#define EVT_EXIT 22
#define EVT_SHOW 23
#define EVT_KEYPRESS 25
#define EVT_KEYRELEASE 26
#define EVT_POINTERUP 29
#define EVT_POINTERDOWN 30
#define IV_KEY_LEFT 0x13
#define IV_KEY_RIGHT 0x14
#define IV_KEY_MENU 0x17
#define IV_KEY_PREV 0x18
#define IV_KEY_NEXT 0x19
#define IV_KEY_HOME 0x1a
#define IV_KEY_BACK 0x1b
#define IV_KEY_PREV2 0x1c
#define IV_KEY_NEXT2 0x1d
#define KBD_NORMAL 0
#define NET_CONNECTED 0x0f00
#define NET_OK 0
int ScreenWidth();int ScreenHeight();ifont*OpenFont(const char*,int,int);void CloseFont(ifont*);void SetFont(const ifont*,int);void DrawString(int,int,const char*);int StringWidth(const char*);void FillArea(int,int,int,int,int);void DrawLine(int,int,int,int,int);void ClearScreen();void FullUpdate();void PartialUpdate(int,int,int,int);void InkViewMain(iv_handler);void CloseApp();int QueryNetwork();int NetMgrPing(void);int NetConnect2(const char*,int);void iv_sleepmode(int);void SetHardTimer(const char*,iv_timerproc,int);void SetWeakTimer(const char*,iv_timerproc,int);void ClearTimer(iv_timerproc);int GetBatteryPower();char*GetDeviceModel();char*GetSoftwareVersion();void OpenKeyboard(const char*,char*,int,int,iv_keyboardhandler);
#ifdef __cplusplus
}
#endif
