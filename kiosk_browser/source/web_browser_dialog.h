#pragma once
//
// Wraps the PS4's Common Dialog WebBrowserDialog (libSceWebBrowserDialog.sprx,
// ORBIS_SYSMODULE_WEB_BROWSER_DIALOG = 0x00AB) to show a fullscreen webview
// locked to one URL.
//
// Why this module and not the raw WebKit2 WKView/WKPage C API: there is no
// linkable libSceWebKit2 anywhere in the real OpenOrbis toolchain's library
// set, and the header the toolchain ships for it (include/orbis/WebKit2.h)
// is an auto-generated, untyped symbol stub list with no real signatures.
// Common Dialog WebBrowserDialog -- the same dialog family every PS4 game
// uses for message boxes, save prompts, PSN sign-in, etc. -- is the
// webview mechanism that actually exists as something homebrew can link
// against and call with a documented argument layout.
//
// Known trade-off: a Sony Common Dialog always keeps a minimal
// system-owned dismiss affordance; there is no "zero chrome at all" mode
// for this dialog family. What this gives you instead: no address bar, no
// search box, no tabs, and no way to navigate to a different URL from
// inside the page. If the dialog is dismissed, main.cpp reopens it on the
// same URL immediately, so in practice the console stays on your site.
//
// Field layout source: OrbisCommonDialogBaseParam (size/reserved[36]/magic)
// and the magic-number formula are confirmed directly from this toolchain's
// own CommonDialog headers. OrbisWebBrowserDialogParam's fields below
// follow the field-by-field, offset-documented layout published by the
// SvenGDK/SharpProspero PS4/PS5 interop project. This has not been
// confirmed by us on real hardware -- test on your console before relying
// on it.

#include <orbis/CommonDialog.h>
#include <orbis/_types/common_dialog.h>
#include <stdint.h>
#include <stddef.h>

extern "C" {
	enum OrbisWebBrowserDialogMode
	{
		ORBIS_WEB_BROWSER_DIALOG_MODE_INVALID = 0, // rejected by the service - never leave it at this
		ORBIS_WEB_BROWSER_DIALOG_MODE_DEFAULT = 1, // full standard presentation - what this project uses
		ORBIS_WEB_BROWSER_DIALOG_MODE_CUSTOM  = 2, // caller-sized/positioned window (width/height/parts fields apply)
	};

	typedef struct OrbisWebBrowserDialogParam
	{
		OrbisCommonDialogBaseParam baseParam; // offset 0, 48 bytes
		size_t size;                          // offset 48
		int32_t mode;                         // offset 56 - OrbisWebBrowserDialogMode
		int32_t userId;                       // offset 60
		const char* url;                      // offset 64
		void* callbackInitParam;              // offset 72 - optional, unused here
		uint16_t width;                       // offset 80 - Custom mode only
		uint16_t height;                      // offset 82 - Custom mode only
		uint16_t positionX;                   // offset 84 - Custom mode only
		uint16_t positionY;                   // offset 86 - Custom mode only
		uint32_t parts;                       // offset 88 - Custom mode only
		uint16_t headerWidth;                 // offset 92 - Custom mode only
		uint16_t headerPositionX;             // offset 94 - Custom mode only
		uint16_t headerPositionY;             // offset 96 - Custom mode only
		uint16_t _padding0;                   // offset 98
		uint32_t control;                     // offset 100 - Custom mode only
		void* imeParam;                       // offset 104 - optional, unused here
		void* webViewParam;                   // offset 112 - optional, unused here
		uint32_t animation;                   // offset 120
		uint8_t reserved[202];                // offset 124
		uint16_t _tailPadding;                // offset 326
	} OrbisWebBrowserDialogParam;              // total: 328 bytes

	static_assert(sizeof(OrbisWebBrowserDialogParam) == 328,
		"OrbisWebBrowserDialogParam must stay 328 bytes to match the "
		"documented WebBrowserDialogParam layout");

	typedef struct OrbisWebBrowserDialogResult
	{
		int32_t result;
		char reserved[32];
	} OrbisWebBrowserDialogResult;

	int32_t sceWebBrowserDialogInitialize(void);
	int32_t sceWebBrowserDialogTerminate(void);
	int32_t sceWebBrowserDialogOpen(const OrbisWebBrowserDialogParam* param);
	int32_t sceWebBrowserDialogNavigate(const char* url);
	int32_t sceWebBrowserDialogClose(void);
	OrbisCommonDialogStatus sceWebBrowserDialogUpdateStatus(void);
	OrbisCommonDialogStatus sceWebBrowserDialogGetStatus(void);
	int32_t sceWebBrowserDialogGetResult(OrbisWebBrowserDialogResult* result);
}

enum class WebBrowserDialogInitResult
{
	OK,
	MODULE_LOAD_FAILED,        // sceSysmoduleLoadModule
	COMMON_DIALOG_INIT_FAILED, // sceCommonDialogInitialize
	WEBBROWSER_INIT_FAILED,    // sceWebBrowserDialogInitialize
};

class WebBrowserDialog
{
	bool isOpen;
	int32_t userId;
public:
	WebBrowserDialog();

	// Loads libSceWebBrowserDialog.sprx, then sceCommonDialogInitialize()
	// + sceWebBrowserDialogInitialize().
	WebBrowserDialogInitResult Init();

	// Opens the dialog pointed at the given URL. Returns the raw
	// sceWebBrowserDialogOpen() return code (>= 0 on success, a negative
	// SCE error code on failure).
	int32_t OpenUrl(const char* url);

	// Call once per frame. Returns false once the dialog is no longer
	// open (the user dismissed it, or an internal error) - the caller
	// decides whether to reopen it.
	bool Pump();
};
