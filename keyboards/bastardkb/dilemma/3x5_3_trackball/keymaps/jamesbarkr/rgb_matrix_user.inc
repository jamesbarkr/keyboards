// No #pragma once: QMK includes this file several times on purpose.
RGB_MATRIX_EFFECT(warm_reactive)

#ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

#include "wpm.h"

// Brightness scales are out of 255 and apply on top of the configured brightness.
#define UNDERGLOW_BRIGHTNESS_SCALE 136
#define EMBER_BRIGHTNESS_SCALE 234
// Typing speed, in words a minute, at which the underglow is fully stoked.
#define WORDS_PER_MINUTE_FOR_FULL_TYPING_HEAT 80
// Added to UNDERGLOW_BRIGHTNESS_SCALE at full typing heat.
#define UNDERGLOW_TYPING_BRIGHTNESS_BOOST 81
// How far the underglow moves from the configured hue towards yellow at full typing heat.
#define UNDERGLOW_TYPING_HUE_SHIFT 5
// About 2 seconds from no typing heat to full at QMK's 60 frames a second.
#define TYPING_HEAT_STEP_PER_FRAME 2
// How far each underglow LED drifts above and below its steady level while the embers are showing, out of 255.
#define UNDERGLOW_SMOULDER_DEPTH 77
// How far the underglow moves from the configured hue towards red while the embers are showing.
#define UNDERGLOW_EMBER_HUE_SHIFT 14
// A pressed key peaks at this percentage of the configured brightness, up to the board's limit.
#define KEYPRESS_BRIGHTNESS_PERCENT 125
#define KEYPRESS_FADE_MILLISECONDS 1200
// How much the glow dims per unit of distance from the pressed key; adjacent keys are 15 to 18 units apart.
#define KEYPRESS_SPREAD_DIMMING_PER_UNIT 7
#define IDLE_MILLISECONDS_BEFORE_EMBERS 60000
#define EMBER_FADE_IN_MILLISECONDS 4000
// About 0.7 seconds from full embers to none at QMK's 60 frames a second.
#define EMBER_FADE_OUT_STEP_PER_FRAME 6
// Out of 65535. Higher leaves fewer keys glowing at once; this averages about 6 of the 36.
#define EMBER_DARK_THRESHOLD 38000
// How far towards red a dim ember sits from the configured hue.
#define EMBER_DEEPEST_HUE_OFFSET 12

// A fixed pseudo-random byte per LED, so each key keeps its own rhythm without storing any state.
static uint8_t scramble_led_index(uint8_t led_index, uint16_t multiplier) {
	return (uint16_t)((led_index + 1) * multiplier) >> 8;
}

// A wave from 0 to 65535 that repeats every 2097 / rate seconds. 16-bit so it moves a little on every frame.
static uint16_t calculate_ember_wave(uint8_t rate, uint8_t starting_point) {
	return sin16((uint16_t)(g_rgb_timer * rate >> 5) + (starting_point << 8)) + 32768;
}

// Two slow waves of different lengths multiplied together, so each key glows at irregular intervals. 0 to 65535.
static uint16_t calculate_ember_glow(uint8_t led_index) {
	uint16_t short_wave = calculate_ember_wave(64 + scramble_led_index(led_index, 40503) % 64, scramble_led_index(led_index, 25717));
	uint16_t long_wave = calculate_ember_wave(15 + scramble_led_index(led_index, 12829) % 24, scramble_led_index(led_index, 51787));
	uint16_t combined_wave = (uint32_t)short_wave * long_wave >> 16;
	if (combined_wave <= EMBER_DARK_THRESHOLD) {
		return 0;
	}
	return (uint32_t)(combined_wave - EMBER_DARK_THRESHOLD) * UINT16_MAX / (UINT16_MAX - EMBER_DARK_THRESHOLD);
}

