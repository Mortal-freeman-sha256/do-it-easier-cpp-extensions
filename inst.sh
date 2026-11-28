#!/bin/bash
set -e

INC_DIR="/usr/local/include"
LIB_DIR="/usr/local/lib"

if [ "$EUID" -ne 0 ]; then
    echo "Запустите от имени администратора: sudo ./inst.sh"
    exit 1
fi

if [ "$1" == "--uninstall" ]; then
    echo "=== Удаление easy-библиотек из системы ==="
    rm -f "$INC_DIR/easyX_extension_for_cpp"
    rm -f "$INC_DIR/easysound_extension_for_cpp"
    rm -f "$INC_DIR/easygame_extension_for_cpp"
    rm -f "$INC_DIR/easybrain_extension_for_cpp"
    rm -f "$LIB_DIR/libeasyx.a" "$LIB_DIR/libeasyx.so"
    rm -f "$LIB_DIR/libeasysound.a" "$LIB_DIR/libeasysound.so"
    rm -f "$LIB_DIR/libeasygame.a" "$LIB_DIR/libeasygame.so"
    rm -f "$LIB_DIR/libeasybrain.a" "$LIB_DIR/libeasybrain.so"
    ldconfig
    echo "Готово! Все easy-библиотеки удалены."
    exit 0
fi

echo "=== 1. Копирование заголовочных файлов в $INC_DIR ==="
cp easyX_extension_for_cpp/include/easyX_extension_for_cpp "$INC_DIR/"
cp easysound_extension_for_cpp/include/easysound_extension_for_cpp "$INC_DIR/"
cp easygame_extension_for_cpp/include/easygame_extension_for_cpp "$INC_DIR/"
cp easybrain_extension_for_cpp/include/easybrain_extension_for_cpp "$INC_DIR/"

echo "=== 2. Копирование .a и .so библиотек в $LIB_DIR ==="
cp easyX_extension_for_cpp/build/libeasyx.* "$LIB_DIR/"
cp easysound_extension_for_cpp/build/libeasysound.* "$LIB_DIR/"
cp easygame_extension_for_cpp/build/libeasygame.* "$LIB_DIR/"
cp easybrain_extension_for_cpp/build/libeasybrain.* "$LIB_DIR/"

echo "=== 3. Обновление кэша динамических библиотек (ldconfig) ==="
ldconfig

echo "============================================================"
echo " УСПЕШНО УСТАНОВЛЕНО!"
echo " Теперь можно компилировать из любой папки без флагов -I/-L:"
echo "   g++ -std=c++17 easy_doom.cpp -leasygame -leasybrain -lX11 -lGL -lpthread -o easy_doom"
echo " Для удаления используйте: sudo ./inst.sh --uninstall"
echo "============================================================"
