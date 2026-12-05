// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#include "kbmrawinput.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

KbmRawInput::~KbmRawInput()
{
	Stop();
}

bool KbmRawInput::Supported()
{
#ifdef Q_OS_WIN
	return true;
#else
	return false;
#endif
}

bool KbmRawInput::Start(QWindow *window)
{
#ifdef Q_OS_WIN
	if(!window)
		return false;
	RAWINPUTDEVICE rid = {};
	rid.usUsagePage = 0x01; // HID_USAGE_PAGE_GENERIC
	rid.usUsage = 0x02;     // HID_USAGE_GENERIC_MOUSE
	rid.dwFlags = 0;        // only while our window is in the foreground, legacy messages kept
	rid.hwndTarget = reinterpret_cast<HWND>(window->winId());
	if(!RegisterRawInputDevices(&rid, 1, sizeof(rid)))
		return false;
	event_count = 0;
	running = true;
	return true;
#else
	Q_UNUSED(window);
	return false;
#endif
}

void KbmRawInput::Stop()
{
#ifdef Q_OS_WIN
	if(!running)
		return;
	RAWINPUTDEVICE rid = {};
	rid.usUsagePage = 0x01;
	rid.usUsage = 0x02;
	rid.dwFlags = RIDEV_REMOVE;
	rid.hwndTarget = nullptr;
	RegisterRawInputDevices(&rid, 1, sizeof(rid));
#endif
	running = false;
}

void KbmRawInput::LockCursor(QWindow *window)
{
#ifdef Q_OS_WIN
	if(!window)
		return;
	HWND hwnd = reinterpret_cast<HWND>(window->winId());
	RECT client;
	if(!GetClientRect(hwnd, &client))
		return;
	POINT center = { (client.right - client.left) / 2, (client.bottom - client.top) / 2 };
	ClientToScreen(hwnd, &center);
	RECT clip = { center.x, center.y, center.x + 1, center.y + 1 };
	ClipCursor(&clip);
#else
	Q_UNUSED(window);
#endif
}

void KbmRawInput::UnlockCursor()
{
#ifdef Q_OS_WIN
	ClipCursor(nullptr);
#endif
}

bool KbmRawInput::nativeEventFilter(const QByteArray &event_type, void *message, qintptr *result)
{
	Q_UNUSED(result);
#ifdef Q_OS_WIN
	if(!running || event_type != "windows_generic_MSG")
		return false;
	MSG *msg = static_cast<MSG *>(message);
	if(msg->message != WM_INPUT)
		return false;

	RAWINPUT raw;
	UINT size = sizeof(raw);
	if(GetRawInputData(reinterpret_cast<HRAWINPUT>(msg->lParam), RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) == (UINT)-1)
		return false;
	if(raw.header.dwType != RIM_TYPEMOUSE)
		return false;
	// Absolute devices (remote desktop, pen tablets) have no meaningful relative motion
	if(raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)
		return false;
	long dx = raw.data.mouse.lLastX;
	long dy = raw.data.mouse.lLastY;
	event_count++;
	if((dx || dy) && callback)
		callback(dx, dy);
	// Let DefWindowProc run as well (required for WM_INPUT cleanup)
	return false;
#else
	Q_UNUSED(event_type);
	Q_UNUSED(message);
	return false;
#endif
}
