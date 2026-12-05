// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
//
// Raw relative mouse capture and cursor lock for the "mouse as right stick" mode.
// Windows: Raw Input (WM_INPUT), unaffected by Windows pointer acceleration and by the cursor
// hitting the screen edge. Other platforms: not implemented, Start() returns false.

#ifndef CHIAKI_KBMRAWINPUT_H
#define CHIAKI_KBMRAWINPUT_H

#include <QAbstractNativeEventFilter>
#include <QWindow>

#include <functional>

class KbmRawInput : public QAbstractNativeEventFilter
{
	public:
		using DeltaCallback = std::function<void(long dx, long dy)>;

		explicit KbmRawInput(DeltaCallback cb) : callback(std::move(cb)) {}
		~KbmRawInput() override;

		static bool Supported();

		// Registers the mouse for raw input, delivered to `window` while it is in the foreground.
		bool Start(QWindow *window);
		void Stop();
		bool Running() const { return running; }

		// Confines the (hidden) cursor to a tiny area in the middle of the window so clicks can
		// never land outside of it. Must be called again after the window moved or regained focus.
		static void LockCursor(QWindow *window);
		static void UnlockCursor();

		bool nativeEventFilter(const QByteArray &event_type, void *message, qintptr *result) override;

		// Statistics, reset on Start(). Real counts, never estimated.
		quint64 EventCount() const { return event_count; }

	private:
		DeltaCallback callback;
		bool running = false;
		quint64 event_count = 0;
};

#endif // CHIAKI_KBMRAWINPUT_H
