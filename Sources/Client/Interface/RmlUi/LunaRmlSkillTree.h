#pragma once
#include "LunaRmlSkill.h"
#include "LunaRmlSkillTreeLayout.h"

namespace LunaRmlSkillTree
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    inline bool Fits(int w,int h) { return w>=Width && h>=Height; }
    inline bool Ensure(int w,int h,View& v)
    {
        if(!Fits(w,h)||!LunaRmlDx9::IsReady()) return false;
        const char* key="lunarose_skilltree";
        v.context=Rml::GetContext(key);
        if(!v.context)
        {
            v.context=Rml::CreateContext(key,Rml::Vector2i(w,h));
            if(!v.context) return false;
            v.document=v.context->LoadDocument("3DDATA/UI/RML/skilltree.rml");
            if(v.document) v.document->Show();
        }
        else v.document=v.context->GetDocument(0);
        if(!v.document) return false;
        for(const char* id:{"panel","close","all","active","passive","family","graph","empty",
            "detail","detail_body","up","down","page","sp","action"})
            if(!v.Get(id)) return false;
        return true;
    }
    inline void Button(Rml::Element* e,Rect r,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    {
        LunaRmlSkill::Button(e,{r.x,r.y,r.w,r.h},action,hover,pressed,selected,enabled);
    }
    inline std::string Num(int x) { return std::to_string(x); }
    inline std::string Position(int x,int y,int w,int h)
    {
        return "left:"+Num(x-1)+"px;top:"+Num(y-1)+"px;width:"+Num(w)+"px;height:"+Num(h)+"px;";
    }
    inline void Line(std::string& markup,int x1,int y1,int x2,int y2,bool met)
    {
        const int x=x1<x2?x1:x2, y=y1<y2?y1:y2;
        const int w=x1<x2?x2-x1:x1-x2, h=y1<y2?y2-y1:y1-y2;
        markup+="<div class=\"tree-line";
        if(met) markup+=" met";
        markup+="\" style=\""+Position(x,y,w?w:2,h?h:2)+"\"></div>";
    }
}