// How strongly one remembered keypress lights this LED: full on the pressed key, weaker with distance and time.
static uint8_t calculate_glow_from_keypress(uint8_t led_index, uint8_t hit_index) {
	uint16_t milliseconds_since_press = g_last_hit_tracker.tick[hit_index];
	if (milliseconds_since_press >= KEYPRESS_FADE_MILLISECONDS) {
		return 0;
	}
	uint8_t remaining_fade = 255 - (uint32_t)milliseconds_since_press * 255 / KEYPRESS_FADE_MILLISECONDS;
	int16_t horizontal_distance = g_led_config.point[led_index].x - g_last_hit_tracker.x[hit_index];
	int16_t vertical_distance = g_led_config.point[led_index].y - g_last_hit_tracker.y[hit_index];
	uint8_t distance = sqrt16(horizontal_distance * horizontal_distance + vertical_distance * vertical_distance);
	return qsub8(remaining_fade, qmul8(distance, KEYPRESS_SPREAD_DIMMING_PER_UNIT));
}

// Takes the strongest keypress rather than adding them up, so fast typing does not build into a bright patch.
static uint8_t calculate_keypress_glow(uint8_t led_index) {
	uint8_t strongest_glow = 0;
	for (uint8_t hit_index = 0; hit_index < g_last_hit_tracker.count; hit_index++) {
		strongest_glow = MAX(strongest_glow, calculate_glow_from_keypress(led_index, hit_index));
	}
	// Squared so the glow drops quickly at first and then lingers, which reads as a softer fade.
	return scale8(strongest_glow, strongest_glow);
}

static hsv_t calculate_key_color(uint8_t led_index, uint8_t ember_strength) {
	hsv_t key_color = rgb_matrix_config.hsv;
	uint8_t keypress_peak = MIN(key_color.v * KEYPRESS_BRIGHTNESS_PERCENT / 100, RGB_MATRIX_MAXIMUM_BRIGHTNESS);
	uint8_t keypress_brightness = scale8(calculate_keypress_glow(led_index), keypress_peak);
	uint16_t ember_glow = ember_strength == 0 ? 0 : (uint32_t)calculate_ember_glow(led_index) * ember_strength / 255;
	// Scaled in one step from the 16-bit glow, so rounding happens once and every LED level gets used.
	uint8_t ember_brightness = (uint32_t)ember_glow * EMBER_BRIGHTNESS_SCALE * key_color.v / (255 * 255) >> 8;

	if (keypress_brightness >= ember_brightness) {
		key_color.v = keypress_brightness;
		return key_color;
	}
	key_color.h = key_color.h - EMBER_DEEPEST_HUE_OFFSET + scale8(ember_glow >> 8, EMBER_DEEPEST_HUE_OFFSET);
	key_color.v = ember_brightness;
	return key_color;
}

// Brighter and yellower the faster the typing; once the embers are showing, it turns redder and each LED drifts brighter and dimmer on its own rhythm.
static hsv_t calculate_underglow_color(uint8_t led_index, uint8_t ember_strength, uint8_t typing_heat) {
	hsv_t underglow_color = rgb_matrix_config.hsv;
	int32_t steady_level = underglow_color.v * (UNDERGLOW_BRIGHTNESS_SCALE + scale8(UNDERGLOW_TYPING_BRIGHTNESS_BOOST, typing_heat));
	underglow_color.h += scale8(UNDERGLOW_TYPING_HUE_SHIFT, typing_heat);
	if (ember_strength == 0) {
		underglow_color.v = steady_level / 255;
		return underglow_color;
	}
	// Each LED takes between 10 and 21 seconds per drift.
	int32_t drift = (int32_t)calculate_ember_wave(100 + scramble_led_index(led_index, 40503) % 120, scramble_led_index(led_index, 25717)) - 32768;
	int32_t deepest_drift = steady_level * UNDERGLOW_SMOULDER_DEPTH / 255;
	int32_t drifting_level = steady_level + deepest_drift * drift / 32768 * ember_strength / 255;
	underglow_color.v = MIN(drifting_level / 255, RGB_MATRIX_MAXIMUM_BRIGHTNESS);
	underglow_color.h -= scale8(UNDERGLOW_EMBER_HUE_SHIFT, ember_strength);
	return underglow_color;
}

