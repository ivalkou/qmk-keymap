# ivalkou's QMK Userspace

Конфиг-репозиторий для crkbd (Corne) с кимапом ivalkou. QMK External Userspace — только ваши файлы, сборка поверх vial-qmk.

## Требования

- [QMK CLI](https://docs.qmk.fm/#/newbs_getting_started)
- Репозиторий vial-qmk (или qmk_firmware) рядом

## Настройка (один раз)

```bash
qmk config user.overlay_dir="$(realpath /path/to/qmk-keymap)"
```

## Сборка

```bash
cd /path/to/vial-qmk
qmk compile -kb crkbd -km ivalkou -e CONVERT_TO=rp2040_ce
```

Файл прошивки появится в корне этого репо.

## Структура

```
qmk-keymap/
├── qmk.json
├── keyboards/crkbd/keymaps/ivalkou/
│   ├── config.h
│   ├── keymap.c
│   ├── rules.mk
│   ├── vial.json
│   └── readme.md
```
