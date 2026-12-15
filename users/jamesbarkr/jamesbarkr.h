#pragma once

#include QMK_KEYBOARD_H

enum custom_keycodes {
	KC_UDIR = SAFE_RANGE,
	KC_TEQ,
	QC_SCRL,
	QC_SNIP,
};

enum layer_names {
	_COLEMAK,
	_NAV,
	_SYM,
	_NUM,
	_MEDIA,
	_MOUSE,
};

enum tap_dances {
	OSFT,
	SWAP,
};

typedef enum {
    TD_NONE,
    TD_UNKNOWN,
    TD_SINGLE_TAP,
    TD_SINGLE_HOLD,
    TD_DOUBLE_TAP,
    TD_DOUBLE_HOLD,
	TD_TRIPLE_TAP,
} td_state_t;

typedef struct {
    bool is_press_action;
    td_state_t state;
} td_tap_t;

// universal
#define ______ KC_TRNS
#define XXXXXX KC_NO
#define LINE_UP LALT(KC_UP)
#define LINE_DN LALT(KC_DOWN)
#define NEXT_TAB LCTL(KC_TAB)
#define PREV_TAB LSFT(LCTL(KC_TAB))
#define QC_BSPC LT(_NUM, KC_BSPC)
#define QC_TAB LT(_MEDIA, KC_TAB)
#define QC_SPC LT(_NAV, KC_SPC)
#define QC_ENT LT(_SYM, KC_ENT)
#define QC_Z MT(MOD_LALT, KC_Z)
#define QC_X MT(MOD_LCTL, KC_X)
#define QC_C MT(MOD_LGUI, KC_C)
#define QC_SLSH MT(MOD_RALT, KC_SLSH)
#define QC_DOT MT(MOD_RCTL, KC_DOT)
#define QC_COMM MT(MOD_RGUI, KC_COMM)

// macOS shortcuts
#define QC_CPY LGUI(KC_C)
#define QC_PAS LGUI(KC_V)
#define QC_CUT LGUI(KC_X)
#define QC_SAVE LGUI(KC_S)
#define QC_LWRD LALT(KC_LEFT)
#define QC_RWRD LALT(KC_RIGHT)
#define QC_WBSP LALT(KC_BSPC)
#define QC_UNDO LGUI(KC_Z)
#define QC_REDO RSG(KC_Z)
#define QC_PRNT SCMD(KC_4)
#define QC_LOCK LCTL(LGUI(KC_Q))
#define QC_MTAB LGUI(KC_GRV)
#define QC_MOD1 KC_LGUI
#define QC_MOD2 KC_LCTL
#define QC_MOD3 KC_LALT
#define QC_LINE LGUI(KC_L)
#define QC_DLIN RSG(KC_K)
#define QC_CPAL RSG(KC_P)
#define QC_UCRS LGUI(KC_U)
#define QC_ACU LAG(KC_UP)
#define QC_ACD LAG(KC_DOWN)
#define QC_BACK LGUI(KC_LEFT)
#define QC_FOR LGUI(KC_RIGHT)

td_state_t cur_dance(tap_dance_state_t *state);
void swap_finished(tap_dance_state_t *state, void *user_data);
void swap_reset(tap_dance_state_t *state, void *user_data);