// The halves' clocks can differ by a moment, which makes something that just happened read as a huge elapsed time.
static uint32_t treat_clock_skew_as_just_now(uint32_t elapsed_milliseconds) {
	return elapsed_milliseconds > UINT32_MAX / 2 ? 0 : elapsed_milliseconds;
}

static uint8_t calculate_ember_strength_target(void) {
	// Not last_input_activity_elapsed(): that also counts the encoder time, which keymap.c borrows to mark the lock key.
	uint32_t idle_milliseconds = MIN(treat_clock_skew_as_just_now(last_matrix_activity_elapsed()), treat_clock_skew_as_just_now(last_pointing_device_activity_elapsed()));
	uint32_t milliseconds_since_lock = treat_clock_skew_as_just_now(last_encoder_activity_elapsed());
	uint32_t milliseconds_into_fade_in;

	if (milliseconds_since_lock < idle_milliseconds) {
		milliseconds_into_fade_in = milliseconds_since_lock;
	} else if (idle_milliseconds >= IDLE_MILLISECONDS_BEFORE_EMBERS) {
		milliseconds_into_fade_in = idle_milliseconds - IDLE_MILLISECONDS_BEFORE_EMBERS;
	} else {
		return 0;
	}
	if (milliseconds_into_fade_in >= EMBER_FADE_IN_MILLISECONDS) {
		return 255;
	}
	return milliseconds_into_fade_in * 255 / EMBER_FADE_IN_MILLISECONDS;
}

// Moves one step closer to the typing speed each frame, so the underglow eases instead of jumping.
static uint8_t ease_typing_heat_towards_typing_speed(uint8_t typing_heat) {
	uint8_t typing_heat_target = MIN(get_current_wpm(), WORDS_PER_MINUTE_FOR_FULL_TYPING_HEAT) * 255 / WORDS_PER_MINUTE_FOR_FULL_TYPING_HEAT;
	if (typing_heat < typing_heat_target) {
		return MIN(qadd8(typing_heat, TYPING_HEAT_STEP_PER_FRAME), typing_heat_target);
	}
	return MAX(qsub8(typing_heat, TYPING_HEAT_STEP_PER_FRAME), typing_heat_target);
}

// A pressed key glows, spills softly onto its neighbours and fades; the underglow warms with typing speed; when idle, keys turn to embers and the underglow smoulders.
static bool warm_reactive(effect_params_t *params) {
	static uint8_t ember_strength = 0;
	static uint8_t typing_heat = 0;
	RGB_MATRIX_USE_LIMITS(led_min, led_max);

	if (params->init) {
		ember_strength = 0;
		typing_heat = 0;
	}
	// QMK draws one frame over several calls; iter 0 is the first call of each frame.
	if (params->iter == 0) {
		uint8_t ember_strength_target = calculate_ember_strength_target();
		ember_strength = ember_strength_target >= ember_strength ? ember_strength_target : qsub8(ember_strength, EMBER_FADE_OUT_STEP_PER_FRAME);
		typing_heat = ease_typing_heat_towards_typing_speed(typing_heat);
	}

	for (uint8_t led_index = led_min; led_index < led_max; led_index++) {
		if (!HAS_ANY_FLAGS(g_led_config.flags[led_index], params->flags)) {
			continue;
		}
		bool is_underglow = HAS_FLAGS(g_led_config.flags[led_index], LED_FLAG_UNDERGLOW);
		rgb_t led_rgb = rgb_matrix_hsv_to_rgb(is_underglow ? calculate_underglow_color(led_index, ember_strength, typing_heat) : calculate_key_color(led_index, ember_strength));
		rgb_matrix_set_color(led_index, led_rgb.r, led_rgb.g, led_rgb.b);
	}
	return rgb_matrix_check_finished_leds(led_max);
}

#endif // RGB_MATRIX_CUSTOM_EFFECT_IMPLS
