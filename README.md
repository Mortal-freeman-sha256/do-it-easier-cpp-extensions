# easy-game-libs (v2.0)

**Решил написать графическую программу или 3D-игру на C++, но не понимаешь SDL2 и OpenGL? Напиши её на `easy`!**

Лёгкая C++ экосистема с аппаратным ускорением на GPU (OpenGL + X11), встроенным PCM-синтезатором звука и игровым ИИ. Понятный English-like синтаксис без сырых указателей и CMake.

## Состав экосистемы
* **`easyX_extension_for_cpp`** — 2D GPU-графика (60 FPS), сглаженные линии, кнопки, поля ввода с валидацией.
* **`easysound_extension_for_cpp`** — неблокирующий аудиодвижок и синтезатор (волны, звуки монет, лазера, взрывов без внешних WAV-файлов).
* **`easygame_extension_for_cpp`** — объединяет `easyX` + `easysound` + **настоящее 3D** (камера 360°, Z-буфер, 3D-лучи, raycasting по хитбоксам и 2D HUD).
* **`easybrain_extension_for_cpp`** — игровой ИИ в English-like стиле (конечные автоматы ботов, преследование цели, обучение на наградах).

## Установка в Debian / Ubuntu

### Через `.deb` пакет (рекомендуется)
Скачайте `easy-game-libs_2.0_amd64.deb` из раздела **Releases** и установите:
```bash
sudo apt install ./easy-game-libs_2.0_amd64.deb
```

### Из исходников
```bash
sudo ./inst.sh
```

## Быстрая компиляция
```bash
g++ -std=c++17 easy_doom.cpp -leasygame -leasybrain -lX11 -lGL -lpthread -o easy_doom
```

Учебник по всем функциям: [`Too_easy_even_for_cpp_noobs_tutorial.txt`](Too_easy_even_for_cpp_noobs_tutorial.txt).

## Установка в Arch Linux / Manjaro
Пока регистрация новых мейнтейнеров в AUR временно закрыта, установить пакет можно напрямую из папки `aur/` этого репозитория:
```bash
gh repo clone Mortal-freeman-sha256/easy-game-libs
cd easy-game-libs/aur && makepkg -si
```
