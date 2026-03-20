/*
Copyright 2019 @foostan
Copyright 2020 Drashna Jaelre <@drashna>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include QMK_KEYBOARD_H
#include "raw_hid.h"
#include "transactions.h"

static uint8_t trk_mode = 0;

enum custom_keycodes {
    TRK_NRM = QK_KB_0,
    TRK_SNP,
    TRK_SCR,
    TRK_TXT,
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

    /* Layer 0: Base (QWERTY)
     * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
     * |  Tab   |   Q  |   W  |   E  |   R  |   T  |                    |   Y  |   U  |   I  |   O  |   P  | Bksp |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |  Ctrl  |   A  |   S  |   D  |   F  |   G  |                    |   H  |   J  |   K  |   L  |   ;  |   '  |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |  Shift |   Z  |   X  |   C  |   V  |   B  |                    |   N  |   M  |   ,  |   .  |   /  |  Esc |
     * `--------+------+------+------+------+------+------.      ,------+------+------+------+------+------+------'
     *                               |  GUI | Lower| Space|      | Enter| Raise| RAlt |
     *                               `--------------------'      `--------------------'
     */
    [0] = LAYOUT_split_3x6_3(
        KC_TAB,  KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                         KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_BSPC,
        KC_LCTL, KC_A,    KC_S,    KC_D,    KC_F,    KC_G,                         KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,
        KC_LSFT, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,                         KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH, KC_ESC,
                                            KC_LGUI, TL_LOWR, KC_SPC,     KC_ENT,  TL_UPPR, KC_RALT
    ),

    /* Layer 1: Lower (numbers, navigation)
     * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
     * |  Tab   |   1  |   2  |   3  |   4  |   5  |                    |   6  |   7  |   8  |   9  |   0  | Bksp |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |  Ctrl  | VolD | VolU | Mute | Play | Next |                    | Left | Down |  Up  | Right| Home |  End |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |  Shift |      |      |      |      |      |                    | PgDn | PgUp |  Ins |  Del |      |      |
     * `--------+------+------+------+------+------+------.      ,------+------+------+------+------+------+------'
     *                               |  GUI |      | Space|      | Enter|      | RAlt |
     *                               `--------------------'      `--------------------'
     */
    [1] = LAYOUT_split_3x6_3(
        KC_TAB,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                         KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_BSPC,
        KC_LCTL, KC_VOLD, KC_VOLU, KC_MUTE, KC_MPLY, KC_MNXT,                     KC_LEFT, KC_DOWN, KC_UP,   KC_RGHT, KC_HOME, KC_END,
        KC_LSFT, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                    KC_PGDN, KC_PGUP, KC_INS,  KC_DEL,  XXXXXXX, XXXXXXX,
                                            KC_LGUI, _______, KC_SPC,     KC_ENT,  _______, KC_RALT
    ),

    /* Layer 2: Raise (symbols)
     * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
     * |  Tab   |   !  |   @  |   #  |   $  |   %  |                    |   ^  |   &  |   *  |   (  |   )  | Bksp |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |  Ctrl  |  F1  |  F2  |  F3  |  F4  |  F5  |                    |   -  |   =  |   [  |   ]  |   \  |   `  |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |  Shift |  F6  |  F7  |  F8  |  F9  | F10  |                    |   _  |   +  |   {  |   }  |   |  |   ~  |
     * `--------+------+------+------+------+------+------.      ,------+------+------+------+------+------+------'
     *                               |  GUI |      | Space|      | Enter|      | RAlt |
     *                               `--------------------'      `--------------------'
     */
    [2] = LAYOUT_split_3x6_3(
        KC_TAB,  KC_EXLM, KC_AT,   KC_HASH, KC_DLR,  KC_PERC,                     KC_CIRC, KC_AMPR, KC_ASTR, KC_LPRN, KC_RPRN, KC_BSPC,
        KC_LCTL, KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,                       KC_MINS, KC_EQL,  KC_LBRC, KC_RBRC, KC_BSLS, KC_GRV,
        KC_LSFT, KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,                      KC_UNDS, KC_PLUS, KC_LCBR, KC_RCBR, KC_PIPE, KC_TILD,
                                            KC_LGUI, _______, KC_SPC,     KC_ENT,  _______, KC_RALT
    ),

    /* Layer 3: Adjust (system)
     * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
     * |  Boot  | F11  | F12  |      |      |      |                    |      |      |      |      |      |      |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * | CpsWrd |      |      |      |      |      |                    | TrkN | TrkS | TrkSc| TrkT |      |Mouse |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |        |      |      |      |      |      |                    |      |      |      |      |      |      |
     * `--------+------+------+------+------+------+------.      ,------+------+------+------+------+------+------'
     *                               |  GUI |      | Space|      | Enter|      | RAlt |
     *                               `--------------------'      `--------------------'
     */
    [3] = LAYOUT_split_3x6_3(
        QK_BOOT, KC_F11,  KC_F12,  XXXXXXX, XXXXXXX, XXXXXXX,                     XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        CW_TOGG, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                     TRK_NRM, TRK_SCR, TRK_SNP, TRK_TXT, XXXXXXX, TG(4),
        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                     XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                            KC_LGUI, _______, KC_SPC,     KC_ENT,  _______, KC_RALT
    ),

    /* Layer 4: Mouse
     * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
     * |  Exit  |      |      |      |      |      |                    |      | WhlUp|      | Btn4 | Btn5 |      |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |        |      |      |      |      |      |                    | Ms←  | Ms↓  | Ms↑  | Ms→  | Btn1 | Btn2 |
     * |--------+------+------+------+------+------|                    |------+------+------+------+------+------|
     * |        |      |      |      |      |      |                    |      | WhlDn|      |      | Btn3 | Exit |
     * `--------+------+------+------+------+------+------.      ,------+------+------+------+------+------+------'
     *                               |      | Btn1 | Btn2 |      | Btn1 | Btn2 |      |
     *                               `--------------------'      `--------------------'
     */
    [4] = LAYOUT_split_3x6_3(
        TG(4),   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                     XXXXXXX, KC_WH_U, XXXXXXX, KC_BTN4, KC_BTN5, XXXXXXX,
        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                     KC_MS_L, KC_MS_D, KC_MS_U, KC_MS_R, KC_BTN1, KC_BTN2,
        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                     XXXXXXX, KC_WH_D, XXXXXXX, XXXXXXX, KC_BTN3, TG(4),
                                            XXXXXXX, KC_BTN1, KC_BTN2,    KC_BTN1, KC_BTN2, XXXXXXX
    )
};

