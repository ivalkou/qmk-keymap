# hid-relay — relay RAW HID Corne → Ergohaven Trackball

Пересылает пакеты с Corne (`0xCC` + `_POINTING` + режим) на трекбол как `0xCD` (см. [hid.c](../keyboards/ergohaven/hid.c)).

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
launchctl unload ~/Library/LaunchAgents/com.ivalkou.hid-relay.plist
```

## Разрешения macOS

В **Системные настройки → Конфиденциальность и безопасность → Ввод с других устройств** (или **Мониторинг ввода**) может потребоваться разрешить `hid-relay` или `Terminal` при первом запуске из терминала.

## VID/PID

| Устройство | VID    | PID   |
|------------|--------|-------|
| Corne      | 0x4653 | 0x0001 |
| Trackball  | 0xE126 | 0x0090 |

Используется VIA raw HID: usage page `0xFF60`, usage `0x61`.

Если одновременно открыт Vial и не открывается устройство, закройте Vial — оба используют тот же RAW HID.
