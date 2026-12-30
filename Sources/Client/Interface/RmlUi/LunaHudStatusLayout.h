#pragma once

// Screen-space layout for the avatar's existing native status sprites.
// No rendering or input dependencies; all hitboxes use the same positions.
namespace LunaHudStatusLayout
{
    struct Box
    {
        int x, y, width, height;
    };

    class Layout
    {
    public:
        Layout() : m_x(250), m_y(80), m_width(0), m_anchored(false) {}

        void Anchor(int x, int y, int width, int height, int screenWidth)
        {
            // Keep the entire row within the visible HUD width.
            if (width <= 0 || height <= 0 || screenWidth <= 0)
                return;
            const int right = x + width < screenWidth ? x + width : screenWidth;
            const int left = x > 0 ? x : 0;
            if (right - left < 20)
                return;
            const int inset = right - left >= 36 ? 8 : 0;
            m_x = left + inset;
            m_y = y + height + 6;
            m_width = right - left - 2 * inset;
            m_anchored = true;
        }

        Box Buff(int index) const
        {
            if (!m_anchored)
                return MakeBox(m_x + index * 22, m_y, 20, 20);
            return Grid(index, m_y, 20, 4);
        }

        Box Wear(int buffCount, int index) const
        {
            if (!m_anchored)
                return MakeBox(m_x + index * 21, m_y + 25, 20, 20);
            return Grid(index, AfterIcons(m_y, buffCount), 20, 4);
        }

        Box Gauge(int buffCount, int wearCount, int index) const
        {
            if (!m_anchored)
                return MakeBox(m_x + index * 110, m_y + 65, 100, 20);
            const int y = AfterIcons(AfterIcons(m_y, buffCount), wearCount);
            return Grid(index, y, 100, 10);
        }

    private:
        int m_x, m_y, m_width;
        bool m_anchored;

        static Box MakeBox(int x, int y, int width, int height)
        {
            Box box = { x, y, width, height };
            return box;
        }

        int Columns(int width, int gap) const
        {
            const int n = (m_width + gap) / (width + gap);
            return n > 0 ? n : 1;
        }

        Box Grid(int index, int y, int width, int gap) const
        {
            const int columns = Columns(width, gap);
            return MakeBox(m_x + (index % columns) * (width + gap),
                y + (index / columns) * 24, width, 20);
        }

        int AfterIcons(int y, int count) const
        {
            if (count <= 0)
                return y;
            const int columns = Columns(20, 4);
            return y + ((count - 1) / columns + 1) * 24;
        }
    };
}
