#include "doomgeneric.h"
#include <chitralekha.h>
#include <widgets\base.h>
#include <widgets\button.h>
#include <widgets\window.h>
#include <widgets\menu.h>
#include <keycode.h>
#include <widgets\menubar.h>
#include <widgets\msgbox.h>
#include <sys/_keproc.h>
#include <sys/_kefile.h>
#include <sys/iocodes.h>
#include <sys/_keproc.h>
#include <sys/_ketime.h>
#include <sys/_ketimer.h>
#include <arm_neon.h>

static ChitralekhaApp* app;
static ChWindow* win;
static PostEvent e;
/**
 * @brief DG_Init -- initialize the Chitralekha Window 
 */
void DG_Init() {
	win = ChCreateWindow(app, WINDOW_FLAG_MOVABLE, "Doom for Xeneva ARM64", 40, 10, DOOMGENERIC_RESX,
		DOOMGENERIC_RESY + 26);
	ChWindowPaint(win);
}

extern void* _fastcpy(void* targ, void* src, size_t len);

void DG_CopyBGRA_NEON(const uint32_t* src, uint32_t* dst, int src_w, int src_h, int canv_w, int x_off,
	int y_off) {

	for (int y = 0; y < src_h; y++) {
		const uint32_t* src_row = src + (y * src_w);
		uint32_t* dst_row = dst + ((y + y_off) * canv_w) + x_off;
		int x = 0;
		for (; x + 4 <= src_w; x += 4) {
			uint8x16x4_t px = vld4q_u8((const uint8_t*)&src_row[x]);
			uint8x16x4_t out;
			out.val[0] = px.val[2];
			out.val[1] = px.val[1];
			out.val[2] = px.val[0];
			out.val[3] = vdupq_n_u8(0xFF);

			vst4q_u8((uint8_t*)&dst_row[x], out);
		}
		for (; x < src_w; x++) {
			uint32_t v = src_row[x];
			uint32_t r = (v >> 16) & 0xFF;
			uint32_t g = (v >> 8) & 0xFF;
			uint32_t b = v & 0xFF;
			dst_row[x] = 0xFF000000 | (r << 16) | (g << 8) | b;
		}
	}
}

void DG_CopyRGBA_NEON(const uint32_t* src, uint32_t* dst, int src_w, int src_h, 
	int canv_w, int x_off, int y_off) {
	uint32x4_t alpha_mask = vdupq_n_u32(0xFF000000);

	for (int y = 0; y < src_h; y++) {
		const uint32_t* src_row = src + (y * src_w);
		uint32_t* dst_row = dst + ((y + y_off) * canv_w) + x_off;

		int x = 0;
		for (; x + 4 <= src_w; x += 4) {
			uint32x4_t px = vld1q_u32(&src_row[x]);
			px = vorrq_u32(px, alpha_mask);
			vst1q_u32(&dst_row[x], px);
		}
		for (; x < src_w; x++) {
			dst_row[x] = src_row[x] | 0xFF000000;
		}
	}
}
/*
 * WindowHandleMessage -- handles incoming deodhai messages
 * @param e -- PostBox event message structure
 */
void WindowHandleMessage(PostEvent* ev) {
	switch (ev->type) {
		/* handle mouse event from deodhai */
	case DEODHAI_REPLY_MOUSE_EVENT: {
		_KePrint("Mouse event received+++ \r\n");
		int handle = ev->dword4;
		if (ev->dword5 == WINDOW_HANDLE_TYPE_NORMAL) {
			ChWindow* mouseWin = ChGetWindowByHandle(win, handle);
			ChWindowHandleMouse(mouseWin, ev->dword, ev->dword2, ev->dword3);
		}
		else if (ev->dword5 == WINDOW_HANDLE_TYPE_POPUP) {

			ChWindow* pw = ChGetPopupWindowByHandle(win, handle);
			ChPopupWindowHandleMouse(pw, ev->dword, ev->dword2, ev->dword3);
		}
		memset(ev, 0, sizeof(PostEvent));
		break;
	}
								  /* handle key events from deodhai */
	case DEODHAI_REPLY_KEY_EVENT: {
		int code = ev->dword;
		_KePrint("Key event pressed \r\n");
		ChitralekhaProcessKey(code);
		int c = ChitralekhaKeyToASCII(code);
		memset(ev, 0, sizeof(PostEvent));
		break;
	}
	case DEODHAI_REPLY_TOUCH_EVENT: {
		int handle = ev->dword4;
		if (ev->dword5 == WINDOW_HANDLE_TYPE_NORMAL) {
			ChWindow* mouseWin = ChGetWindowByHandle(win, handle);
			ChWindowHandleTouch(mouseWin, ev->dword, ev->dword2, ev->dword3);
		}
		else if (ev->dword5 == WINDOW_HANDLE_TYPE_POPUP) {

			ChWindow* pw = ChGetPopupWindowByHandle(win, handle);
			//ChPopupWindowHandleTouch(pw, e->dword, e->dword2, e->dword3);
		}
		memset(ev, 0, sizeof(PostEvent));
	}

	case DEODHAI_REPLY_FOCUS_CHANGED: {
		int focus_val = ev->dword;
		int handle = ev->dword2;
		ChWindow* focWin = ChGetWindowByHandle(win, handle);
		ChWindowHandleFocus(focWin, focus_val, handle);
		memset(ev, 0, sizeof(PostEvent));
		break;
	}
	case DEODHAI_REPLY_MOUSE_LEAVE: {
		memset(ev, 0, sizeof(PostEvent));
		break;
	}
	default:
		memset(ev, 0, sizeof(PostEvent));
		break;
	}
}


void DG_DrawFrame() {
	int err = _KeFileIoControl(app->postboxfd, POSTBOX_GET_EVENT, &e);
	WindowHandleMessage(&e);


	DG_CopyBGRA_NEON(DG_ScreenBuffer, win->buffer, DOOMGENERIC_RESX, DOOMGENERIC_RESY, DOOMGENERIC_RESX,
		0, 26);

	win->info->updateEntireWindow = 1;

	/*for (int i = 0; i < DOOMGENERIC_RESX * DOOMGENERIC_RESY; i++) {
		DG_ScreenBuffer[i] |= 0x000000FF;
	}*/

	/*for (int i = 0; i < DOOMGENERIC_RESY; i++)
		_fastcpy(win->canv->buffer + (26 + i) * win->info->width + 0,
			DG_ScreenBuffer + (0 + i) * DOOMGENERIC_RESX + 0, DOOMGENERIC_RESX * 4);*/

	//ChWindowUpdate(win, 0, 0, DOOMGENERIC_RESX, DOOMGENERIC_RESY + 26, 1, 0);
}

void DG_SleepMs(uint32_t ms) {
	_KeProcessSleep(ms);
}

uint32_t DG_GetTicksMs() {
	_KeGetCurrentMS();
}


int DG_GetKey(int* pressed, unsigned char* key) {

}

void DG_SetWindowTitle(const char* title) {

}


/*
* main -- main entry
*/
int main(int argc, char* argv[]) {


	app = ChitralekhaStartApp(argc, argv);
	doomgeneric_Create(argc, argv);


	memset(&e, 0, sizeof(PostEvent));

	/* setup the jump buffer */
	setjmp(win->jump);
	while (1) {
	
		/*if (err == POSTBOX_NO_EVENT)
			_KePauseThread();*/
		doomgeneric_Tick();
	}
}