#ifdef OLED_ENABLE
#include <stdio.h>

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    if (is_keyboard_master()) {
        return OLED_ROTATION_270;
    }
    return OLED_ROTATION_270;
}

static uint32_t anim_timer = 0;
static uint8_t  anim_frame = 0;
static uint32_t last_kp    = 0;

void oled_render_anim(void) {
    bool typing = timer_elapsed32(last_kp) < 800;

    if (typing) {
        if (timer_elapsed32(anim_timer) > 120) {
            anim_timer = timer_read32();
            anim_frame = (anim_frame + 1) % 4;
        }
        switch (anim_frame) {
            case 0:
                oled_write_ln_P(PSTR("  *"), false);
                oled_write_ln_P(PSTR(" * *"), false);
                oled_write_P(PSTR("*   *"), false);
                oled_write_ln_P(PSTR(" * *"), false);
                oled_write_ln_P(PSTR("  *"), false);
                break;
            case 1:
                oled_write_ln_P(PSTR(" * *"), false);
                oled_write_P(PSTR("*   *"), false);
                oled_write_ln_P(PSTR(" * *"), false);
                oled_write_ln_P(PSTR("  *"), false);
                oled_write_ln_P(PSTR(" * *"), false);
                break;
            case 2:
                oled_write_P(PSTR("*   *"), false);
                oled_write_ln_P(PSTR(" * *"), false);
                oled_write_ln_P(PSTR("  *"), false);
                oled_write_ln_P(PSTR(" * *"), false);
                oled_write_P(PSTR("*   *"), false);
                break;
            case 3:
                oled_write_ln_P(PSTR(" * *"), false);
                oled_write_ln_P(PSTR("  *"), false);
                oled_write_ln_P(PSTR(" * *"), false);
                oled_write_P(PSTR("*   *"), false);
                oled_write_ln_P(PSTR(" * *"), false);
                break;
        }
    } else {
        oled_write_ln_P(PSTR("  ."), false);
        oled_write_ln_P(PSTR(" . ."), false);
        oled_write_P(PSTR(".   ."), false);
        oled_write_ln_P(PSTR(" . ."), false);
        oled_write_ln_P(PSTR("  ."), false);
    }
}

