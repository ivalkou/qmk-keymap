# hid-relay — relay режимов Ergohaven Trackball (macOS)

Пересылает команды на трекбол как `[0xCD, 0x0A, mode]` (см. [hid.c](../keyboards/ergohaven/hid.c)).

## Два входа

1. **RAW HID (QMK/VIAL Corne)** — пакет `[0xCC, 0x0A, mode]` с usage page `0xFF60`, usage `0x61`. Corne **не обязательна**: если не найдена, работает только канал F-клавиш.
2. **F20–F23** — с любой клавиатуры (в т.ч. ZMK): F20=Normal, F21=Sniper, F22=Scroll, F23=Text. Стандартные HID-события клавиатуры. Слушаются все HID-устройства, затем отфильтровываются клавиатуры (`IOHIDDeviceConformsTo`); composite-девайсы (клава+мышь) тоже попадают. Нужен **Input Monitoring** для hid-relay.

## Сборка

```bash
cd companion
swift build -c release
```

Бинарник: `.build/release/hid-relay`

## Установка

```bash
sudo cp .build/release/hid-relay /usr/local/bin/
cp com.ivalkou.hid-relay.plist ~/Library/LaunchAgents/
# при необходимости поправьте путь к бинарнику в plist
launchctl load ~/Library/LaunchAgents/com.ivalkou.hid-relay.plist
```

Остановка:

```bash
 
```

## Разрешения macOS

В **Системные настройки → Конфиденциальность и безопасность → Мониторинг ввода** (Input Monitoring) добавьте бинарник `hid-relay` и при запуске из терминала — **Terminal** (или iTerm и т.д.).

## VID/PID

| Устройство | VID    | PID   |
|------------|--------|-------|
| Corne (RAW HID) | 0x4653 | 0x0001 |
| Trackball  | 0xE126 | 0x0090 |

RAW HID: usage page `0xFF60`, usage `0x61`.

Если открыт VIAL, RAW HID с Corne может быть занят — закройте VIAL или используйте переключение через **F20–F23** на той же или другой клавиатуре.
