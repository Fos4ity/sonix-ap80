#include "pinch.h"

#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "src/gui/shell/gui.h"

static pinch_cb_t listener;
static volatile bool pinching;

bool pinch_active(void) { return pinching; }

// What the reader saw, handed to the interface thread. Moves are folded into
// one: only the newest ratio matters, and a slow frame must not queue a backlog.
static pthread_mutex_t post_lock = PTHREAD_MUTEX_INITIALIZER;
static float posted_ratio = 1.0f;
static bool move_queued;

static void deliver_begin(void *unused) {
	(void)unused;
	if (listener) {
		listener(PINCH_BEGIN, 1.0f);
	}
}

static void deliver_move(void *unused) {
	(void)unused;
	pthread_mutex_lock(&post_lock);
	float ratio = posted_ratio;
	move_queued = false;
	pthread_mutex_unlock(&post_lock);
	if (listener && pinching) {
		listener(PINCH_MOVE, ratio);
	}
}

static void deliver_end(void *unused) {
	(void)unused;
	if (listener) {
		listener(PINCH_END, 1.0f);
	}
}

static void post_begin(void) {
	pinching = true;
	gui_post(deliver_begin, NULL);
}

static void post_move(float ratio) {
	pthread_mutex_lock(&post_lock);
	posted_ratio = ratio;
	bool queue = !move_queued;
	move_queued = true;
	pthread_mutex_unlock(&post_lock);
	if (queue && !gui_post(deliver_move, NULL)) {
		pthread_mutex_lock(&post_lock);
		move_queued = false;
		pthread_mutex_unlock(&post_lock);
	}
}

static void post_end(void) {
	pinching = false;
	gui_post(deliver_end, NULL);
}

#ifdef HOST_BUILD

// ---------------------------------------------------------------------------
// the simulator: the mouse wheel, or a touchpad's two-finger pinch
// ---------------------------------------------------------------------------

#include <SDL2/SDL.h>

#define WHEEL_STEP 1.12f	 // one notch of the wheel
#define WHEEL_END_MS 350	 // the pinch ends this long after the last notch

static bool watching;
static float wheel_ratio = 1.0f;
static Uint32 wheel_last;
static SDL_TimerID wheel_timer;

static Uint32 wheel_end_cb(Uint32 interval, void *unused) {
	(void)interval;
	(void)unused;
	if (pinching && SDL_GetTicks() - wheel_last >= WHEEL_END_MS) {
		post_end();
		wheel_timer = 0;
		return 0;
	}
	return WHEEL_END_MS / 2;
}

static int sdl_watch(void *userdata, SDL_Event *event) {
	(void)userdata;
	if (!listener) {
		return 0;
	}
	float factor = 1.0f;
	if (event->type == SDL_MOUSEWHEEL) {
		factor = powf(WHEEL_STEP, (float)event->wheel.y);
	} else if (event->type == SDL_MULTIGESTURE && event->mgesture.numFingers == 2) {
		factor = 1.0f + event->mgesture.dDist * 4.0f;
	} else {
		return 0;
	}
	if (!pinching) {
		wheel_ratio = 1.0f;
		post_begin();
	}
	wheel_ratio *= factor;
	wheel_last = SDL_GetTicks();
	post_move(wheel_ratio);
	if (!wheel_timer) {
		wheel_timer = SDL_AddTimer(WHEEL_END_MS / 2, wheel_end_cb, NULL);
	}
	return 0;
}

void pinch_listen(pinch_cb_t cb) {
	listener = cb;
	if (!watching) {
		SDL_AddEventWatch(sdl_watch, NULL);
		watching = true;
	}
}

void pinch_stop(void) {
	listener = NULL;
	pinching = false;
}

#else

// ---------------------------------------------------------------------------
// the device: the touch panel's multitouch events, read beside LVGL
// ---------------------------------------------------------------------------

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <unistd.h>

#include "src/system/core/panel.h"
#include "src/system/core/utils.h"

#define MAX_CONTACTS 10
#define POLL_MS 100
// Fingers closer than this at the start give a ratio that jumps with every
// pixel; such a touch is not taken for a pinch.
#define MIN_START_DISTANCE 40.0f

static pthread_t reader;
static bool reader_live;
static volatile bool stop_reader;

typedef struct {
	int x, y;
	int missed; // packets since this contact was last reported
	bool used;
} contact_t;