void oled_render_master(void) {
    oled_set_cursor(0, 0);

    // Layer
    oled_write_P(PSTR("-----"), false);
    if (layer_state_is(4)) {
        oled_write_P(PSTR("Mouse"), false);
    } else if (layer_state_is(3)) {
        oled_write_P(PSTR("Adjst"), false);
    } else if (layer_state_is(2)) {
        oled_write_P(PSTR("Raise"), false);
    } else if (layer_state_is(1)) {
        oled_write_P(PSTR("Lower"), false);
    } else {
        oled_write_ln_P(PSTR("Base"), false);
    }

    // Mods
    oled_write_ln_P(PSTR(""), false);
    oled_write_P(PSTR("-----"), false);
    uint8_t mods = get_mods();
    oled_write_ln_P((mods & MOD_MASK_SHIFT) ? PSTR("SFT") : PSTR(""), false);
    oled_write_ln_P((mods & MOD_MASK_CTRL)  ? PSTR("CTL") : PSTR(""), false);
    oled_write_ln_P((mods & MOD_MASK_ALT)   ? PSTR("ALT") : PSTR(""), false);
    oled_write_ln_P((mods & MOD_MASK_GUI)   ? PSTR("GUI") : PSTR(""), false);

    // Left hand layout
    oled_write_ln_P(PSTR(""), false);
    oled_write_P(PSTR("QWERT"), false);
    oled_write_P(PSTR("ASDFG"), false);
    oled_write_P(PSTR("ZXCVB"), false);
}

void oled_render_logo(void) {
    static const char PROGMEM crkbd_logo[] = {
        0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f, 0x90, 0x91, 0x92, 0x93, 0x94,
        0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4,
        0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4,
        0};
    oled_write_P(crkbd_logo, false);
}

void oled_render_slave(void) {
    oled_set_cursor(0, 0);

    oled_write_P(PSTR("YUIOP"), false);
    oled_write_ln_P(PSTR("HJKL"), false);
    oled_write_ln_P(PSTR("NM"), false);

    oled_write_ln_P(PSTR(""), false);
    oled_write_P(PSTR("-----"), false);
    switch (trk_mode) {
        case 0: oled_write_P(PSTR("Norml"), false); break;
        case 1: oled_write_P(PSTR("Snipr"), false); break;
        case 2: oled_write_P(PSTR("Scrol"), false); break;
        case 3: oled_write_P(PSTR("Text "), false); break;
        default: oled_write_P(PSTR("  ?  "), false); break;
    }
}

bool oled_task_user(void) {
    if (is_keyboard_master()) {
        oled_render_master();
    } else {
        // oled_render_logo();
        oled_render_slave();
    }
    return false;
}
#endif // OLED_ENABLE

void trk_mode_sync_handler(uint8_t in_buflen, const void *in_data, uint8_t out_buflen, void *out_data) {
    trk_mode = *(const uint8_t *)in_data;
}

void keyboard_post_init_user(void) {
    transaction_register_rpc(USER_TRK_MODE_SYNC, trk_mode_sync_handler);
}

void housekeeping_task_user(void) {
    if (is_keyboard_master()) {
        static uint8_t last_synced = 0xFF;
        if (trk_mode != last_synced) {
            if (transaction_rpc_send(USER_TRK_MODE_SYNC, sizeof(trk_mode), &trk_mode)) {
                last_synced = trk_mode;
            }
        }
    }
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
#ifdef RAW_ENABLE
    switch (keycode) {
        case TRK_NRM:
        case TRK_SNP:
        case TRK_SCR:
        case TRK_TXT:
            if (record->event.pressed) {
                uint8_t mode = 0;
                switch (keycode) {
                    case TRK_NRM: mode = 0; break;
                    case TRK_SNP: mode = 1; break;
                    case TRK_SCR: mode = 2; break;
                    case TRK_TXT: mode = 3; break;
                    default: break;
                }
                trk_mode = mode;
                uint8_t data[32] = {0};
                data[0] = 0xCC;
                data[1] = 0x0A;
                data[2] = mode;
                raw_hid_send(data, sizeof(data));
            }
            return false;
        default:
            break;
    }
#endif
#ifdef OLED_ENABLE
    if (record->event.pressed) {
        last_kp = timer_read32();
    }
#endif
    return true;
}
