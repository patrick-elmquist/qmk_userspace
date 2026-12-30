#include "pket.h"
#include "print.h"
#include "features/swapper.h"

bool sw_win_active = false;
bool sw_app_active = false;

layer_state_t layer_state_set_user(layer_state_t state) {
    return update_tri_layer_state(state, _SYSTEM, _NAV, _ADJUST);
}

// Xcase functions
bool terminate_case_modes(uint16_t keycode, const keyrecord_t *record) {
    switch (keycode) {
        // Keycodes to ignore (don't disable caps word)
        case KC_MINS:
        case KC_UNDS:
        case KC_BSPC:
        case CAPS:
        case SNK_SCM:
        case SNAKE:
        case KC_A ... KC_Z:
        case KC_1 ... KC_0:
            // If mod chording disable the mods
            if (record->event.pressed && (get_mods() != 0)) {
                return true;
            }
            break;
        default:
            if (record->event.pressed) {
                return true;
            }
            break;
    }
    return false;
}

// Tapping term
uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case HOME_R:
        case HOME_X:
        case HOME_I:
        case HOME_DT:
            return TAPPING_TERM + RING_EXTRA;
        case HOME_A:
        case HOME_O:
        case HOME_Z:
        case HOME_SL:
            return TAPPING_TERM + PINKY_EXTRA;
        case HOME_S:
        case HOME_E:
        case HOME_CM:
        case HOME_C:
            return TAPPING_TERM + LONG_EXTRA;
        case HOME_T:
        case HOME_N:
        case HOME_D:
        case HOME_H:
            return TAPPING_TERM + INDEX_EXTRA;
        case LOW_SPC:
            return TAPPING_TERM + THUMB_EXTRA;
        default:
            return TAPPING_TERM;
    }
}

bool get_permissive_hold(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case LOW_SPC:
        case RAI_ENT:
        case RAI_BSP:
        case NAV_BSP:
            // Immediately select the hold action when another key is tapped.
            return true;
        default:
            // Do not select the hold action when another key is tapped.
            return false;
    }
}

uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case HOME_A:
        case HOME_R:
        case HOME_S:
        case HOME_T:
        case HOME_N:
        case HOME_E:
        case HOME_I:
        case HOME_O:
        case HOME_Z:
        case HOME_X:
        case HOME_C:
        case HOME_D:
        case HOME_H:
        case HOME_CM:
        case HOME_DT:
        case HOME_SL:
        case RAI_ENT:
        case LOW_SPC:
            return 0;
        default:
            return TAPPING_TERM;
    }
}

bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case QK_MOD_TAP ... QK_MOD_TAP_MAX:
            switch (keycode) {
                case HOME_A:
                case HOME_R:
                case HOME_S:
                case HOME_T:
                case HOME_N:
                case HOME_E:
                case HOME_I:
                case HOME_O:
                case HOME_Z:
                case HOME_X:
                case HOME_C:
                case HOME_D:
                case HOME_H:
                case HOME_CM:
                case HOME_DT:
                case HOME_SL:
                    // Do not force the mod-tap key press to be handled as a modifier
                    // if any other key was pressed while the mod-tap key is held down.
                    return false;
                default:
                    // Force the mod-tap key press to be handled as a modifier if any
                    // other key was pressed while the mod-tap key is held down.
                    return true;
            }
        default:
            // Do not select the hold action when another key is pressed.
            return false;
    }
}

bool is_flow_tap_key(uint16_t keycode) {
    if ((get_mods() & (MOD_MASK_CG | MOD_BIT_LALT)) != 0) {
        return false; // Disable Flow Tap on hotkeys.
    }
    switch (get_tap_keycode(keycode)) {
        // case KC_SPC:
        case KC_A ... KC_Z:
        case KC_DOT:
        case KC_COMM:
        case KC_SCLN:
        case KC_SLSH:
            return true;
    }
    return false;
}

uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t* record,
                           uint16_t prev_keycode) {
    if (is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode)) {
        switch (keycode) {
            case HOME_T:
            case HOME_N:
            case HOME_D:
            case HOME_H:
              return 0;  // Short timeout on these keys.

            default:
              return FLOW_TAP_TERM;  // Longer timeout otherwise.
        }
    }
    return 0;  // Disable Flow Tap.
}

