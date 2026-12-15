#include "jamesbarkr.h"

__attribute__((weak)) bool process_record_keymap(uint16_t keycode, keyrecord_t *record) {
	return true;
}

bool process_record_user(uint16_t keycode, keyrecord_t *record)
{
	switch (keycode) {
		case KC_TEQ:
			if (record->event.pressed)
			{
				SEND_STRING("===");
			}
			break;

		case KC_UDIR:
			if (record->event.pressed)
			{
				SEND_STRING("../");
			}
			break;
	}

	return process_record_keymap(keycode, record);
}

td_state_t cur_dance(tap_dance_state_t *state) {
	if (state->count == 1) {
		if (state->interrupted || !state->pressed) {
			return TD_SINGLE_TAP;
		} else {
			return TD_SINGLE_HOLD;
		}
	} else if (state->count == 2) {
		if (state->pressed) {
			return TD_DOUBLE_HOLD;
		} else {
			return TD_DOUBLE_TAP;
		}
	} else if (state->count == 3) {
		if (!state->pressed) {
			return TD_TRIPLE_TAP;
		}
	}

	return TD_UNKNOWN;
}

static td_tap_t swap_tap_state = {
	.is_press_action = true,
	.state = TD_NONE
};

void swap_finished(tap_dance_state_t *state, void *user_data) {
	swap_tap_state.state = cur_dance(state);
	switch (swap_tap_state.state) {
		case TD_SINGLE_TAP:
			tap_code16(LGUI(KC_TAB));
			break;
		case TD_SINGLE_HOLD:
			register_code(KC_LGUI);
			tap_code(KC_TAB);
			break;
		case TD_DOUBLE_TAP:
			tap_code16(LGUI(KC_SPC));
			break;
		default:
			break;
	}
}

void swap_reset(tap_dance_state_t *state, void *user_data) {
	if (swap_tap_state.state == TD_SINGLE_HOLD) {
		unregister_code(KC_LGUI);
	}
	swap_tap_state.state = TD_NONE;
}

// this is here to disable the underglow layer indicator on the dilemma
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
	return false;
}