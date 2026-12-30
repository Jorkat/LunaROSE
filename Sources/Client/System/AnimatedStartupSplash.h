#pragma once

// A native, animated startup overlay. Only this overlay has its own UI
// thread; all TriggerVFS and Direct3D operations remain on the game thread.
#include <windows.h>
#include <objidl.h>
#include <algorithm>
// The Client project defines NOMINMAX. Some Windows SDK GDI+ inline
// implementations still use unqualified min/max; make them available only
// in the GDI+ namespace, without reintroducing Windows macros.
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <process.h>
#include <vector>
#include <memory>
#include <cstring>

#include "../Util/VFSManager.h"

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")

class AnimatedStartupSplash
{
public:
    AnimatedStartupSplash() = default;
    ~AnimatedStartupSplash() { Stop(); }

    AnimatedStartupSplash(const AnimatedStartupSplash&) = delete;
    AnimatedStartupSplash& operator=(const AnimatedStartupSplash&) = delete;

    // Call on the main/game thread after TriggerVFS has been initialised.
    // Exclusive fullscreen D3D9 cannot reliably display a GDI window above
    // the swap chain, so retain the original DDS in that mode.
    bool Start(HWND gameWindow, bool exclusiveFullscreen)
    {
        Stop();

        if (!gameWindow || exclusiveFullscreen)
            return false;

        try
        {
            if (!ReadGif())
            {
                OutputDebugStringA("[Startup GIF] LunaROSE.gif not found or unreadable; using DDS.\n");
                return false;
            }
        }
        catch (...)
        {
            m_bytes.clear();
            return false;
        }

        m_gameWindow = gameWindow;
        m_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        m_ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!m_stop || !m_ready)
        {
            Stop();
            return false;
        }

        m_thread = reinterpret_cast<HANDLE>(_beginthreadex(
            nullptr, 0, &AnimatedStartupSplash::ThreadEntry, this, 0, nullptr));
        if (!m_thread)
        {
            Stop();
            return false;
        }

        // Wait briefly for a decoded image and a created overlay. The worker
        // does not send messages to the game window or touch the D3D device.
        const HANDLE handles[] = { m_ready, m_thread };
        if (WaitForMultipleObjects(2, handles, FALSE, 1500) != WAIT_OBJECT_0)
        {
            OutputDebugStringA("[Startup GIF] Overlay initialization failed; using DDS.\n");
            Stop();
            return false;
        }

        return true;
    }

    // Signal and join, then release the memory backing the GIF.
    // No TerminateThread and no game/VFS resources are owned by the worker.
    void Stop()
    {
        if (m_stop)
            SetEvent(m_stop);
        if (m_thread)
        {
            WaitForSingleObject(m_thread, INFINITE);
            CloseHandle(m_thread);
            m_thread = nullptr;
        }

        if (m_ready)
        {
            CloseHandle(m_ready);
            m_ready = nullptr;
        }
        if (m_stop)
        {
            CloseHandle(m_stop);
            m_stop = nullptr;
        }

        m_bytes.clear();
        m_gameWindow = nullptr;
    }

