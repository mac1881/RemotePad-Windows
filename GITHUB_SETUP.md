# GitHub Repository Setup

Suggested repository name:

    remotepad-windows

Suggested description:

    Control a Windows PC from your phone over local Wi-Fi, with an optional ESP32 USB serial mode.

Suggested topics:

    esp32, windows, remote-control, python, wifi, touchpad, keyboard

Choose **Public** or **Private** based on your preference. When uploading these files, do not ask GitHub to create another README, `.gitignore`, or license; this repository already includes them. Make sure the hidden `.gitignore` and `.gitattributes` files are included.

Before making the repository public, review `Windows/apps.json` and remove any machine-specific paths. Keep personal settings in the ignored `Windows/apps.local.json` file.

The ESP32 sketch contains an example access point password. Change it before flashing the board, and never commit a personal password.
