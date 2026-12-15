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

// Roughly Bastard KB's stock scroll speed: one wheel tick per 0.06 inch of ball travel at 700 CPI.
#define BALL_COUNTS_PER_SCROLL_TICK 40

// Amber, at about half of the board's brightness limit.
#define WARM_GLOW_HSV 22, 255, 120

static bool is_drag_scrolling = false;

static bool is_waiting_to_start_embers = false;

static void step_to_next_lighting_effect(void);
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
			XXXXXX,   XXXXXX,   XXXXXX,   XXXXXX,   XXXXXX,             KC_PLUS,  KC_1,     KC_2,     KC_3,     KC_LT,
//	  		-------------------------------------------------			-------------------------------------------------
			XXXXXX,   XXXXXX,   MS_BTN2,  MS_BTN1,  XXXXXX,             KC_0,     KC_4,     KC_5,     KC_6,     KC_DOT,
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
			______,   QC_SCRL,  MS_BTN2,  MS_BTN1,  ______,             QC_SCRL,  ______,   ______,   ______,   ______,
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

// Set on every boot, without saving, so an effect picked with RM_NEXT lasts only until the next power-up.
void keyboard_post_init_user(void) {
	rgb_matrix_mode_noeeprom(RGB_MATRIX_CUSTOM_warm_reactive);
	rgb_matrix_sethsv_noeeprom(WARM_GLOW_HSV);
}

void pointing_device_init_user(void) {
	set_auto_mouse_enable(true);
}

bool process_record_keymap(uint16_t keycode, keyrecord_t *record) {
	if (keycode == QC_SCRL) {
		is_drag_scrolling = record->event.pressed;
		return false;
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

// Solid colour is built into QMK and cannot be compiled out, so stepping skips over it.
static void step_to_next_lighting_effect(void) {
	rgb_matrix_step();
	if (rgb_matrix_get_mode() == RGB_MATRIX_SOLID_COLOR) {
		rgb_matrix_step();
	}
}

// Counts QC_SCRL as a mouse key so the auto mouse layer stays on while it is held.
bool is_mouse_record_user(uint16_t keycode, keyrecord_t *record) {
	return keycode == QC_SCRL;
}

report_mouse_t pointing_device_task_user(report_mouse_t mouse_report) {
	static int16_t unscrolled_ball_counts_x = 0;
	static int16_t unscrolled_ball_counts_y = 0;

	if (!is_drag_scrolling) {
		return mouse_report;
	}

	unscrolled_ball_counts_x += mouse_report.x;
	unscrolled_ball_counts_y += mouse_report.y;
	// Both axes negated to follow the natural-scroll convention.
	mouse_report.h = -(unscrolled_ball_counts_x / BALL_COUNTS_PER_SCROLL_TICK);
	mouse_report.v = -(unscrolled_ball_counts_y / BALL_COUNTS_PER_SCROLL_TICK);
	unscrolled_ball_counts_x %= BALL_COUNTS_PER_SCROLL_TICK;
	unscrolled_ball_counts_y %= BALL_COUNTS_PER_SCROLL_TICK;
	mouse_report.x = 0;
	mouse_report.y = 0;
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
