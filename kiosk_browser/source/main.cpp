// Kiosk Browser Project - PS4 homebrew (jailbreak 9.00 / GoldHEN)
//
// Opens the system's Common Dialog WebBrowserDialog locked to one URL
// (onplay.space) and keeps it open: if the dialog is ever dismissed, it is
// reopened on the same URL immediately, so there's no way to end up
// somewhere else or stuck with the dialog gone. See
// source/web_browser_dialog.h for exactly what this dialog does and does
// not let you lock down.
//
// A minimal video-out surface (Scene2D, a toolchain-provided helper) is
// kept behind the dialog: a Common Dialog is an overlay on top of
// whatever the app is already presenting, so the app needs something
// for the compositor to show it over. It also doubles as a diagnostic
// signal - a flat background color - since there is no console output
// visible on real hardware.

#include <cstdio>
#include <sstream>
#include <graphics.h>
#include "web_browser_dialog.h"

// graphics.h / log.h (toolchain's samples/_common helpers) declare this
// stream as extern and expect exactly one translation unit in the app to
// define it - every official sample does the same in its own main.cpp.
std::stringstream debugLogStream;

namespace
{
	const char* kUrl = "https://onplay.space";

	constexpr int SCREEN_WIDTH = 1920;
	constexpr int SCREEN_HEIGHT = 1080;

	// Status colors, shown behind the dialog. If you ever see one of the
	// non-green colors fill the whole screen with no dialog on top, that
	// step failed - see the comment next to it for what to check.
	const Color COLOR_BOOTING     = {64, 64, 64};   // starting up
	const Color COLOR_MODULE_FAIL = {255, 0, 0};    // sceSysmoduleLoadModule / sceCommonDialogInitialize failed
	const Color COLOR_INIT_FAIL   = {255, 140, 0};  // sceWebBrowserDialogInitialize failed
	const Color COLOR_OPEN_FAIL   = {200, 0, 200};  // sceWebBrowserDialogOpen failed (rejected param, etc.)
	const Color COLOR_RUNNING     = {0, 200, 0};    // dialog is open and running normally
}

int main(void)
{
	setvbuf(stdout, NULL, _IONBF, 0);

	auto scene = new Scene2D(SCREEN_WIDTH, SCREEN_HEIGHT, 4);
	bool hasVideo = scene->Init(0xC000000, 2);

	int frameID = 0;
	Color statusColor = COLOR_BOOTING;

	auto presentStatus = [&](Color color) {
		statusColor = color;
		if (hasVideo)
		{
			scene->FrameBufferFill(statusColor);
			scene->SubmitFlip(frameID);
			scene->FrameWait(frameID);
			frameID++;
			scene->FrameBufferSwap();
		}
	};

	presentStatus(COLOR_BOOTING);

	WebBrowserDialog browser;
	WebBrowserDialogInitResult initResult = browser.Init();

	if (initResult == WebBrowserDialogInitResult::MODULE_LOAD_FAILED ||
	    initResult == WebBrowserDialogInitResult::COMMON_DIALOG_INIT_FAILED)
	{
		presentStatus(COLOR_MODULE_FAIL);
		for (;;) { sceKernelUsleep(1000 * 1000); }
	}
	if (initResult == WebBrowserDialogInitResult::WEBBROWSER_INIT_FAILED)
	{
		presentStatus(COLOR_INIT_FAIL);
		for (;;) { sceKernelUsleep(1000 * 1000); }
	}

	int32_t openResult = browser.OpenUrl(kUrl);
	if (openResult < 0)
	{
		presentStatus(COLOR_OPEN_FAIL);
		for (;;) { sceKernelUsleep(1000 * 1000); }
	}

	for (;;)
	{
		presentStatus(COLOR_RUNNING);

		if (!browser.Pump())
		{
			// Dialog was dismissed (or an internal error ended it) -
			// reopen it on the same URL right away, so there's no way
			// to be left outside the site.
			browser.OpenUrl(kUrl);
		}

		sceKernelUsleep(16 * 1000); // ~60 fps poll
	}

	return 0;
}
