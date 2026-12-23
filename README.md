<<<<<<< Updated upstream
# MCPE для Windows и MacOS 10.4-10.15
=======
# MCPE для Windows и macOS 10.4-10.15
>>>>>>> Stashed changes
## Как собрать ?
### Windows
 - Установите Microsoft Visual Studio 2012
 - Откройте проект и настройте конфигурацию сборки
<<<<<<< Updated upstream
 - Соберите проект, файл MinecraftWin32.exe или Minecraft.app будет находится в projects/win32/Release (для mac путь другой) (или DebugDEMO или Debug )
=======
 - Соберите проект, файл MinecraftWin32.exe будет находится в projects/win32/Release (или DebugDEMO или Debug )
 ### macOS
 - Установите xCode 2.5 - 3.2.6
 - Откройте проект и нажите кнопку сборки
 - Заберите готовый Minecraft.app
>>>>>>> Stashed changes

## Проблемы с запуском
### Ошибка и за не найденной библиотеки
 - Решение: Переместите файлы libpng12.dll и zlib1.dll из папки lib/bin в туже папку где находится исполняемый файл
### Ошибка и за не найденных файлов
 - Решение: Переместите папку data в папку projects
 > [!WARNING]
> Во всех сборках до 111, при игре в мире присутствуют утечки памяти.
> Рекомендуем каждые 15-30 минут перезаходить в мир.
## Управление
 - W - Веперд
 - A - Влево
 - S - Вправо
 - D - Назад
 - Q - Выбросить
 - T - Чат
 - E - Инвентарь
 - F2 - Скриншот
 - F3 - Координаты и отладочная информация
 - F5 - Сменить перспективу
 - F7 - Изометрический скриншот
 ## Команды
 - /gamemode <0/1>
 - /give <item_id> <count> <data>
 - /time set <day/noon/night/midnight/ticks>
 - /time add <ticks>
 - /spawn
 - /heal
 - /kill
 - /clear
 - /pos
 - /say
 - /tp <x> <y> <z>
 - /difficulty <peaceful/easy/normal/hard>
 - /we
 - /help
 - /old_nether
