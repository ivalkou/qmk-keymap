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

## macOS: переключение режимов трекбола с Corne

На macOS LED-индикаторы NumLock/ScrollLock не работают, поэтому трекбол не может определить текущий режим стандартным способом. Решение — relay через macOS companion app.

### Как это работает

1. В прошивке Corne определены кейкоды `TRK_NRM` / `TRK_SNP` / `TRK_SCR` / `TRK_TXT` (диапазон `QK_KB_0`–`QK_KB_3`).
2. При нажатии кейкода Corne отправляет RAW HID пакет `[0xCC, 0x0A, mode]`.
3. Демон **hid-relay** на macOS перехватывает пакет и пересылает его трекболу как `[0xCD, 0x0A, mode]`.
4. Трекбол переключает режим.

### Назначение клавиш в VIAL

Откройте VIAL и назначьте нужные режимы на любые клавиши любого слоя:

| Кейкод в VIAL | Режим трекбола | Описание |
|---------------|----------------|----------|
| `USER 0`      | Normal         | Обычный курсор |
| `USER 1`      | Sniper         | Замедленный курсор |
| `USER 2`      | Scroll         | Прокрутка |
| `USER 3`      | Text           | Текстовый режим |

После назначения **закройте VIAL** — он захватывает RAW HID интерфейс и блокирует работу relay.

### Сборка и установка companion

```bash
cd companion
swift build -c release

# Автозапуск при логине
cp com.ivalkou.hid-relay.plist ~/Library/LaunchAgents/
launchctl load ~/Library/LaunchAgents/com.ivalkou.hid-relay.plist
```

### Разрешения macOS

hid-relay обращается к USB HID устройствам — macOS требует разрешение **Input Monitoring**.

1. Откройте **Системные настройки → Конфиденциальность и безопасность → Мониторинг ввода** (Input Monitoring).
2. Нажмите **+** и добавьте бинарник: `companion/.build/release/hid-relay`.
3. Если запускаете из терминала — добавьте также **Terminal.app** (или **iTerm**, **Warp** и т.д.).
4. Если hid-relay установлен как launchd-демон — добавьте сам бинарник по полному пути.

Без этого разрешения hid-relay не сможет открыть устройства (ошибка `kIOReturnExclusiveAccess`).

### Проверка статуса

```bash
# Проверить, запущен ли демон
launchctl list | grep hid-relay

# Посмотреть логи демона
launchctl print user/$(id -u)/com.ivalkou.hid-relay

# Ручной запуск (с выводом в терминал)
./companion/.build/release/hid-relay
# При успешном запуске выведет: "hid-relay: relay Corne → Trackball"
# При переключении режима: "hid-relay: forwarding mode N to trackball"
```

### Управление демоном

```bash
# Запуск
launchctl load ~/Library/LaunchAgents/com.ivalkou.hid-relay.plist

# Остановка
launchctl unload ~/Library/LaunchAgents/com.ivalkou.hid-relay.plist

# Перезапуск (после пересборки)
launchctl unload ~/Library/LaunchAgents/com.ivalkou.hid-relay.plist
launchctl load ~/Library/LaunchAgents/com.ivalkou.hid-relay.plist
```

### Важно

- **VIAL и hid-relay не могут работать одновременно** — оба используют один RAW HID интерфейс. Закройте VIAL перед использованием relay.
- Если переключение не работает, убедитесь что VIAL закрыт и hid-relay запущен.
- Демон автоматически перезапускается при отключении/подключении клавиатуры (`KeepAlive` в plist).

Подробности — в [companion/README.md](companion/README.md).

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
