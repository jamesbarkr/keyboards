/**
 * Copyright 2024 James Barker (@jamesbarkr)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "jamesbarkr.h"
#include <math.h>

// Roughly Bastard KB's stock scroll speed: one wheel tick per 0.06 inch of ball travel at 700 CPI.
#define BALL_COUNTS_PER_SCROLL_TICK 40
// A third of the usual scroll speed while the sniping key is held.
#define BALL_COUNTS_PER_SCROLL_TICK_WHEN_SNIPING 120

// Pointer speed multipliers: slow ball movement gets the first, and fast movement levels off at the second (1 is the sensor's own speed).
#define POINTER_GAIN_WHEN_SLOW 0.4f
#define POINTER_GAIN_WHEN_FAST 1.0f
// Ball counts per report (one every 10 ms) at which the gain is about two-thirds of the way from slow to fast.
#define POINTER_GAIN_SPEED_SCALE 8.0f
// Applied on top of the curve while the sniping key is held, for pixel-level work.
#define POINTER_GAIN_WHEN_SNIPING 0.3f

// Amber.
#define WARM_GLOW_HUE 22
#define WARM_GLOW_SATURATION 255

static bool is_drag_scrolling = false;

static bool is_sniping = false;

static bool is_waiting_to_start_embers = false;

static bool should_key_press_leave_mouse_layer(uint16_t keycode, keyrecord_t *record);
static void step_to_next_lighting_effect(void);
static report_mouse_t apply_pointer_acceleration(report_mouse_t mouse_report);
static bool are_all_keys_released(void);

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
	[_COLEMAK] = LAYOUT_split_3x5_3(
//	  		-------------------------------------------------			-------------------------------------------------
        	KC_Q,     KC_W,     KC_F,     KC_P,     KC_B,               KC_J,     KC_L,     KC_U,     KC_Y,    KC_QUOT,
//	  		-------------------------------------------------			-------------------------------------------------
            KC_A,     KC_R,     KC_S,     KC_T,     KC_G,               KC_M,     KC_N,     KC_E,     KC_I,    KC_O,
//	  		-------------------------------------------------			-------------------------------------------------
            QC_Z,     QC_X,     QC_C,     KC_D,     KC_V,               KC_K,     KC_H,     QC_COMM,  QC_DOT,  QC_SLSH,
//	  		-------------------------------------------------			-------------------------------------------------
            			   OSM(MOD_LSFT), QC_BSPC,  TD(SWAP),           QC_TAB,   QC_SPC,   QC_ENT					
//	  							-----------------------------			-----------------------------
	),
	[_NAV] = LAYOUT_split_3x5_3(
//	  		-------------------------------------------------			-------------------------------------------------
			QC_DLIN,  QC_UCRS,  LINE_UP,  QC_CPAL,  QC_ACU,             QC_CUT,   QC_CPY,   KC_UP,    QC_PAS,   KC_PGUP,
//	  		-------------------------------------------------			-------------------------------------------------
			KC_HOME,  QC_BACK,  LINE_DN,  QC_FOR,   KC_END,             QC_LWRD,  KC_LEFT,  KC_DOWN,  KC_RIGHT, QC_RWRD,
//	  		-------------------------------------------------			-------------------------------------------------
			QC_MOD3,  QC_MOD2,  QC_MOD1,  QC_LINE,  QC_ACD,             QC_PRNT,  QC_UNDO,  XXXXXX,   QC_REDO,  KC_PGDN,
//	  		-------------------------------------------------			-------------------------------------------------
								KC_LSFT,  QC_WBSP,  KC_TAB,             XXXXXX,   ______,   XXXXXX					
//	  							-----------------------------			-----------------------------
	),
	[_SYM] = LAYOUT_split_3x5_3(
//	  		-------------------------------------------------			-------------------------------------------------
            KC_ESC,   KC_LBRC,  KC_RBRC,  KC_TILD,  KC_AT,              KC_CIRC,  KC_UDIR,  KC_LABK,  KC_RABK,  KC_GRV,
//	  		-------------------------------------------------			-------------------------------------------------
            KC_COLN,  KC_LPRN,  KC_RPRN,  KC_EXLM,  KC_SCLN,            KC_TEQ,   KC_EQL,   KC_LCBR,  KC_RCBR,  KC_ASTR,
//	  		-------------------------------------------------			-------------------------------------------------
            KC_DLR,   KC_PERC,  KC_HASH,  KC_QUES,  KC_AMPR,            KC_PIPE,  KC_UNDS,  KC_PLUS,  KC_MINS,  KC_BSLS,
//	  		-------------------------------------------------			-------------------------------------------------
            					PREV_TAB, KC_BSPC,  NEXT_TAB,           XXXXXX,   XXXXXX,   ______					
//	  							-----------------------------			-----------------------------
	),
	[_NUM] = LAYOUT_split_3x5_3(
//	  		-------------------------------------------------			-------------------------------------------------
			XXXXXX,   XXXXXX,   XXXXXX,   XXXXXX,   RM_VALU,            KC_PLUS,  KC_1,     KC_2,     KC_3,     KC_LT,
//	  		-------------------------------------------------			-------------------------------------------------
			XXXXXX,   XXXXXX,   MS_BTN2,  MS_BTN1,  RM_VALD,            KC_0,     KC_4,     KC_5,     KC_6,     KC_DOT,
//	  		-------------------------------------------------			-------------------------------------------------
			QC_MOD3,  QC_MOD2,  QC_MOD1,  RM_NEXT,  RM_TOGG,            KC_MINS,  KC_7,     KC_8,     KC_9,     KC_EQL,
//	  		-------------------------------------------------			-------------------------------------------------
            					XXXXXX,   ______,   XXXXXX,             QC_MTAB,  KC_SPC,   KC_ENT					
//	  							-----------------------------			-----------------------------
	),
	[_MEDIA] = LAYOUT_split_3x5_3(
//	  		-------------------------------------------------			-------------------------------------------------
			QC_LOCK,  KC_F1,    KC_F2,    KC_F3,    KC_F4,              KC_VOLU,  XXXXXX,   XXXXXX,   XXXXXX,   QK_BOOT,
//	  		-------------------------------------------------			-------------------------------------------------
			XXXXXX,   KC_F5,    KC_F6,    KC_F7,    KC_F8,              KC_VOLD,  KC_MPRV,  KC_MPLY,  KC_MNXT,  KC_MSTP,
//	  		-------------------------------------------------			-------------------------------------------------
			XXXXXX,   KC_F9,    KC_F10,   KC_F11,   KC_F12,             KC_MUTE,  KC_LSFT,  QC_MOD1,  QC_MOD2,  QC_MOD3,
//	  		-------------------------------------------------			-------------------------------------------------
            					XXXXXX,   XXXXXX,   XXXXXX,             ______,   XXXXXX,   XXXXXX					
//	  							-----------------------------			-----------------------------
	),
	// Unassigned keys stay transparent so a letter typed just after moving the ball is not swallowed.
	[_MOUSE] = LAYOUT_split_3x5_3(
//	  		-------------------------------------------------			-------------------------------------------------
			______,   ______,   ______,   ______,   ______,             ______,   ______,   ______,   ______,   ______,
//	  		-------------------------------------------------			-------------------------------------------------
			QC_SNIP,  QC_SCRL,  MS_BTN2,  MS_BTN1,  ______,             QC_SCRL,  ______,   ______,   ______,   ______,
//	  		-------------------------------------------------			-------------------------------------------------
			______,   ______,   ______,   ______,   ______,             ______,   ______,   ______,   ______,   ______,
//	  		-------------------------------------------------			-------------------------------------------------
            					______,   ______,   ______,             MS_BTN1,  ______,   ______
//	  							-----------------------------			-----------------------------
	),
};

// QMK only finds this table when it is defined in keymap.c.
tap_dance_action_t tap_dance_actions[] = {
	[SWAP] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, swap_finished, swap_reset)
};

_Static_assert(_MOUSE == AUTO_MOUSE_DEFAULT_LAYER, "AUTO_MOUSE_DEFAULT_LAYER in config.h must match _MOUSE");

// Effect and colour are set on every boot without saving, so RM_NEXT lasts until the next power-up; brightness keeps its saved value.
void keyboard_post_init_user(void) {
	rgb_matrix_mode_noeeprom(RGB_MATRIX_CUSTOM_warm_reactive);
	rgb_matrix_sethsv_noeeprom(WARM_GLOW_HUE, WARM_GLOW_SATURATION, rgb_matrix_get_val());
}

void pointing_device_init_user(void) {
	set_auto_mouse_enable(true);
}

bool process_record_keymap(uint16_t keycode, keyrecord_t *record) {
	if (keycode == QC_SCRL) {
		is_drag_scrolling = record->event.pressed;
		return false;
	}
	if (keycode == QC_SNIP) {
		is_sniping = record->event.pressed;
		return false;
	}
	if (record->event.pressed && should_key_press_leave_mouse_layer(keycode, record)) {
		auto_mouse_reset_trigger(true);
	}
	if (keycode == RM_NEXT && record->event.pressed) {
		step_to_next_lighting_effect();
		return false;
	}
	if (keycode == QC_LOCK && record->event.pressed) {
		is_waiting_to_start_embers = true;
	}
	return true;
}

// QMK leaves the mouse layer on a typed key only once the ball has settled, and never on a thumb layer key; this covers both.
static bool should_key_press_leave_mouse_layer(uint16_t keycode, keyrecord_t *record) {
	if (!layer_state_is(_MOUSE) || get_auto_mouse_key_tracker() > 0) {
		return false;
	}
	// Modifiers keep the layer on so that Cmd-click and Shift-click still work.
	bool is_modifier_hold = IS_MODIFIER_KEYCODE(keycode) || IS_QK_ONE_SHOT_MOD(keycode) || (IS_QK_MOD_TAP(keycode) && record->tap.count == 0);
	return !is_modifier_hold && keymap_key_to_keycode(_MOUSE, record->event.key) == KC_TRNS;
}

// Solid colour is built into QMK and cannot be compiled out, so stepping skips over it.
static void step_to_next_lighting_effect(void) {
	rgb_matrix_step();
	if (rgb_matrix_get_mode() == RGB_MATRIX_SOLID_COLOR) {
		rgb_matrix_step();
	}
}

// Counts the scroll and sniping keys as mouse keys so the auto mouse layer stays on while they are held.
bool is_mouse_record_user(uint16_t keycode, keyrecord_t *record) {
	return keycode == QC_SCRL || keycode == QC_SNIP;
}

report_mouse_t pointing_device_task_user(report_mouse_t mouse_report) {
	static int16_t unscrolled_ball_counts_x = 0;
	static int16_t unscrolled_ball_counts_y = 0;

	if (!is_drag_scrolling) {
		return apply_pointer_acceleration(mouse_report);
	}

	int16_t ball_counts_per_scroll_tick = is_sniping ? BALL_COUNTS_PER_SCROLL_TICK_WHEN_SNIPING : BALL_COUNTS_PER_SCROLL_TICK;
	unscrolled_ball_counts_x += mouse_report.x;
	unscrolled_ball_counts_y += mouse_report.y;
	// Both axes negated to follow the natural-scroll convention.
	mouse_report.h = -(unscrolled_ball_counts_x / ball_counts_per_scroll_tick);
	mouse_report.v = -(unscrolled_ball_counts_y / ball_counts_per_scroll_tick);
	unscrolled_ball_counts_x %= ball_counts_per_scroll_tick;
	unscrolled_ball_counts_y %= ball_counts_per_scroll_tick;
	mouse_report.x = 0;
	mouse_report.y = 0;
	return mouse_report;
}

// Slows the pointer for small careful movements and rises to full speed, then levels off, as the ball turns faster.
static report_mouse_t apply_pointer_acceleration(report_mouse_t mouse_report) {
	static float unsent_x = 0;
	static float unsent_y = 0;

	if (mouse_report.x == 0 && mouse_report.y == 0) {
		return mouse_report;
	}
	float ball_counts_this_report = hypotf(mouse_report.x, mouse_report.y);
	float gain = POINTER_GAIN_WHEN_FAST - (POINTER_GAIN_WHEN_FAST - POINTER_GAIN_WHEN_SLOW) * expf(-ball_counts_this_report / POINTER_GAIN_SPEED_SCALE);
	if (is_sniping) {
		gain *= POINTER_GAIN_WHEN_SNIPING;
	}
	// The fraction of a pixel that cannot be sent now is kept for the next report, so slow movement is not lost.
	float scaled_x = mouse_report.x * gain + unsent_x;
	float scaled_y = mouse_report.y * gain + unsent_y;
	mouse_report.x = (mouse_xy_report_t)scaled_x;
	mouse_report.y = (mouse_xy_report_t)scaled_y;
	unsent_x = scaled_x - mouse_report.x;
	unsent_y = scaled_y - mouse_report.y;
	return mouse_report;
}

// Locking starts the embers by stamping QMK's encoder activity time: this board has no encoder, and QMK already shares that time with the other half.
void housekeeping_task_user(void) {
	// The stamp must be later than the release of the lock shortcut, or that release would read as the newer input.
	if (!is_waiting_to_start_embers || !are_all_keys_released() || last_matrix_activity_elapsed() == 0) {
		return;
	}
	is_waiting_to_start_embers = false;
	set_activity_timestamps(last_matrix_activity_time(), sync_timer_read32(), last_pointing_device_activity_time(), last_digitizer_activity_time());
}

static bool are_all_keys_released(void) {
	for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
		if (matrix_get_row(row) != 0) {
			return false;
		}
	}
	return true;
}