private:
    struct VfsCloser
    {
        void operator()(VFileHandle* p) const
        {
            if (p) ::VCloseFile(p);
        }
    };

    struct StreamCloser
    {
        void operator()(IStream* p) const
        {
            if (p) p->Release();
        }
    };

    struct ComSession
    {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        ~ComSession()
        {
            if (SUCCEEDED(hr)) CoUninitialize();
        }
    };

    struct GdiPlusSession
    {
        ULONG_PTR token = 0;
        bool started = false;

        GdiPlusSession()
        {
            Gdiplus::GdiplusStartupInput input;
            started = (Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok);
        }

        ~GdiPlusSession()
        {
            if (started) Gdiplus::GdiplusShutdown(token);
        }
    };

    // Double-buffered painting avoids a white flash or flicker between frames.
    // These GDI resources live and die on the overlay thread.
    struct WindowState
    {
        Gdiplus::Image* image;
        HDC bufferDC = nullptr;
        HBITMAP bufferBitmap = nullptr;
        HGDIOBJ originalBitmap = nullptr;
        int bufferWidth = 0;
        int bufferHeight = 0;

        explicit WindowState(Gdiplus::Image* img) : image(img) {}
        ~WindowState() { ReleaseBuffer(); }

        void ReleaseBuffer()
        {
            if (bufferDC && originalBitmap)
                SelectObject(bufferDC, originalBitmap);
            if (bufferBitmap)
                DeleteObject(bufferBitmap);
            if (bufferDC)
                DeleteDC(bufferDC);

            bufferDC = nullptr;
            bufferBitmap = nullptr;
            originalBitmap = nullptr;
            bufferWidth = bufferHeight = 0;
        }

        bool EnsureBuffer(HDC dc, int width, int height)
        {
            if (bufferDC && width == bufferWidth && height == bufferHeight)
                return true;

            ReleaseBuffer();
            bufferDC = CreateCompatibleDC(dc);
            if (!bufferDC)
                return false;

            bufferBitmap = CreateCompatibleBitmap(dc, width, height);
            if (!bufferBitmap)
            {
                ReleaseBuffer();
                return false;
            }

            originalBitmap = SelectObject(bufferDC, bufferBitmap);
            if (!originalBitmap || originalBitmap == HGDI_ERROR)
            {
                originalBitmap = nullptr;
                ReleaseBuffer();
                return false;
            }

            bufferWidth = width;
            bufferHeight = height;
            return true;
        }

        void DrawImage(HDC dc, int width, int height)
        {
            Gdiplus::Graphics graphics(dc);
            // Match the dark blue edges of the official GIF; never use white.
            graphics.Clear(Gdiplus::Color(255, 2, 5, 14));

            if (!image || !image->GetWidth() || !image->GetHeight())
                return;

            const float scaleX = static_cast<float>(width) / image->GetWidth();
            const float scaleY = static_cast<float>(height) / image->GetHeight();
            const float scale = scaleX < scaleY ? scaleX : scaleY;
            const float drawWidth = image->GetWidth() * scale;
            const float drawHeight = image->GetHeight() * scale;

            // Aspect-fit on every resolution, including 21:9 and 32:9.
            graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            const Gdiplus::RectF rect(
                (width - drawWidth) * 0.5f,
                (height - drawHeight) * 0.5f,
                drawWidth, drawHeight);
            graphics.DrawImage(image, rect);
        }

        void Paint(HWND hwnd)
        {
            PAINTSTRUCT ps = {};
            HDC dc = BeginPaint(hwnd, &ps);
            if (dc)
            {
                RECT r = {};
                GetClientRect(hwnd, &r);
                const int width = r.right - r.left;
                const int height = r.bottom - r.top;

                if (width > 0 && height > 0)
                {
                    if (EnsureBuffer(dc, width, height))
                    {
                        DrawImage(bufferDC, width, height);
                        BitBlt(dc, 0, 0, width, height, bufferDC, 0, 0, SRCCOPY);
                    }
                    else
                    {
                        DrawImage(dc, width, height);
                    }
                }
            }
            EndPaint(hwnd, &ps);
        }
    };

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        if (msg == WM_NCCREATE)
        {
            const CREATESTRUCTW* cs = reinterpret_cast<const CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        }

        WindowState* state = reinterpret_cast<WindowState*>(
            GetWindowLongPtrW(hwnd, GWLP_USERDATA));

        switch (msg)
        {
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_PAINT:
            if (state)
            {
                state->Paint(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            // Lifetime is controlled by CGameStateTitle::Leave.
            return 0;
        case WM_NCDESTROY:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            break;
        }

        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    bool ReadGif()
    {
        // data.lr is the archive, not part of the virtual filename.
        const char* path = "3DDATA\\CONTROL\\SPLASH\\LunaROSE.gif";
        VHANDLE vfs = CVFSManager::GetSingleton().GetVFS();
        std::unique_ptr<VFileHandle, VfsCloser> file(::VOpenFile(path, vfs));
        if (!file)
            return false;

        const size_t size = ::vfgetsize(file.get());
        if (size < 6 || size > 16u * 1024u * 1024u)
            return false;

        m_bytes.resize(size);
        if (::vfread(m_bytes.data(), 1, size, file.get()) != size)
        {
            m_bytes.clear();
            return false;
        }

        // Validate GIF signature before handing it to the decoder.
        if (std::memcmp(m_bytes.data(), "GIF87a", 6) != 0 &&
            std::memcmp(m_bytes.data(), "GIF89a", 6) != 0)
        {
            m_bytes.clear();
            return false;
        }
        return true;
    }

    static unsigned __stdcall ThreadEntry(void* arg)
    {
        AnimatedStartupSplash* self = static_cast<AnimatedStartupSplash*>(arg);
        try
        {
            self->Run();
        }
        catch (...)
        {
            OutputDebugStringA("[Startup GIF] Failed to animate splash.\n");
        }
        return 0;
    }

    // Keep the game client uncovered when another application has focus.
    // This is an unowned, non-activating tool window: no cross-thread
    // parent/owner relationship and no focus stealing.
    void SyncPosition(HWND overlay, RECT& lastRect, bool& visible)
    {
        RECT client = {};
        POINT origin = {};
        if (!IsWindow(m_gameWindow) ||
            IsIconic(m_gameWindow) ||
            GetForegroundWindow() != m_gameWindow ||
            !GetClientRect(m_gameWindow, &client) ||
            !ClientToScreen(m_gameWindow, &origin) ||
            client.right <= client.left || client.bottom <= client.top)
        {
            if (visible) ShowWindow(overlay, SW_HIDE);
            visible = false;
            return;
        }

        RECT r = {
            origin.x, origin.y,
            origin.x + client.right - client.left,
            origin.y + client.bottom - client.top
        };

        if (!visible || !EqualRect(&r, &lastRect))
        {
            if (SetWindowPos(overlay, HWND_TOPMOST,
                r.left, r.top, r.right - r.left, r.bottom - r.top,
                SWP_NOACTIVATE | SWP_SHOWWINDOW))
            {
                lastRect = r;
                visible = true;
                InvalidateRect(overlay, nullptr, FALSE);
            }
        }
    }

    void Run()
    {
        ComSession com;
        if (FAILED(com.hr))
            return;

        GdiPlusSession gdiPlus;
        if (!gdiPlus.started)
            return;

        IStream* rawStream = nullptr;
        if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &rawStream)))
            return;
        std::unique_ptr<IStream, StreamCloser> stream(rawStream);

        ULONG written = 0;
        if (FAILED(stream->Write(m_bytes.data(), static_cast<ULONG>(m_bytes.size()), &written)) ||
            written != m_bytes.size())
            return;

        LARGE_INTEGER zero = {};
        if (FAILED(stream->Seek(zero, STREAM_SEEK_SET, nullptr)))
            return;

        // GDI+ needs the backing stream until Image is destroyed.
        std::unique_ptr<Gdiplus::Image> image(Gdiplus::Image::FromStream(stream.get()));
        if (!image || image->GetLastStatus() != Gdiplus::Ok)
            return;

        const UINT frameCount = image->GetFrameCount(&Gdiplus::FrameDimensionTime);
        if (!frameCount || frameCount > 1024 ||
            !image->GetWidth() || !image->GetHeight() ||
            image->GetWidth() > 4096 || image->GetHeight() > 4096)
            return;

        std::vector<DWORD> delay(frameCount, 100);
        const UINT propertySize = image->GetPropertyItemSize(PropertyTagFrameDelay);
        if (propertySize >= sizeof(Gdiplus::PropertyItem) && propertySize < 65536)
        {
            std::vector<BYTE> data(propertySize);
            Gdiplus::PropertyItem* item = reinterpret_cast<Gdiplus::PropertyItem*>(data.data());
            if (image->GetPropertyItem(PropertyTagFrameDelay, propertySize, item) == Gdiplus::Ok &&
                item->value && item->type == PropertyTagTypeLong &&
                item->length >= frameCount * sizeof(ULONG))
            {
                for (UINT i = 0; i < frameCount; ++i)
                {
                    ULONG centiseconds = 0;
                    std::memcpy(&centiseconds,
                        static_cast<const BYTE*>(item->value) + i * sizeof(ULONG), sizeof(ULONG));
                    // GIF delay units are hundredths of a second.
                    delay[i] = centiseconds == 0 ? 100 :
                        (centiseconds > 1000 ? 10000 :
                            (centiseconds < 2 ? 20 : centiseconds * 10));
                }
            }
        }

        if (image->SelectActiveFrame(&Gdiplus::FrameDimensionTime, 0) != Gdiplus::Ok)
            return;

        const wchar_t* className = L"LunaROSE.AnimatedStartupSplash";
        const HINSTANCE instance = GetModuleHandleW(nullptr);
        WNDCLASSW cls = {};
        cls.lpfnWndProc = &AnimatedStartupSplash::WindowProc;
        cls.hInstance = instance;
        cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); // IDC_ARROW
        cls.lpszClassName = className;

        const ATOM atom = RegisterClassW(&cls);
        if (!atom && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return;

        WindowState state(image.get());
        HWND overlay = CreateWindowExW(
            WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            className, L"", WS_POPUP,
            0, 0, 1, 1, nullptr, nullptr, instance, &state);

        if (!overlay)
        {
            if (atom) UnregisterClassW(className, instance);
            return;
        }

        RECT lastRect = {};
        bool visible = false;
        SyncPosition(overlay, lastRect, visible);
        if (visible)
        {
            InvalidateRect(overlay, nullptr, FALSE);
            UpdateWindow(overlay);
        }
        SetEvent(m_ready);

        UINT frame = 0;
        ULONGLONG nextFrame = GetTickCount64() + delay[0];

        while (IsWindow(m_gameWindow) && WaitForSingleObject(m_stop, 0) == WAIT_TIMEOUT)
        {
            const ULONGLONG now = GetTickCount64();
            if (frameCount > 1 && now >= nextFrame)
            {
                const UINT next = (frame + 1) % frameCount;
                if (image->SelectActiveFrame(&Gdiplus::FrameDimensionTime, next) == Gdiplus::Ok)
                    frame = next;
                nextFrame = now + delay[frame];

                if (visible) InvalidateRect(overlay, nullptr, FALSE);
            }

            SyncPosition(overlay, lastRect, visible);
            if (visible) UpdateWindow(overlay);

            // Process only the overlay's messages and wake frequently enough
            // to respect the current frame delay and focus changes.
            const ULONGLONG afterPaint = GetTickCount64();
            const DWORD wait = frameCount <= 1 ? 25 :
                (nextFrame <= afterPaint ? 1 :
                    static_cast<DWORD>(nextFrame - afterPaint > 25 ? 25 : nextFrame - afterPaint));
            const DWORD result = MsgWaitForMultipleObjects(1, &m_stop, FALSE, wait, QS_ALLINPUT);
            if (result == WAIT_OBJECT_0 || result == WAIT_FAILED)
                break;

            MSG msg = {};
            bool quit = false;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                if (msg.message == WM_QUIT)
                {
                    quit = true;
                    break;
                }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (quit) break;
        }

        DestroyWindow(overlay);
        if (atom) UnregisterClassW(className, instance);
    }

    HWND m_gameWindow = nullptr;
    HANDLE m_stop = nullptr;
    HANDLE m_ready = nullptr;
    HANDLE m_thread = nullptr;
    std::vector<BYTE> m_bytes;
};
