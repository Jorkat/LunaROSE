#include "stdafx.h"
#include "LunaRmlSystem.h"
#include <RmlUi/Core/SystemInterface.h>
#include <cstddef>

namespace
{
    // Avoid allocating unbounded memory for unexpectedly large clipboard data.
    constexpr size_t MaxUtf8Bytes = 4u * 1024u * 1024u;
    constexpr size_t MaxWideBytes = MaxUtf8Bytes * sizeof(wchar_t) + sizeof(wchar_t);

    class ClipboardScope
    {
    public:
        explicit ClipboardScope(HWND owner)
            : m_open(owner && OpenClipboard(owner) != FALSE) {}
        ~ClipboardScope()
        {
            if (m_open)
                CloseClipboard();
        }
        explicit operator bool() const { return m_open; }

        ClipboardScope(const ClipboardScope&) = delete;
        ClipboardScope& operator=(const ClipboardScope&) = delete;
    private:
        bool m_open;
    };

    class GlobalMemoryLock
    {
    public:
        explicit GlobalMemoryLock(HGLOBAL handle)
            : m_handle(handle), m_data(handle ? GlobalLock(handle) : nullptr) {}
        ~GlobalMemoryLock()
        {
            if (m_data)
                GlobalUnlock(m_handle);
        }
        void* Get() const { return m_data; }

        GlobalMemoryLock(const GlobalMemoryLock&) = delete;
        GlobalMemoryLock& operator=(const GlobalMemoryLock&) = delete;
    private:
        HGLOBAL m_handle;
        void* m_data;
    };

    class LunaSystem final : public Rml::SystemInterface
    {
    public:
        void SetOwner(HWND owner) { m_owner = owner; }

        void SetClipboardText(const Rml::String& text) override
        {
            if (!m_owner || text.size() > MaxUtf8Bytes ||
                text.find('\0') != Rml::String::npos)
                return;

            int wideLength = 0;
            if (!text.empty())
            {
                wideLength = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                    text.data(), static_cast<int>(text.size()), nullptr, 0);
                if (wideLength <= 0)
                    return;
            }

            // CF_UNICODETEXT requires a movable memory block and a NUL
            // terminator. On success Windows owns the memory.
            const SIZE_T bytes = (static_cast<SIZE_T>(wideLength) + 1) * sizeof(wchar_t);
            HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (!memory)
                return;

            bool converted = false;
            {
                GlobalMemoryLock lock(memory);
                auto* destination = static_cast<wchar_t*>(lock.Get());
                if (destination)
                {
                    if (text.empty() ||
                        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                            text.data(), static_cast<int>(text.size()),
                            destination, wideLength) == wideLength)
                    {
                        destination[wideLength] = L'\0';
                        converted = true;
                    }
                }
            }

            if (converted)
            {
                ClipboardScope clipboard(m_owner);
                if (clipboard && EmptyClipboard() &&
                    SetClipboardData(CF_UNICODETEXT, memory))
                {
                    memory = nullptr; // Ownership transferred to Windows.
                }
            }

            if (memory)
                GlobalFree(memory);
        }

        void GetClipboardText(Rml::String& text) override
        {
            text.clear();

            ClipboardScope clipboard(m_owner);
            if (!clipboard)
                return;

            // Windows can synthesize CF_UNICODETEXT from standard text formats.
            HGLOBAL memory = GetClipboardData(CF_UNICODETEXT);
            if (!memory)
                return;

            const SIZE_T bytes = GlobalSize(memory);
            if (bytes < sizeof(wchar_t) || bytes > MaxWideBytes)
                return;

            GlobalMemoryLock lock(memory);
            const auto* source = static_cast<const wchar_t*>(lock.Get());
            if (!source)
                return;

            // A clipboard provider may return malformed or unterminated data.
            // Never scan past its allocated block.
            const size_t capacity = bytes / sizeof(wchar_t);
            size_t length = 0;
            while (length < capacity && source[length] != L'\0')
                ++length;
            if (length == 0 || length == capacity)
                return;

            const int utf8Length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
                source, static_cast<int>(length), nullptr, 0, nullptr, nullptr);

            if (utf8Length <= 0 || static_cast<size_t>(utf8Length) > MaxUtf8Bytes)
                return;

            Rml::String converted(static_cast<size_t>(utf8Length), '\0');
            if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
                source, static_cast<int>(length), &converted[0], utf8Length,
                nullptr, nullptr) == utf8Length)
            {
                text.swap(converted);
            }

            // Destructors unlock then close the clipboard. Clipboard content
            // is never logged. RmlUi owns text after this callback returns.
        }

        // Retain RmlUi's default elapsed time, cursor and logging behavior.
        // The existing LunaROSE cursor and device continue to be game-owned.

    private:
        HWND m_owner = nullptr;
    };

    LunaSystem g_system;
}

Rml::SystemInterface* LunaRmlSystem::GetInterface(HWND owner)
{
    g_system.SetOwner(owner);
    return &g_system;
}