// Both protocols, as in gbinput.c. Type B names a slot per finger. Type A
// sends the fingers one after another; cst8xx_touch.ko reports each finger on
// every other scan only, so a finger is kept until it is missing from two
// packets in a row (or BTN_TOUCH says the glass is clear).
static void *reader_thread(void *arg) {
	int fd = (int)(intptr_t)arg;
	contact_t c[MAX_CONTACTS];
	memset(c, 0, sizeof(c));
	int slot = 0;
	bool type_b = false;
	int pend_x = -1, pend_y = -1, pend_id = -1, pend_n = 0;
	float start = 0;

	while (!stop_reader) {
		struct pollfd pfd = {.fd = fd, .events = POLLIN};
		if (poll(&pfd, 1, POLL_MS) <= 0) {
			continue;
		}
		struct input_event ev[64];
		ssize_t got = read(fd, ev, sizeof(ev));
		if (got < (ssize_t)sizeof(ev[0])) {
			if (got < 0 && (errno == EINTR || errno == EAGAIN)) {
				continue;
			}
			break;
		}
		int n = (int)(got / (ssize_t)sizeof(ev[0]));
		for (int i = 0; i < n; i++) {
			const struct input_event *e = &ev[i];
			if (e->type == EV_ABS) {
				switch (e->code) {
				case ABS_MT_SLOT:
					type_b = true;
					slot = e->value >= 0 && e->value < MAX_CONTACTS ? e->value : 0;
					break;
				case ABS_MT_TRACKING_ID:
					if (type_b) {
						c[slot].used = e->value >= 0;
					} else {
						pend_id = e->value;
					}
					break;
				case ABS_MT_POSITION_X:
					if (type_b) {
						c[slot].x = e->value;
					} else {
						pend_x = e->value;
					}
					break;
				case ABS_MT_POSITION_Y:
					if (type_b) {
						c[slot].y = e->value;
					} else {
						pend_y = e->value;
					}
					break;
				default:
					break;
				}
				continue;
			}
			if (e->type == EV_KEY && e->code == BTN_TOUCH && e->value == 0) {
				memset(c, 0, sizeof(c));
				continue;
			}
			if (e->type != EV_SYN) {
				continue;
			}
			if (e->code == SYN_MT_REPORT) {
				if (pend_x >= 0 && pend_y >= 0) {
					// A contact without an id takes the place of its order in
					// the packet.
					int id = pend_id >= 0 && pend_id < MAX_CONTACTS ? pend_id : pend_n;
					if (id < MAX_CONTACTS) {
						c[id].x = pend_x;
						c[id].y = pend_y;
						c[id].used = true;
						c[id].missed = -1; // seen in this packet
					}
					pend_n++;
				}
				pend_x = pend_y = pend_id = -1;
				continue;
			}
			if (e->code != SYN_REPORT) {
				continue;
			}
			// End of a packet: which fingers are down now.
			int a = -1, b = -1, down = 0;
			for (int k = 0; k < MAX_CONTACTS; k++) {
				if (!type_b && c[k].used) {
					c[k].missed++;
					if (c[k].missed > 1) {
						c[k].used = false;
					}
				}
				if (c[k].used) {
					down++;
					if (a < 0) {
						a = k;
					} else if (b < 0) {
						b = k;
					}
				}
			}
			pend_n = 0;
			if (down >= 2) {
				float dx = (float)(c[a].x - c[b].x), dy = (float)(c[a].y - c[b].y);
				float d = sqrtf(dx * dx + dy * dy);
				if (!pinching) {
					if (d >= MIN_START_DISTANCE) {
						start = d;
						post_begin();
					}
				} else if (start > 0) {
					post_move(d / start);
				}
			} else if (pinching) {
				post_end();
			}
		}
	}
	close(fd);
	if (pinching) {
		post_end();
	}
	return NULL;
}

void pinch_listen(pinch_cb_t cb) {
	listener = cb;
	if (reader_live) {
		return;
	}
	const char *node = panel_touch_device();
	if (!node) {
		return;
	}
	int fd = open(node, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) {
		fprintf(stderr, "pinch: cannot open %s: %s\n", node, strerror(errno));
		return;
	}
	stop_reader = false;
	if (pthread_create(&reader, NULL, reader_thread, (void *)(intptr_t)fd) != 0) {
		close(fd);
		return;
	}
	reader_live = true;
}

void pinch_stop(void) {
	listener = NULL;
	if (!reader_live) {
		return;
	}
	stop_reader = true;
	pthread_join(reader, NULL);
	reader_live = false;
	pinching = false;
}

#endif
