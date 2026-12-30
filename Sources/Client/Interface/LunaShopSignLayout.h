#ifndef LUNA_SHOP_SIGN_LAYOUT_H
#define LUNA_SHOP_SIGN_LAYOUT_H

// A single fixed-size texture keeps every shop sign identical in size.
namespace LunaShopSign
{
    enum
    {
        Width = 256,
        Height = 32,
        TextInset = 12,
        TextTop = 3,
        TextBottom = Height - 3,
        TextWidth = Width - 2 * TextInset
    };
}
#endif
