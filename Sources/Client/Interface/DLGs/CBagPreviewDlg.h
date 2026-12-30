#ifndef _CBAGPREVIEWDLG_H_
#define _CBAGPREVIEWDLG_H_

#if _MSC_VER > 1000
#pragma once
#endif

#include "TDialog.h"
#include "TEditBox.h"
#include "../RmlUi/LunaRmlBagLayout.h"
#include <memory>

class CWinCtrl;
class CIconItem;

class CBagPreviewDlg : public CTDialog
{
public:
    CBagPreviewDlg();
    virtual ~CBagPreviewDlg();

    virtual unsigned int Process(
        UINT uiMsg,
        WPARAM wParam,
        LPARAM lParam
    );

    virtual void Draw();
    virtual void Show();
    virtual void Hide();

    virtual void Update(POINT mouse);
    using CTDialog::MoveWindow;
    virtual void MoveWindow(POINT pt);

    void SetBagID(int iBagID, int sourceItemNo = 0);
    int GetBagID() const;

    enum
    {
        IID_BTN_CLOSE = 10,

        IID_ZLIST_REWARDS = 30,
        IID_SCROLL_REWARDS = 31,
        IID_SCROLLBOX_REWARDS = 32,

        IID_PANE_REWARDS = 100
    };

protected:
    bool On_LButtonUP(unsigned int uiControlID);
    bool On_LButtonDN(unsigned int uiControlID);

    CWinCtrl* FindChildInPane(
        unsigned int uiPaneID,
        unsigned int uiChildID
    );

private:
    void LoadRewards();

private:
    int m_iBagID;
    int m_sourceItemNo=0;
    std::string m_bagName;
    std::vector<LunaRmlBag::Reward> m_rewards;
    std::vector<std::unique_ptr<CIconItem>> m_icons;
    LunaRmlBag::State m_ui;
    CTEditBox m_search;
    bool m_searchCreated=false;
    void ResolveName();
    void Refilter();
    void PositionSearch();
    void MoveModern(int x,int y);
    void RestoreModern();
    bool DrawModern();
    UINT ProcessModern(UINT msg,WPARAM wp,LPARAM lp);
    void UpdateModern(POINT mouse);
};

#endif