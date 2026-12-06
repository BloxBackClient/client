# BloxBack Client

![BloxBack](assets/images/logo.png)

**PRERELEASE BUILD v1** · `1.0.0-prerelease`

Независимый десктопный клиент BloxBack на C++/Qt: вход и регистрация, главная страница в стиле классических социальных игр, поиск плейсов и друзей, лайки/дизлайки, демо-плейс, каталог, профиль и полные настройки с темами. Приложение нативное, **без WebView**.

Сборка идёт через GitHub Actions. Локальная сборка не требуется.

## Возможности

- Экран регистрации и входа в стиле старого Roblox, с брендингом BloxBack.
- Локальные аккаунты: имя, пароль, дата рождения, профиль. Данные хранятся только на компьютере.
- Верхняя навигация: Games, Catalog, Develop, ROBUX, поиск, друзья, уведомления, профиль и настройки.
- Главная: приветствие, друзья, «Недавно играли», активность друзей, популярные плейсы.
- Поиск по названию, автору и жанру плейса, а также по друзьям и людям.
- Лайки и дизлайки плейсов с сохранением голоса.
- Избранное и кнопка «Поделиться».
- Демо-плейс **BloxBack Demo Island** со значком DEMO, ознакомительным окном и демо-сценой.
- Страница плейса: обложка, автор, рейтинг, статистика, описание, похожие плейсы.
- Каталог предметов и сообщение о валюте:

  > **УПС!**
  > Данная валюта пока что не поддерживается...

- Develop: демонстрационные инструменты и статистика.
- Друзья: список, заявки, рекомендации, поиск, принятие/отклонение заявок.
- Профиль: баннер, аватар, описание, значки, друзья, плейсы.
- Настройки: профиль и аватар (цвет, лицо), 4 темы, приватность, уведомления, смена пароля, сброс настроек, удаление локальных данных.
- Внизу настроек и на каждой странице — ссылки на GitHub и Discord.
- Версия **PRERELEASE BUILD v1** в навигации, футере, заголовке окна и метаданных сборки.
- Иконка приложения из `LOGO.jpg` используется в окне и на панели задач (Windows `.ico`, Linux `.desktop`).

## Платформы и артефакты

GitHub Actions собирает:

| Платформа | Артефакт | Запуск |
|---|---|---|
| Linux Mint / Ubuntu | `bloxback-client_1.0.0~prerelease1_amd64.deb` | `sudo apt install ./bloxback-client_1.0.0~prerelease1_amd64.deb` |
| Linux CachyOS / Arch / другие | `BloxBack-1.0.0-prerelease-linux-x86_64.AppImage` | `chmod +x` и запустить |
| Linux (fallback) | `BloxBack-1.0.0-prerelease-linux-x86_64-portable.tar.gz` | распаковать и запустить `usr/bin/BloxBack` |
| Windows 10/11 x64 | `BloxBack-1.0.0-prerelease-win64.zip` | распаковать и запустить `BloxBack.exe` |

AppImage может потребовать FUSE. Если FUSE не установлен:

```bash
./BloxBack-1.0.0-prerelease-linux-x86_64.AppImage --appimage-extract-and-run
```

Windows-сборка — обычное нативное приложение Qt, не WebView. Все необходимые Qt DLL и плагины лежат в ZIP рядом с `BloxBack.exe`.

## Где взять сборки

1. Откройте [Actions](https://github.com/BloxBackClient/client/actions).
2. Выберите workflow **build-client**.
3. Скачайте артефакт `BloxBack-linux-x86_64` или `BloxBack-windows-x64`.

## Сборка из исходников

Нужны CMake 3.21+, C++17 и Qt 6.2+ (Widgets). В CI используется Qt 6.5.3.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Windows:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Linux `.deb`/AppImage собираются скриптами в `packaging/` и workflow `.github/workflows/build.yml`.

## Данные и приватность

- Путь к данным: `QStandardPaths::AppDataLocation` + `/state.json` (Windows: `%APPDATA%\BloxBackClient\BloxBack\state.json`; Linux: `~/.local/share/BloxBackClient/BloxBack/state.json`).
- Пароли хешируются SHA-256 с солью. Это локальная демонстрационная схема, а не серверная аутентификация.
- Нет сети, телеметрии и загрузки данных извне. Все обложки, аватары и демо-плейсы встроены в приложение.
- «Удалить локальные данные» в настройках удаляет аккаунты, голоса, избранное и настройки.

## Ограничения PRERELEASE

- Robux и покупки не поддерживаются.
- Нет игрового движка, мультиплеера и сервера: доступен только демонстрационный плейс и демо-сцена.
- Каталог, статистика разработчика и «друзья» — демонстрационные данные.
- Язык интерфейса — русский; названия разделов Games/Catalog/Develop/ROBUX оставлены как в классическом интерфейсе.

## Структура

```
src/              C++/Qt исходники
assets/images/    логотип, обложки, фоны
assets/fonts/     Source Sans 3 (SIL OFL 1.1)
packaging/        .desktop, AppRun, сборка .deb, RC-ресурс Windows
.github/          GitHub Actions: Linux + Windows
```

## Ссылки

- GitHub: [github.com/BloxBackClient](https://github.com/BloxBackClient)
- Discord: [discord.gg/v8KVnBwMy](https://discord.gg/v8KVnBwMy)

## Лицензия и правовая информация

Код распространяется по **GPL-3.0** (см. `LICENSE`). Шрифт Source Sans 3 — SIL Open Font License 1.1 (`assets/fonts/OFL.txt`).

BloxBack — независимый проект. Он не связан с Roblox Corporation, не использует её логотипы, обложки или иные материалы. Интерфейс вдохновлён классическими социальными играми; все изображения и демонстрационные плейсы созданы для этого проекта. Название Robux используется только для обозначения валюты, которая пока не поддерживается.
