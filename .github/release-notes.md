## Различия версий

### Windows
* Установщик: `AmneziaVPN_${VERSION}_windows_x64.exe`
* Пакет MSI: `AmneziaVPN_${VERSION}_windows_x64.msi`

### Linux
* Установщик: `AmneziaVPN_${VERSION}_linux_x64.run`
* Для Ubuntu нужно установить плагин xcb:
apt install libxcb-cursor0 libxcb-xinerama0 libxcb-icccm4 libxcb-keysyms1 libopengl0 libxkbcommon-x11-0

### Android
Сборки для Android публикуются, когда в репозитории настроен keystore для подписи:
* для Android 11 и выше используйте .apk с префиксом — AmneziaVPN_${VERSION}_android11+
* для Android 9–10 используйте .apk с префиксом — AmneziaVPN_${VERSION}_android9-10

## Изменения

### Общее
* Повышена стабильность

**Полный список изменений**: https://github.com/Max-Haswell/amnezia-client/compare/${PREVIOUS_TAG}...${VERSION}
