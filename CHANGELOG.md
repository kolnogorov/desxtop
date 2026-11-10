# Changelog

## 0.1.0 — First public release / Первый публичный выпуск

### English

- A file browser for ZX Spectrum 128K and esxDOS 0.8.5+, launched via NMI or `.dsx`.
- Long VFAT filenames on FAT16/FAT32, a single wide panel, and directory entries read as needed.
- Case-insensitive substring search using letters and digits, a message when no matches are found, and cancellation that restores the previous selection.
- Launching TAP, TRD, SCL, SNA, and Z80 48K/128K; SCL conversion to a temporary TRD on esxDOS 0.8.5–0.8.8.
- Returning from a folder restores the page and cursor position.
- Home/End before changing pages, with 24 checkpoints for faster backward navigation.
- Classic and Dark themes with saved preferences.
- Fast 42-column text rendering, row-by-row updates, and colour changes through a RAM buffer.

This first release brings together the development work; preview builds are not separate public versions.

### Русский

- Файловый браузер для ZX Spectrum 128K и esxDOS 0.8.5+: запуск через NMI или `.dsx`.
- Длинные имена VFAT на FAT16/FAT32, одна широкая панель и потоковое чтение каталога.
- Поиск по подстроке буквами и цифрами, без учёта регистра; сообщение при отсутствии результатов и отмена с восстановлением выбора.
- Запуск TAP, TRD, SCL, SNA и Z80 48K/128K; преобразование SCL во временный TRD на esxDOS 0.8.5–0.8.8.
- Возврат к покинутой папке с восстановлением страницы и курсора.
- Home/End перед листанием, 24 контрольные точки для ускоренного перехода назад.
- Темы Classic и Dark с сохранением настройки.
- Быстрый шрифт 42 символа в строке, построчное обновление и смена цветов через RAM-буфер.

Первый выпуск объединяет результаты разработки; предварительные сборки не являются отдельными публичными версиями.
