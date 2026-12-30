#pragma once
namespace LunaRmlVending
{
    enum Kind {Owner,Visitor,Goods};
    enum Hit {None,Drag,Close,Sale,Buy,Name,Toggle,Offline,Order,Price,Quantity,Confirm,SlotBase=100};
    struct Point{int x,y;};
    struct Box{int x,y,w,h;};
    inline int Clamp(int x,int a,int b){if(b<a)b=a;return x<a?a:x>b?b:x;}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    constexpr int Slots=30,Icon=40,Cols=6,ShopW=348,OwnerH=454,VisitorH=424,GoodsW=338,GoodsH=258;
    inline int Width(Kind k){return k==Goods?GoodsW:ShopW;}
    inline int Height(Kind k){return k==Goods?GoodsH:k==Owner?OwnerH:VisitorH;}
    inline bool Fits(Kind k,int sw,int sh){return sw>=Width(k)&&sh>=Height(k);}
    inline Box CloseBox(Kind k){return {Width(k)-35,8,24,24};}
    constexpr Box NameBox{12,60,324,29},SaleBox{12,99,160,29},BuyBox{176,99,160,29},GridBox{12,133,324,245},
        OrderBox{174,382,162,28},OfflineBox{12,418,155,27},ToggleBox{174,418,162,27},
        GoodsPriceBox{12,122,314,30},GoodsQuantityBox{12,180,314,30},GoodsCancelBox{12,220,110,28},
        GoodsConfirmBox{130,220,196,28};
    inline Point SlotPoint(int i){return {22+(i%Cols)*52,138+(i/Cols)*48};}
    inline Box SlotBox(int i){const auto p=SlotPoint(i);return {p.x-2,p.y-2,Icon+4,Icon+4};}
    constexpr Point GoodsIcon{15,51};
    inline int ShopHit(Kind k,int tab,int x,int y)
    {
        if(Inside(CloseBox(k),x,y))return Close;
        if(Inside({0,0,Width(k),39},x,y))return Drag;
        if(k==Owner&&Inside(NameBox,x,y))return Name;
        if(Inside(SaleBox,x,y))return Sale;
        if(Inside(BuyBox,x,y))return Buy;
        if(k==Owner)
        {
            if(tab==1&&Inside(OrderBox,x,y))return Order;
            if(Inside(OfflineBox,x,y))return Offline;
            if(Inside(ToggleBox,x,y))return Toggle;
        }
        for(int i=0;i<Slots;++i)
        {
            auto p=SlotPoint(i);
            if(Inside({p.x,p.y,Icon,Icon},x,y))return SlotBase+i;
        }
        return None;
    }
    inline int GoodsHit(int x,int y)
    {
        if(Inside(CloseBox(Goods),x,y)||Inside(GoodsCancelBox,x,y))return Close;
        if(Inside({0,0,GoodsW,39},x,y))return Drag;
        if(Inside(GoodsPriceBox,x,y))return Price;
        if(Inside(GoodsQuantityBox,x,y))return Quantity;
        if(Inside(GoodsConfirmBox,x,y))return Confirm;
        return None;
    }
    inline bool OwnerEnabled(int hit,bool opened,bool anyOrders,bool selection)
    {
        if(hit==Name)return !opened;
        if(hit==Offline)return opened;
        if(hit==Toggle)return opened||anyOrders;
        if(hit==Order)return !opened&&selection;
        return true;
    }
    struct EditGeometry {int x=0,y=0,width=0,height=0;bool saved=false;unsigned long textColor=0;};
    struct Chrome
    {
        bool active=false,over=false;int oldW=0,oldH=0,pressed=None,hover=None,dx=0,dy=0,mx=0,my=0;
        void ResetInput(){pressed=hover=None;over=false;}
    };
}
