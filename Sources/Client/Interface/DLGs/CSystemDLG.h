#ifndef _SYSTEMDLG_
#define _SYSTEMDLG_
#include "TDialog.h"
#include "../RmlUi/LunaRmlSystemMenuLayout.h"
class CSystemDLG : public CTDialog
{
public:
    CSystemDLG();
    virtual ~CSystemDLG();
    virtual unsigned int Process(UINT uiMsg,WPARAM wParam,LPARAM lParam);
    virtual void Draw();
    virtual void Update(POINT mouse);
    virtual void Show();
    virtual void Hide();
protected:
    enum { IID_BTN_EXIT=10, IID_BTN_CONTINUE=11, IID_BTN_GOTO_SELECTAVT=12, IID_BTN_CLOSE=13 };
    bool On_LButtonUP(unsigned iProcID);
private:
    void Execute(LunaRmlSystemMenu::Action action);
    void RequestExit(int mode);
    void RmlApply();
    void RmlRestore();
    void RmlMove(int x,int y);
    bool RmlDraw();
    unsigned RmlProcess(UINT msg,WPARAM wParam,LPARAM lParam);
    bool m_rmlActive=false;
    int m_oldWidth=0,m_oldHeight=0;
    LunaRmlSystemMenu::Action m_hover=LunaRmlSystemMenu::None;
    LunaRmlSystemMenu::Action m_pressed=LunaRmlSystemMenu::None;
    POINT m_dragOffset={0,0};
};
#endif
