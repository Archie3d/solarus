#!/bin/bash

# Deploy solarus-editor script
# Build machine should be Debian 12

if [ -z ${QT6_PATH+x} ]; then
  QT6_PATH="/path/to/qt6"
fi

APP_NAME="solarus-editor"
APP_FOLDER_NAME="editor"

#ARCHIVE_PATH="./release" # From this script directory
PACKAGE_PATH="./package" # From this script directory
SOLARUS_PATH="../../../.." # From this script directory
SYSTEM_LIB_PATH="/usr/lib/x86_64-linux-gnu"

QT6_GCC_PATH="$QT6_PATH/gcc_64"
QT6_LIB_PATH="$QT6_GCC_PATH/lib"
QT6_TRANSLATIONS_PATH="$QT6_GCC_PATH/translations"
QT6_PLUGIN_PATH="$QT6_GCC_PATH/plugins"

APPIMAGE_ROOT_DIR=$PACKAGE_PATH/contents
APPIMAGE_LIB_DIR=$APPIMAGE_ROOT_DIR/usr/lib
APPIMAGE_BIN_DIR=$APPIMAGE_ROOT_DIR/usr/bin
APPIMAGE_TRANSLATIONS_DIR=$APPIMAGE_ROOT_DIR/usr/bin/translations
APPIMAGE_QT_PLUGIN_DIR=$APPIMAGE_ROOT_DIR/usr/plugins

SOLARUS_LIB_BUILD_DIR=$SOLARUS_PATH/build
SOLARUS_APP_DIR=$SOLARUS_PATH/$APP_FOLDER_NAME
SOLARUS_APP_BUILD_DIR=$SOLARUS_APP_DIR/build

echo "Starting deploy of '$APP_NAME'..."
#mkdir -p $ARCHIVE_PATH
mkdir -p $PACKAGE_PATH

# Clean old /usr
rm -rf $APPIMAGE_ROOT_DIR
mkdir -p $APPIMAGE_BIN_DIR
mkdir -p $APPIMAGE_LIB_DIR
mkdir -p $APPIMAGE_TRANSLATIONS_DIR
mkdir -p $APPIMAGE_QT_PLUGIN_DIR/iconengines
mkdir -p $APPIMAGE_QT_PLUGIN_DIR/imageformats
mkdir -p $APPIMAGE_QT_PLUGIN_DIR/platforms
#mkdir -p $APPIMAGE_ROOT_DIR/usr/share/metainfo

# Executable
echo "Copying executable '$SOLARUS_APP_BUILD_DIR/$APP_NAME'..."
cp $SOLARUS_APP_BUILD_DIR/$APP_NAME $APPIMAGE_BIN_DIR

# Solarus lib
echo "Copying solarus lib '$SOLARUS_LIB_BUILD_DIR/libsolarus.so*'..."
cp -P $SOLARUS_LIB_BUILD_DIR/libsolarus.so* $APPIMAGE_LIB_DIR

# Qt
echo "Copying all dependencies..."
cp -P $QT6_LIB_PATH/libQt6Core.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libQt6DBus.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libQt6Gui.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libQt6OpenGL.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libQt6OpenGLWidgets.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libQt6Svg.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libQt6Widgets.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libQt6XcbQpa.so* $APPIMAGE_LIB_DIR

cp -P $QT6_LIB_PATH/libicuuc.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libicui18n.so* $APPIMAGE_LIB_DIR
cp -P $QT6_LIB_PATH/libicudata.so* $APPIMAGE_LIB_DIR

# Qt plugins
cp -P $QT6_PLUGIN_PATH/iconengines/libqsvgicon.so $APPIMAGE_QT_PLUGIN_DIR/iconengines
cp -P $QT6_PLUGIN_PATH/imageformats/libqgif.so $APPIMAGE_QT_PLUGIN_DIR/imageformats
cp -P $QT6_PLUGIN_PATH/imageformats/libqico.so $APPIMAGE_QT_PLUGIN_DIR/imageformats
cp -P $QT6_PLUGIN_PATH/imageformats/libqjpeg.so $APPIMAGE_QT_PLUGIN_DIR/imageformats
cp -P $QT6_PLUGIN_PATH/imageformats/libqsvg.so $APPIMAGE_QT_PLUGIN_DIR/imageformats