// macOS US layout: Opt+A = å, Opt+U then a/o = ä/ö (dead key).
// Mods are snapshotted and restored within this call so nothing can leak.
static void send_swedish(uint16_t keycode) {
    const uint8_t mods    = get_mods();
    const bool    shifted = (mods | get_weak_mods() | get_oneshot_mods())
                            & MOD_MASK_SHIFT;

    clear_mods();
    clear_weak_mods();
    clear_oneshot_mods();

    if (keycode == SE_AO) {
        tap_code16(shifted ? S(A(KC_A)) : A(KC_A));
    } else {
        // The dead key must be sent without Shift
        tap_code16(A(KC_U));
        const uint16_t vowel = keycode == SE_AE ? KC_A : KC_O;
        tap_code16(shifted ? S(vowel) : vowel);
    }

    set_mods(mods);
    send_keyboard_report();
}

// Shift + Backspace sends Delete. Works for plain KC_BSPC and for the tap of
// tap-hold Backspace keys like NAV_BSP.
static bool process_shift_delete(uint16_t keycode, keyrecord_t *record) {
    static bool delete_registered = false;

    if (!record->event.pressed) {
        if (delete_registered) {
            unregister_code(KC_DEL);
            delete_registered = false;
            return false;
        }
        return true;
    }

    const bool    is_tap = keycode == KC_BSPC || record->tap.count > 0;
    const uint8_t mods   = get_mods();
    if (!is_tap || !(mods & MOD_MASK_SHIFT)) {
        return true;
    }

    del_mods(MOD_MASK_SHIFT);
    register_code(KC_DEL);
    set_mods(mods);
    delete_registered = true;
    return false;
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    #ifdef CONSOLE_ENABLE
    uprintf("key:0x%04X, row:%u, col:%u, layer:%u, down:%s, mods:0x%02X, osm:0x%02X, count:%u\n",
        keycode,
        record->event.key.row,
        record->event.key.col,
        get_highest_layer(layer_state),
        record->event.pressed ? "true" : "false",
        get_mods(),
        get_oneshot_mods(),
        record->tap.count
    );
    #endif

    update_swapper(&sw_win_active, KC_LGUI, KC_TAB, SW_WIN, keycode, record);
    update_swapper(&sw_app_active, KC_LGUI, KC_GRV, SW_APP, keycode, record);

    if (!process_case_modes(keycode, record)) {
        return false;
    }

    static uint16_t single_quote_timer;
    static uint16_t double_quote_timer;

    if (record->event.pressed) {
        append_keylog(keycode);
    }

    switch (keycode) {
        case KC_BSPC:
        case NAV_BSP:
        case CTL_BSP:
        case RAI_BSP:
            return process_shift_delete(keycode, record);
        // TODO could I merge these like the swe chars?
        case S_QUOTE:
            if (record->event.pressed) {
                single_quote_timer = timer_read();
                tap_code16(KC_QUOT);
            } else if (timer_elapsed(single_quote_timer) > TAPPING_TERM) {
                tap_code16(KC_QUOT);
                tap_code16(KC_LEFT);
            }
            return false;
        case D_QUOTE:
            if (record->event.pressed) {
                double_quote_timer = timer_read();
                tap_code16(KC_DQUO);
            } else if (timer_elapsed(double_quote_timer) > TAPPING_TERM) {
                tap_code16(KC_DQUO);
                tap_code16(KC_LEFT);
            }
            return false;
        // TODO could I merge this three like swe chars?
        case CURLYS:
            if (record->event.pressed) {
                SEND_STRING("{  }"SS_TAP(X_LEFT)SS_TAP(X_LEFT));
            }
            return false;
        case BRCKETS:
            if (record->event.pressed) {
                SEND_STRING("[]"SS_TAP(X_LEFT));
            }
            return false;
        case PARENS:
            if (record->event.pressed) {
                SEND_STRING("()"SS_TAP(X_LEFT));
            }
            return false;
        case SE_AO:
        case SE_AE:
        case SE_OE:
            if (record->event.pressed) {
                send_swedish(keycode);
            }
            return false;
        case CAPS:
            if (record->event.pressed) {
                toggle_caps_word();
            }
            return false;
        // TODO these two are never used afaik
        case SNAKE:
        case CAMEL:
            if (record->event.pressed) {
                if (get_xcase_delimiter() != KC_NO) {
                    disable_xcase();
                } else {
                    enable_xcase_with(keycode == SNAKE ? KC_UNDS : OSM(MOD_LSFT));
                }
            }
            return false;
        case SNK_SCM:
            if (record->event.pressed) {
                if (get_xcase_delimiter() != KC_NO) {
                    disable_xcase();
                    disable_caps_word();
                } else {
                    enable_caps_word();
                    enable_xcase_with(KC_UNDS);
                }
            }
            return false;
    }
    return true;
}

#ifdef OLED_ENABLE

void suspend_power_down_user(void) {
    oled_off();
}

#endif
