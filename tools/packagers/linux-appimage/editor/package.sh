#!/bin/bash

PACKAGE_REF="v2.0.3"
PACKAGE_PLATFORM="linux"
PACKAGE_ARCH=x64
APP_NAME="solarus-editor"

echo "Downloading AppImage tool..."
curl -O -L https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
chmod +x appimagetool-x86_64.AppImage

# Bulding the package
echo "Making AppImage..."
ARCH=x86_64 ./appimagetool-x86_64.AppImage ./package/contents $APP_NAME-$PACKAGE_REF-$PACKAGE_PLATFORM-$PACKAGE_ARCH.AppImage