cp -P $QT6_PLUGIN_PATH/platforms/libqminimal.so $APPIMAGE_QT_PLUGIN_DIR/platforms
cp -P $QT6_PLUGIN_PATH/platforms/libqoffscreen.so $APPIMAGE_QT_PLUGIN_DIR/platforms
cp -P $QT6_PLUGIN_PATH/platforms/libqxcb.so $APPIMAGE_QT_PLUGIN_DIR/platforms

# SDL2
cp -P $SYSTEM_LIB_PATH/libSDL2-2.0.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libSDL2_image-2.0.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libSDL2_ttf-2.0.so* $APPIMAGE_LIB_DIR

# XCB / XKB
cp -P $SYSTEM_LIB_PATH/libxcb.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxcb-cursor.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxcb-icccm.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxcb-image.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxcb-render.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxcb-shm.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxcb-randr.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxcb-keysyms.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxkbcommon.so.* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libxkbcommon-x11.so.* $APPIMAGE_LIB_DIR

# Other
cp -P $SYSTEM_LIB_PATH/libluajit-5.1.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libphysfs.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libtiff.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libjbig.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libjpeg.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libsndio.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libopenal.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libvorbis.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libogg.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libmodplug.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libLerc.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libudev.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libXss.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libgthread-2.0.so* $APPIMAGE_LIB_DIR
cp -P $SYSTEM_LIB_PATH/libsamplerate.so* $APPIMAGE_LIB_DIR

# Assets
echo "Copying assets from '$SOLARUS_APP_DIR/assets'..."
cp -r $SOLARUS_APP_DIR/assets $APPIMAGE_BIN_DIR

# Built translations
echo "Copying translation files..."
cp $QT6_TRANSLATIONS_PATH/qt_fr.qm $APPIMAGE_TRANSLATIONS_DIR
cp $QT6_TRANSLATIONS_PATH/qt_es.qm $APPIMAGE_TRANSLATIONS_DIR
cp $QT6_TRANSLATIONS_PATH/qt_zh_CN.qm $APPIMAGE_TRANSLATIONS_DIR
cp $QT6_TRANSLATIONS_PATH/qt_zh_TW.qm $APPIMAGE_TRANSLATIONS_DIR
cp -r $SOLARUS_APP_BUILD_DIR/*.qm $APPIMAGE_TRANSLATIONS_DIR

# Patching libs
find $APPIMAGE_LIB_DIR -type f -name '*.so*' | while read lib; do
  echo "Patching lib '$lib'..."
  patchelf --set-rpath '$ORIGIN/../lib' "$lib"
done
find $APPIMAGE_QT_PLUGIN_DIR/platforms -type f -name '*.so' | while read plugin; do
  echo "Patching plugin '$plugin'..."
  patchelf --set-rpath '$ORIGIN/../../../lib' "$plugin"
done

# Patching elf
echo "Patching elf '$APPIMAGE_BIN_DIR/$APP_NAME'..."
patchelf --set-rpath '$ORIGIN/../lib' $APPIMAGE_BIN_DIR/$APP_NAME

# Make AppRun executable
cp ./sources/AppRun $APPIMAGE_ROOT_DIR
chmod +x $APPIMAGE_ROOT_DIR/AppRun

# Resource files (desktop, icons...)
cp ./sources/desktop/$APP_NAME.desktop $APPIMAGE_ROOT_DIR
cp ./sources/icons/$APP_NAME.png $APPIMAGE_ROOT_DIR
#cp ./resources/metadata/$APP_NAME.appdata.xml $APP_FOLDER_NAME/usr/share/metainfo

echo "DONE!"
