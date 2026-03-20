# ivalkou's QMK Userspace

Конфиг-репозиторий для crkbd (Corne) и Ergohaven Trackball. QMK External Userspace — только ваши файлы, сборка поверх vial-qmk.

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

# Corne
qmk compile -kb crkbd -km ivalkou -e CONVERT_TO=rp2040_ce

# Ergohaven Trackball v1
qmk compile -kb ergohaven/trackball -km v1
```

Файл прошивки появится в корне этого репо.

## macOS: relay режимов трекбола с Corne

На macOS LED NumLock/ScrollLock не подходят для переключения режимов трекбола. В этом репозитории:

1. На **слое Adjust (3)** у Corne заданы клавиши **TrkN / TrkSc / TrkS / TrkT** (нормальный / scroll / sniper / текстовый режим). Они шлют RAW HID `0xCC` + `_POINTING` + режим.
2. Утилита **[companion/hid-relay](companion/README.md)** пересылает тот же пакет на трекбол с байтом `0xCD` (`_RELAY_TO_DEVICE`), как ожидает [hid.c](keyboards/ergohaven/hid.c).

Сборка и установка демона:

```bash
cd companion && swift build -c release
sudo cp .build/release/hid-relay /usr/local/bin/
cp companion/com.ivalkou.hid-relay.plist ~/Library/LaunchAgents/
launchctl load ~/Library/LaunchAgents/com.ivalkou.hid-relay.plist
```

Подробности и разрешения macOS — в [companion/README.md](companion/README.md).

## Структура

```
qmk-keymap/
├── qmk.json
├── companion/
│   ├── Package.swift
│   ├── Sources/main.swift
│   ├── com.ivalkou.hid-relay.plist
│   └── README.md
├── keyboards/
│   ├── crkbd/keymaps/ivalkou/
│   │   ├── config.h
│   │   ├── keymap.c
│   │   ├── rules.mk
│   │   ├── vial.json
│   │   └── readme.md
│   └── ergohaven/
│       ├── trackball/
│       │   ├── keyboard.json
│       │   ├── config.h
│       │   ├── trackball.c
│       │   ├── rules.mk
│       │   └── keymaps/v1/
│       │       ├── config.h
│       │       ├── keymap.c
│       │       ├── rules.mk
│       │       └── vial.json
│       ├── ergohaven.h
│       ├── ergohaven_main.c
│       ├── hid.c / hid.h
│       └── src/
```
